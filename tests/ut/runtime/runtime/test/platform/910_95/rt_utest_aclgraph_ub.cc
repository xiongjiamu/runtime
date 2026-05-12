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
#include "runtime.hpp"
#include "raw_device.hpp"
#include "npu_driver.hpp"
#include "jetty_pool.h"
#include "jetty_manager.h"
#include "stream_capture_jetty_context.hpp"
#include "stream_capture_jetty_handler.hpp"
#include "task_info.hpp"
#include "task_base.hpp"
#include "drv/driver_types.hpp"
#include "thread_local_container.hpp"
#include "../../rt_utest_config_define.hpp"

static rtError_t StubHostMemAlloc(void** dptr, uint64_t size, uint32_t)
{
    static uint64_t mockAddr = 0x10000000;
    if (dptr) {
        *dptr = reinterpret_cast<void*>(mockAddr++);
    }
    return RT_ERROR_NONE;
}

static rtError_t StubHostMemFree(void*) { return RT_ERROR_NONE; }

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

class JettyPoolTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        GlobalMockObject::reset();
        std::cout << "JettyPoolTest SetUpTestCase start" << std::endl;
        Runtime* rtInstance = (Runtime*)Runtime::Instance();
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
        Driver* driver = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetDevInfo)
            .stubs()
            .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&hardwareVersion, sizeof(hardwareVersion)))
            .will(returnValue(RT_ERROR_NONE));
        char* socVer = "Ascend950PR_9599";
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
        
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyCreate)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyDestroy)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyQuery)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        
        rtSetDevice(0);
        std::cout << "rtSetDevice end" << std::endl;

        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime*)Runtime::Instance())->SetIsUserSetSocVersion(false);
        device_ = ((Runtime*)Runtime::Instance())->DeviceRetain(0, 0);

        device_->SetChipType(CHIP_DAVID);
        engine_ = ((RawDevice*)device_)->engine_;
        jettyPool_ = new JettyPool(0);
        std::cout << "JettyPoolTest SetUp end" << std::endl;
    }

    virtual void TearDown()
    {
        std::cout << "JettyPoolTest TearDown start" << std::endl;
        engine_ = nullptr;
        delete jettyPool_;
        jettyPool_ = nullptr;
        ((Runtime*)Runtime::Instance())->DeviceRelease(device_);

        ((Runtime*)Runtime::Instance())->SetIsUserSetSocVersion(false);

        Driver* driver = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetRunMode).stubs().will(returnValue((uint32_t)RT_RUN_MODE_OFFLINE));
        rtDeviceReset(0);
        GlobalMockObject::reset();
        std::cout << "JettyPoolTest TearDown end" << std::endl;
    }

public:
    Device* device_ = nullptr;
    Engine* engine_ = nullptr;
    static rtChipType_t originType_;
    JettyPool* jettyPool_ = nullptr;
};
rtChipType_t JettyPoolTest::originType_ = CHIP_DAVID;

TEST_F(JettyPoolTest, ReserveJetty_H2D_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_H2D, jettyInfo);

    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.type, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(jettyInfo.state, JettyState::FREE);
}

