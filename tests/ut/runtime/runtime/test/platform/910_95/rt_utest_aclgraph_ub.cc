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

        rtSetDevice(0);

        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime*)Runtime::Instance())->SetIsUserSetSocVersion(false);
        device_ = ((Runtime*)Runtime::Instance())->DeviceRetain(0, 0);

        device_->SetChipType(CHIP_DAVID);
        engine_ = ((RawDevice*)device_)->engine_;
        jettyPool_ = &JettyPool::Instance();
        std::cout << "JettyPoolTest SetUp end" << std::endl;
    }

    virtual void TearDown()
    {
        std::cout << "JettyPoolTest TearDown start" << std::endl;
        engine_ = nullptr;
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

class StreamCaptureJettyContextTest : public testing::Test {
protected:
    virtual void SetUp() { context_ = new StreamCaptureJettyContext(); }
    virtual void TearDown() { delete context_; }
    StreamCaptureJettyContext* context_ = nullptr;
};

TEST_F(StreamCaptureJettyContextTest, AppendWqe_Success)
{
    context_->capacity = 10;
    context_->wqeBuffers.push_back(std::unique_ptr<uint8_t[]>(new uint8_t[10 * 64]));

    uint8_t data[64] = {1, 2, 3};
    uint32_t wqeIndex = 0;
    rtError_t error = context_->AppendWqe(data, 64, wqeIndex);

    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(wqeIndex, 0U);
    EXPECT_EQ(context_->validWqeCount, 1U);
}

TEST_F(StreamCaptureJettyContextTest, AppendWqe_NullData)
{
    context_->capacity = 10;
    uint32_t wqeIndex = 0;
    rtError_t error = context_->AppendWqe(nullptr, 64, wqeIndex);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyContextTest, AppendWqe_InvalidLen)
{
    context_->capacity = 10;
    uint8_t data[64] = {0};
    uint32_t wqeIndex = 0;
    rtError_t error = context_->AppendWqe(data, 0, wqeIndex);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyContextTest, AppendWqe_ExceedCapacity)
{
    context_->capacity = 1;
    context_->validWqeCount = 1;
    context_->wqeBuffers.push_back(std::unique_ptr<uint8_t[]>(new uint8_t[1 * 64]));

    uint8_t data[64] = {0};
    uint32_t wqeIndex = 0;
    rtError_t error = context_->AppendWqe(data, 64, wqeIndex);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(StreamCaptureJettyContextTest, AppendNopWqe_Success)
{
    context_->capacity = 10;
    context_->wqeBuffers.push_back(std::unique_ptr<uint8_t[]>(new uint8_t[10 * 64]));

    uint8_t nopData[64] = {0xFF};
    rtError_t error = context_->AppendNopWqe(nopData, 64, 3);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(context_->validWqeCount, 3U);
}

TEST_F(StreamCaptureJettyContextTest, AppendNopWqe_NullData)
{
    rtError_t error = context_->AppendNopWqe(nullptr, 64, 1);
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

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

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_H2D_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    TaskInfo task = {};
    task.type = TS_TASK_TYPE_MEMCPY;
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_D2H_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    TaskInfo task = {};
    task.type = TS_TASK_TYPE_MEMCPY;
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_D2H;
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_D2D_ub_WithUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    TaskInfo task = {};
    task.type = TS_TASK_TYPE_MEMCPY;
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_D2D_UB;
    EXPECT_TRUE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_WithoutUbFlag)
{
    Runtime::Instance()->SetConnectUbFlag(false);
    TaskInfo task = {};
    task.type = TS_TASK_TYPE_MEMCPY;
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_D2H;
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_D2D_UB;
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaType(&task));
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_TaskTypeNotMemcpy)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    TaskInfo task = {};
    task.type = TS_TASK_TYPE_KERNEL_AICORE;
    task.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DIR_H2D;
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaType(&task));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, IsUbDmaType_NullTask)
{
    Runtime::Instance()->SetConnectUbFlag(true);
    EXPECT_FALSE(StreamCaptureJettyHandler::IsUbDmaType(nullptr));
    Runtime::Instance()->SetConnectUbFlag(false);
}

TEST_F(StreamCaptureJettyHandlerTest, ConvertCopyTypeToJettyType_H2D)
{
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_H2D), JettyType::JETTY_TYPE_H2D);
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_D2H), JettyType::JETTY_TYPE_H2D);
}

TEST_F(StreamCaptureJettyHandlerTest, ConvertCopyTypeToJettyType_D2D)
{
    EXPECT_EQ(StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(RT_MEMCPY_DIR_D2D_UB), JettyType::JETTY_TYPE_D2D);
}

TEST_F(StreamCaptureJettyHandlerTest, GetJettyTypeFromTask_Null)
{
    EXPECT_EQ(StreamCaptureJettyHandler::GetJettyTypeFromTask(nullptr), JettyType::JETTY_TYPE_MAX);
}

class JettyManagerTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        Driver* driver = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemAlloc).stubs().will(invoke(StubHostMemAlloc));
        MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemFree).stubs().will(invoke(StubHostMemFree));

        manager_ = &JettyManager::Instance();
        manager_->Init(0);
    }
    virtual void TearDown()
    {
        manager_->Clear();
        GlobalMockObject::reset();
    }
    JettyManager* manager_ = nullptr;
};

TEST_F(JettyManagerTest, Instance)
{
    JettyManager& inst1 = JettyManager::Instance();
    JettyManager& inst2 = JettyManager::Instance();
    EXPECT_EQ(&inst1, &inst2);
}

TEST_F(JettyManagerTest, Init)
{
    JettyManager& mgr = JettyManager::Instance();
    rtError_t error = mgr.Init(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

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

TEST_F(JettyManagerTest, ReleaseAllJettysForStream) { manager_->ReleaseAllJettysForStream(999); }