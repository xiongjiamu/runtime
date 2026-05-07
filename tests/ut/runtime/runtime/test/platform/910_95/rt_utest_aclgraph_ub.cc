/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the " License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <cstdio>
#include <stdlib.h>
#include <iostream>
#include <unistd.h>

#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "runtime.hpp"
#include "raw_device.hpp"
#include "npu_driver.hpp"
#include "jetty_pool.h"
#undef private
#undef protected

#include "thread_local_container.hpp"
#include "../../rt_utest_config_define.hpp"

using namespace testing;
using namespace cce::runtime;

static drvError_t StubDavidGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t* value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_VERSION) {
            *value = PLATFORMCONFIG_DAVID_950PR_9599;
        } else {
            *value = 0;
        }
    }
    return DRV_ERROR_NONE;
}

static rtError_t StubAsyncDmaJettyCreate(
    uint32_t devId, uint32_t piType, uint32_t depth, uint32_t dir, uint64_t* handle)
{
    static uint64_t testHandle = 1000;
    if (handle) {
        *handle = testHandle++;
    }
    return RT_ERROR_NONE;
}

static rtError_t StubAsyncDmaJettyDestroy(uint32_t devId, uint64_t handle) { return RT_ERROR_NONE; }

static rtError_t StubAsyncDmaJettyQuery(
    uint32_t devId, uint64_t handle, uint32_t& dieId, uint32_t& functionId, uint32_t& jettyId)
{
    dieId = 0;
    functionId = 1;
    jettyId = (uint32_t)(handle - 1000);
    return RT_ERROR_NONE;
}

class JettyPoolTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        GlobalMockObject::reset();
        std::cout << "JettyPoolTest SetUpTestCase start" << std::endl;
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        originType_ = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtInstance->SetConnectUbFlag(true);
        std::cout << "JettyPoolTest SetUpTestCase end" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "JettyPoolTest TearDownTestCase start" << std::endl;
        Runtime* rtInstance = (Runtime*)Runtime::Instance();
        rtInstance->SetChipType(originType_);
        GlobalContainer::SetRtChipType(originType_);
        rtInstance->SetDisableThread(false);
        rtInstance->SetConnectUbFlag(false);
        std::cout << "JettyPoolTest TearDownTestCase end" << std::endl;
    }

    virtual void SetUp()
    {
        std::cout << "JettyPoolTest SetUp start" << std::endl;
        GlobalMockObject::reset();
        int64_t hardwareVersion = ((ARCH_V100 << 16) | (CHIP_DAVID << 8) | (VER_NA));
        Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetDevInfo)
            .stubs()
            .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&hardwareVersion, sizeof(hardwareVersion)))
            .will(returnValue(RT_ERROR_NONE));
        char *socVer = "Ascend950PR_9599";
        MOCKER(halGetSocVersion)
            .stubs()
            .with(mockcpp::any(), outBoundP(socVer, strlen("Ascend950PR_9599")), mockcpp::any())
            .will(returnValue(DRV_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::StreamBindLogicCq).stubs().will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::StreamUnBindLogicCq).stubs().will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetRunMode).stubs().will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));

        MOCKER_CPP_VIRTUAL(driver, &Driver::GetSqEnable)
            .stubs()
            .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBound(false))
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::EnableSq).stubs().will(returnValue(RT_ERROR_NONE));

        rtSetDevice(0);

        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        device_ = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);

        device_->SetChipType(CHIP_DAVID);
        engine_ = ((RawDevice *)device_)->engine_;
        jettyPool_ = &JettyPool::Instance();
        std::cout << "JettyPoolTest SetUp end" << std::endl;

    }

    virtual void TearDown()
    {
        std::cout << "JettyPoolTest TearDown start" << std::endl;
        engine_ = nullptr;
        ((Runtime *)Runtime::Instance())->DeviceRelease(device_);

        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);

        Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetRunMode).stubs().will(returnValue((uint32_t)RT_RUN_MODE_OFFLINE));
        rtDeviceReset(0);
        GlobalMockObject::reset();
        std::cout << "JettyPoolTest TearDown end" << std::endl;

    }

public:
    Device *device_ = nullptr;
    Engine *engine_ = nullptr;
    static rtChipType_t originType_;
    JettyPool* jettyPool_ = nullptr;
};
rtChipType_t JettyPoolTest::originType_ = CHIP_DAVID;