TEST_F(JettyPoolTest, ReserveJetty_D2D_Success)
{
    JettyInfo jettyInfo;
    rtError_t error = jettyPool_->ReserveJetty(JettyType::JETTY_TYPE_D2D, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(jettyInfo.type, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(jettyInfo.state, JettyState::FREE);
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
    EXPECT_EQ(static_cast<uint8_t>(JettyState::BOUND), 1);
}

class StreamCaptureJettyContextTest : public testing::Test {
protected:
    virtual void SetUp() { context_ = new StreamCaptureJettyContext(); }
    virtual void TearDown() { delete context_; }
    StreamCaptureJettyContext* context_ = nullptr;
};

TEST_F(StreamCaptureJettyContextTest, GetWqeBufferPtr_Success)
{
    context_->capacity = 10;
    auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[10 * 64]);
    buffer[0] = 0xAB;
    context_->wqeBuffers.push_back(std::move(buffer));

    uint8_t* ptr = context_->GetWqeBufferPtr(0);
    EXPECT_NE(ptr, nullptr);
    EXPECT_EQ(ptr[0], 0xAB);
}

TEST_F(StreamCaptureJettyContextTest, GetWqeBufferPtr_IndexExceed)
{
    context_->capacity = 10;
    context_->wqeBuffers.push_back(std::unique_ptr<uint8_t[]>(new uint8_t[10 * 64]));

    uint8_t* ptr = context_->GetWqeBufferPtr(15);
    EXPECT_EQ(ptr, nullptr);
}

TEST_F(StreamCaptureJettyContextTest, GetWqeBufferPtr_EmptyBuffer)
{
    uint8_t* ptr = context_->GetWqeBufferPtr(0);
    EXPECT_EQ(ptr, nullptr);
}

TEST_F(StreamCaptureJettyContextTest, Reset)
{
    context_->capacity = 10;
    context_->validWqeCount = 5;
    context_->jettyType = JettyType::JETTY_TYPE_H2D;
    context_->isLargeDepth = true;
    context_->jettyHandle = 12345;
    context_->sqePositions.push_back({1, 2});

    context_->Reset();

    EXPECT_EQ(context_->capacity, 0U);
    EXPECT_EQ(context_->validWqeCount, 0U);
    EXPECT_EQ(context_->jettyType, JettyType::JETTY_TYPE_MAX);
    EXPECT_EQ(context_->isLargeDepth, false);
    EXPECT_EQ(context_->jettyHandle, 0ULL);
    EXPECT_TRUE(context_->sqePositions.empty());
}

class StreamCaptureJettyHandlerTest : public testing::Test {};

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaCopyType_H2D_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_H2D));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaCopyType_D2H_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_D2H));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaCopyType_D2D_ub_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_D2D_UB));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaCopyType_WithoutUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(false);
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_H2D));
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_D2H));
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaCopyType(RT_MEMCPY_DIR_D2D_UB));
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaTaskType_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaTaskType(TS_TASK_TYPE_MEMCPY));
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaTaskType(TS_TASK_TYPE_KERNEL_AICORE));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaTaskType_WithoutUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(false);
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaTaskType(TS_TASK_TYPE_MEMCPY));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, ConvertCopyTypeToJettyType_H2DAndD2H)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_H2D), JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_D2H), JettyType::JETTY_TYPE_H2D);
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, ConvertCopyTypeToJettyType_D2D)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_D2D_UB), JettyType::JETTY_TYPE_D2D);
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, GetJettyTypeFromTask_NullTask)
{
    JettyType result = StreamCaptureJettyHandler::GetJettyTypeFromTask(nullptr);
    EXPECT_EQ(result, JettyType::JETTY_TYPE_MAX);
}

TEST_F(StreamCaptureJettyHandlerTest, GetJettyTypeFromTask_ValidTask)
{
    TaskInfo taskInfo = {};
    taskInfo.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    JettyType result = StreamCaptureJettyHandler::GetJettyTypeFromTask(&taskInfo);
    EXPECT_EQ(result, JettyType::JETTY_TYPE_H2D);
}

class StreamCaptureJettyHandlerIntegrationTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        GlobalMockObject::reset();
        Runtime* rtInstance = (Runtime*)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        originType_ = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtInstance->SetConnectUbFlag(true);
    }

    static void TearDownTestCase()
    {
        Runtime* rtInstance = (Runtime*)Runtime::Instance();
        rtInstance->SetChipType(originType_);
        GlobalContainer::SetRtChipType(originType_);
        rtInstance->SetDisableThread(false);
        rtInstance->SetConnectUbFlag(false);
    }

    virtual void SetUp()
    {
        GlobalMockObject::reset();
        int64_t hardwareVersion = ((ARCH_V100 << 16) | (CHIP_DAVID << 8) | (VER_NA));
        Driver* driver = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER(halGetDeviceInfo).stubs().will(invoke(StubDavidGetDeviceInfo));
        MOCKER_CPP_VIRTUAL(driver, &Driver::GetDevInfo)
            .stubs()
            .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&hardwareVersion, sizeof(hardwareVersion)))
            .will(returnValue(RT_ERROR_NONE));
        char* socVer = "Ascend950PR_9599";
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

        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyCreate)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyDestroy)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaJettyQuery)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaWqeConvert)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::AsyncDmaWqeFill)
            .stubs()
            .will(returnValue(RT_ERROR_NONE));

        rtSetDevice(0);

        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime*)Runtime::Instance())->SetIsUserSetSocVersion(false);
        device_ = ((Runtime*)Runtime::Instance())->DeviceRetain(0, 0);
        device_->SetChipType(CHIP_DAVID);

        stream_ = new Stream(device_, 0);
    }

    virtual void TearDown()
    {
        stream_ = nullptr;
        ((Runtime*)Runtime::Instance())->DeviceRelease(device_);
        ((Runtime*)Runtime::Instance())->SetIsUserSetSocVersion(false);
        GlobalMockObject::reset();
        rtDeviceReset(0);
    }

    Device* device_ = nullptr;
    Stream* stream_ = nullptr;
    static rtChipType_t originType_;
};
rtChipType_t StreamCaptureJettyHandlerIntegrationTest::originType_ = CHIP_DAVID;