TEST_F(JettyPoolTest, Instance)
{
    JettyPool& instance1 = JettyPool::Instance();
    JettyPool& instance2 = JettyPool::Instance();
    EXPECT_EQ(&instance1, &instance2);
}

TEST_F(JettyPoolTest, ReserveJetty_H2D_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);

    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.type, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(jettyInfo.state, JettyState::RESERVED);
}

TEST_F(JettyPoolTest, ReserveJetty_D2D_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_D2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.type, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(jettyInfo.state, JettyState::RESERVED);
}

TEST_F(JettyPoolTest, ReserveJetty_FromFreePool)
{
    JettyInfo jettyInfo1;
    rtError_t error1 = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo1);
    EXPECT_EQ(error1, RT_ERROR_NONE);

    JettyInfo jettyInfo2;
    rtError_t error2 = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo2);
    EXPECT_EQ(error2, RT_ERROR_NONE);
}

TEST_F(JettyPoolTest, ReleaseJetty_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);

    rtError_t releaseError = jettyPool_->ReleaseJetty(jettyInfo.handle, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(releaseError, RT_ERROR_NONE);
}

TEST_F(JettyPoolTest, ReleaseJetty_InvalidHandle)
{
    rtError_t error = jettyPool_->ReleaseJetty(99999, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(JettyPoolTest, AcquireJetty_Success)
{
    JettyInfo jettyInfo;
    rtError_t reserveError = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);
    EXPECT_EQ(reserveError, RT_ERROR_NONE);

    JettyInfo acquireInfo;
    rtError_t acquireError = jettyPool_->AcquireJetty(JettyType::JETTY_TYPE_H2D, acquireInfo);
    EXPECT_EQ(acquireError, RT_ERROR_NONE);
    EXPECT_EQ(acquireInfo.handle, jettyInfo.handle);
    EXPECT_EQ(acquireInfo.state, JettyState::BOUND);
}

TEST_F(JettyPoolTest, AcquireJetty_NoAvailable)
{
    jettyPool_->Clear();

    JettyInfo acquireInfo;
    rtError_t error = jettyPool_->AcquireJetty(JettyType::JETTY_TYPE_H2D, acquireInfo);
    EXPECT_EQ(error, RT_ERROR_JETTY_POOL_NO_RESOURCES);
}

TEST_F(JettyPoolTest, MarkFree_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);

    rtError_t markFreeError = jettyPool_->MarkFree(jettyInfo.handle);
    EXPECT_EQ(markFreeError, RT_ERROR_NONE);

    JettyInfo* foundInfo = nullptr;
    bool found = jettyPool_->FindJettyByHandle(jettyInfo.handle, foundInfo);
    EXPECT_EQ(found, true);
    EXPECT_EQ(foundInfo->state, JettyState::FREE);
}

TEST_F(JettyPoolTest, MarkFree_InvalidHandle)
{
    rtError_t error = jettyPool_->MarkFree(99999);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(JettyPoolTest, CreateLargeDepthJetty_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_H2D, 4096, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.depth, 4096U);
    EXPECT_EQ(jettyInfo.state, JettyState::BOUND);
}

TEST_F(JettyPoolTest, CreateLargeDepthJetty_InvalidDepth_NotMultiple)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_H2D, 3000, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(JettyPoolTest, CreateLargeDepthJetty_InvalidDepth_LessThanStandard)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_H2D, 1024, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(JettyPoolTest, CreateLargeDepthJetty_D2D_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_D2D, 4096, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.type, JettyType::JETTY_TYPE_D2D);
}

TEST_F(JettyPoolTest, DestroyLargeDepthJetty_Success)
{
    JettyInfo jettyInfo;
    rtError_t createError = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_H2D, 4096, jettyInfo);
    EXPECT_EQ(createError, RT_ERROR_NONE);

    rtError_t destroyError = jettyPool_->DestroyLargeDepthJetty(jettyInfo.handle);
    EXPECT_EQ(destroyError, RT_ERROR_NONE);

    JettyInfo* foundInfo = nullptr;
    bool found = jettyPool_->FindJettyByHandle(jettyInfo.handle, foundInfo);
    EXPECT_EQ(found, false);
}

TEST_F(JettyPoolTest, DestroyLargeDepthJetty_InvalidHandle)
{
    rtError_t error = jettyPool_->DestroyLargeDepthJetty(99999);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(JettyPoolTest, QueryJettyInfo_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);

    uint32_t dieId = 0;
    uint32_t functionId = 0;
    uint32_t jettyId = 0;
    rtError_t queryError = jettyPool_->QueryJettyInfo(jettyInfo.handle, dieId, functionId, jettyId);
    EXPECT_EQ(queryError, RT_ERROR_NONE);
}

TEST_F(JettyPoolTest, FindJettyByHandle_Found)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);

    JettyInfo* foundInfo = nullptr;
    bool found = jettyPool_->FindJettyByHandle(jettyInfo.handle, foundInfo);
    EXPECT_EQ(found, true);
    EXPECT_NE(foundInfo, nullptr);
    EXPECT_EQ(foundInfo->handle, jettyInfo.handle);
}

TEST_F(JettyPoolTest, FindJettyByHandle_NotFound)
{
    JettyInfo* foundInfo = nullptr;
    bool found = jettyPool_->FindJettyByHandle(99999, foundInfo);
    EXPECT_EQ(found, false);
    EXPECT_EQ(foundInfo, nullptr);
}

TEST_F(JettyPoolTest, Clear)
{
    JettyInfo info;
    rtError_t error1 = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, info);
    EXPECT_EQ(error1, RT_ERROR_NONE);
    rtError_t error2 = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_D2D, info);
    EXPECT_EQ(error2, RT_ERROR_NONE);
    rtError_t error3 = jettyPool_->CreateLargeDepthJetty(JettyType::JETTY_TYPE_H2D, 4096, info);
    EXPECT_EQ(error3, RT_ERROR_NONE);

    jettyPool_->Clear();

    JettyInfo* foundInfo = nullptr;
    bool found = jettyPool_->FindJettyByHandle(0, foundInfo);
    EXPECT_EQ(found, false);
}

TEST_F(JettyPoolTest, GetJettyPool_Function)
{
    JettyPool* pool = nullptr;
    rtError_t error = GetJettyPool(pool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(pool, nullptr);
    EXPECT_EQ(pool, &JettyPool::Instance());
}

TEST_F(JettyPoolTest, JettyInfo_Reset)
{
    JettyInfo info;
    info.handle = 12345;
    info.dieId = 1;
    info.functionId = 2;
    info.jettyId = 3;
    info.depth = 4096;
    info.type = JettyType::JETTY_TYPE_D2D;
    info.state = JettyState::BOUND;

    info.Reset();

    EXPECT_EQ(info.handle, 0ULL);
    EXPECT_EQ(info.dieId, 0U);
    EXPECT_EQ(info.functionId, 0U);
    EXPECT_EQ(info.jettyId, 0U);
    EXPECT_EQ(info.depth, JETTY_DEPTH_STANDARD);
    EXPECT_EQ(info.type, JettyType::JETTY_TYPE_MAX);
    EXPECT_EQ(info.state, JettyState::FREE);
}

TEST_F(JettyPoolTest, PoolSizeLimits)
{
    EXPECT_EQ(JETTY_POOL_H2D_MAX_SIZE, 1536U);
    EXPECT_EQ(JETTY_POOL_D2D_MAX_SIZE, 512U);
    EXPECT_EQ(JETTY_DEPTH_STANDARD, 2048U);
}

TEST_F(JettyPoolTest, JettyType_Enum)
{
    EXPECT_EQ(static_cast<uint8_t>(JettyType::JETTY_TYPE_H2D), 0);
    EXPECT_EQ(static_cast<uint8_t>(JettyType::JETTY_TYPE_D2D), 1);
    EXPECT_EQ(static_cast<uint8_t>(JettyType::JETTY_TYPE_MAX), 2);
}

TEST_F(JettyPoolTest, JettyState_Enum)
{
    EXPECT_EQ(static_cast<uint8_t>(JettyState::FREE), 0);
    EXPECT_EQ(static_cast<uint8_t>(JettyState::RESERVED), 1);
    EXPECT_EQ(static_cast<uint8_t>(JettyState::BOUND), 2);
}