TEST_F(StreamCaptureJettyHandlerIntegrationTest, HandleCaptureBegin_NullStream)
{
    TaskInfo taskInfo = {};
    taskInfo.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    rtError_t error = StreamCaptureJettyHandler::HandleCaptureBegin(nullptr, &taskInfo, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, HandleCaptureBegin_NonUbType)
{
    TaskInfo taskInfo = {};
    taskInfo.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t error = StreamCaptureJettyHandler::HandleCaptureBegin(stream_, &taskInfo, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Runtime::Instance()->SetConnectUbFlag(true);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, HandleCaptureEnd_NullStream)
{
    rtError_t error = StreamCaptureJettyHandler::HandleCaptureEnd(nullptr, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, HandleCaptureBegin_NullTask)
{
    rtError_t error = StreamCaptureJettyHandler::HandleCaptureBegin(stream_, nullptr, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, SyncWqeBufferToDevice_NullContext)
{
    JettyInfo jettyInfo = {};
    rtError_t error = StreamCaptureJettyHandler::SyncWqeBufferToDevice(stream_, nullptr, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, SyncWqeBufferToDevice_EmptyBuffers)
{
    JettyInfo jettyInfo = {};
    StreamCaptureJettyContext context;
    rtError_t error = StreamCaptureJettyHandler::SyncWqeBufferToDevice(stream_, &context, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, UpdateUbdmaSqeWithJettyInfo_NullStream)
{
    StreamCaptureJettyContext context;
    JettyInfo jettyInfo = {};
    rtError_t error = StreamCaptureJettyHandler::UpdateUbdmaSqeWithJettyInfo(nullptr, &context, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, UpdateUbdmaSqeWithJettyInfo_NullContext)
{
    JettyInfo jettyInfo = {};
    rtError_t error = StreamCaptureJettyHandler::UpdateUbdmaSqeWithJettyInfo(stream_, nullptr, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, UpdateUbdmaSqeWithJettyInfo_EmptyPositions)
{
    StreamCaptureJettyContext context;
    JettyInfo jettyInfo = {};
    rtError_t error = StreamCaptureJettyHandler::UpdateUbdmaSqeWithJettyInfo(stream_, &context, jettyInfo);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, HandleCaptureEnd_NoContext)
{
    rtError_t error = StreamCaptureJettyHandler::HandleCaptureEnd(stream_, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(error, RT_ERROR_NONE);
}



TEST_F(StreamCaptureJettyHandlerIntegrationTest, JettyManager_GetOrCreateCaptureJettyContext)
{
    JettyManager* mgr = stream_->Device_()->GetJettyManager();
    ASSERT_NE(mgr, nullptr);

    StreamCaptureJettyContext* ctx = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_H2D);
    ASSERT_NE(ctx, nullptr);
    EXPECT_EQ(ctx->jettyType, JettyType::JETTY_TYPE_H2D);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, JettyManager_GetOrCreateCaptureJettyContext_Existing)
{
    JettyManager* mgr = stream_->Device_()->GetJettyManager();
    ASSERT_NE(mgr, nullptr);

    StreamCaptureJettyContext* ctx1 = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_H2D);
    ASSERT_NE(ctx1, nullptr);

    StreamCaptureJettyContext* ctx2 = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_H2D);
    ASSERT_NE(ctx2, nullptr);
    EXPECT_EQ(ctx1, ctx2);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, JettyManager_BindJettyForStream)
{
    JettyManager* mgr = stream_->Device_()->GetJettyManager();
    ASSERT_NE(mgr, nullptr);

    StreamCaptureJettyContext* ctx = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_H2D);
    ASSERT_NE(ctx, nullptr);

    int32_t streamId = static_cast<int32_t>(stream_->Id_());
    rtError_t error = mgr->BindJettyForStream(streamId, nullptr, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, JettyManager_BindJettyForStream_AlreadyBound)
{
    JettyManager* mgr = stream_->Device_()->GetJettyManager();
    ASSERT_NE(mgr, nullptr);

    StreamCaptureJettyContext* ctx = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_D2D);
    ASSERT_NE(ctx, nullptr);

    int32_t streamId = static_cast<int32_t>(stream_->Id_());
    rtError_t error = mgr->BindJettyForStream(streamId, nullptr, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(error, RT_ERROR_NONE);

    // Set jettyHandle to non-zero to simulate already bound state
    ctx->jettyHandle = 1;
    error = mgr->BindJettyForStream(streamId, nullptr, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(StreamCaptureJettyHandlerIntegrationTest, JettyManager_GetJettyInfoForStream_WithJetty)
{
    JettyManager* mgr = stream_->Device_()->GetJettyManager();
    ASSERT_NE(mgr, nullptr);

    StreamCaptureJettyContext* ctx = mgr->GetOrCreateCaptureJettyContext(stream_, JettyType::JETTY_TYPE_H2D);
    ASSERT_NE(ctx, nullptr);

    int32_t streamId = static_cast<int32_t>(stream_->Id_());
    rtError_t bindError = mgr->BindJettyForStream(streamId, nullptr, JettyType::JETTY_TYPE_H2D);
    ASSERT_EQ(bindError, RT_ERROR_NONE);

    JettyInfo jettyInfo = {};
    rtError_t error = mgr->GetJettyInfoForStream(streamId, JettyType::JETTY_TYPE_H2D, jettyInfo);
    // GetJettyInfoForStream needs non-zero jettyHandle and matching pool entry
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

class JettyManagerTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        Driver* driver = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemAlloc).stubs().will(invoke(StubHostMemAlloc));
        MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemFree).stubs().will(invoke(StubHostMemFree));

        manager_ = new JettyManager(0);
    }
    virtual void TearDown()
    {
        delete manager_;
        manager_ = nullptr;
        GlobalMockObject::reset();
    }
    JettyManager* manager_ = nullptr;
};

TEST_F(JettyManagerTest, GetCaptureJettyContext_NotFound)
{
    StreamCaptureJettyContext* ctx = manager_->GetCaptureJettyContext(999, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(ctx, nullptr);
}

TEST_F(JettyManagerTest, GetCaptureJettyContext_NotFound_D2D)
{
    StreamCaptureJettyContext* ctx = manager_->GetCaptureJettyContext(888, JettyType::JETTY_TYPE_D2D);
    EXPECT_EQ(ctx, nullptr);
}

TEST_F(JettyManagerTest, DestroyCaptureJettyContext_NotExist)
{
    manager_->DestroyCaptureJettyContext(999, JettyType::JETTY_TYPE_H2D);
    StreamCaptureJettyContext* ctx = manager_->GetCaptureJettyContext(999, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(ctx, nullptr);
}

TEST_F(JettyManagerTest, ReleaseJettyForStream_NoJetty)
{
    rtError_t error = manager_->ReleaseJettyForStream(999, JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(JettyManagerTest, GetJettyInfoForStream_NoContext)
{
    JettyInfo info;
    rtError_t error = manager_->GetJettyInfoForStream(999, JettyType::JETTY_TYPE_H2D, info);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}