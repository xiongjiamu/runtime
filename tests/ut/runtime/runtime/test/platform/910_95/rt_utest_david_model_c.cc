/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <iostream>
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "api.hpp"
#include "api_impl_david.hpp"
#include "engine.hpp"
#include "stream.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#include "task_info.hpp"
#include "context.hpp"
#include "stream_david.hpp"
#undef private
#undef protected
#include "model_c.hpp"
#include "securec.h"
#include "npu_driver.hpp"
#include "../../rt_utest_config_define.hpp"
#include "rt_unwrap.h"
#include "model_maintaince_task.h"
#include "model_to_aicpu_task.h"

using namespace testing;
using namespace cce::runtime;
extern int64_t g_device_driver_version_stub;
static rtChipType_t g_chipType;

static TaskInfo g_mockTaskInfo = {};
static rtError_t AllocTaskInfoSuccessMock(TaskInfo** tsk, Stream* stm, uint32_t& pos) {
    *tsk = &g_mockTaskInfo;
    pos = 0U;
    return RT_ERROR_NONE;
}
static drvError_t stubDavidGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_VERSION) {
            *value = PLATFORMCONFIG_DAVID_950PR_9599;
        } else if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_CORE_NUM) {
            *value = g_device_driver_version_stub;
        } else {
            *value = 0;
        }
    }
    return DRV_ERROR_NONE;
}

class TaskTestDavidModelC : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        MOCKER(halGetDeviceInfo).stubs().will(invoke(stubDavidGetDeviceInfo));
        char *socVer = "Ascend950PR_9599";
        MOCKER(halGetSocVersion).stubs().with(mockcpp::any(), outBoundP(socVer, strlen("Ascend950PR_9599")), mockcpp::any()).will(returnValue(DRV_ERROR_NONE));
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        g_chipType = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtInstance->SetConnectUbFlag(false);
    }

    static void TearDownTestCase()
    {
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetChipType(g_chipType);
        GlobalContainer::SetRtChipType(g_chipType);
        rtInstance->SetDisableThread(false);
        rtInstance->SetConnectUbFlag(false);
    }

    virtual void SetUp()
    {
        int64_t hardwareVersion = ((ARCH_V100 << 16) | (CHIP_DAVID << 8) | (VER_NA));
        Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL(driver,
            &Driver::GetDevInfo).stubs().with(mockcpp::any(), mockcpp::any(), mockcpp::any(),outBoundP(&hardwareVersion, sizeof(hardwareVersion)))
            .will(returnValue(RT_ERROR_NONE));
        char *socVer = "Ascend950PR_9599";
        MOCKER(halGetSocVersion).stubs().with(mockcpp::any(), outBoundP(socVer, strlen("Ascend950PR_9599")), mockcpp::any()).will(returnValue(DRV_ERROR_NONE));

        MOCKER_CPP_VIRTUAL(driver, &Driver::StreamBindLogicCq)
                .stubs()
                .will(returnValue(RT_ERROR_NONE));

        MOCKER_CPP_VIRTUAL(driver, &Driver::StreamUnBindLogicCq)
                .stubs()
                .will(returnValue(RT_ERROR_NONE));

        bool enable = false;
        MOCKER_CPP_VIRTUAL(driver,
            &Driver::GetSqEnable).stubs().with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBound(enable))
            .will(returnValue(RT_ERROR_NONE));

        MOCKER_CPP_VIRTUAL(driver, &Driver::SetSqHead)
                .stubs()
                .will(returnValue(RT_ERROR_NONE));
        MOCKER_CPP_VIRTUAL(driver, &Driver::EnableSq)
                .stubs()
                .will(returnValue(RT_ERROR_NONE));
        rtSetDevice(0);

        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        device_ = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
        device_->SetChipType(CHIP_DAVID);
        engine_ = ((RawDevice *)device_)->engine_;

        rtError_t res = rtStreamCreate(&streamHandle_, 0);
        EXPECT_EQ(res, RT_ERROR_NONE);
        stream_ = rt_ut::UnwrapOrNull<Stream>(streamHandle_);

        stream_->SetSqMemAttr(false);
        ((RawDevice *)(stream_->Device_()))->PrimaryStream_()->SetSqBaseAddr(0U);
    }

    virtual void TearDown()
    {
        while (stream_->GetPendingNum() > 0) {
            stream_->pendingNum_.Sub(1U);
        }
        while (engine_->GetPendingNum() > 0) {
            engine_->pendingNum_.Set(0U);
        }
        rtStreamDestroy(streamHandle_);
        stream_ = nullptr;
        engine_ = nullptr;
        ((Runtime *)Runtime::Instance())->DeviceRelease(device_);
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        rtDeviceReset(0);
        GlobalMockObject::reset();
    }

public:
    Device *device_ = nullptr;
    Stream *stream_ = nullptr;
    Engine *engine_ = nullptr;
    rtStream_t streamHandle_ = 0;
};

TEST_F(TaskTestDavidModelC, TestModelDebugRegister_CheckTaskCanSendFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    uint32_t streamId = 0U;
    uint32_t taskId = 0U;
    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t ret = ModelDebugRegister(mdl, 0, nullptr, &streamId, &taskId, stream_);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestModelDebugRegister_AllocTaskInfoFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    uint32_t streamId = 0U;
    uint32_t taskId = 0U;
    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(returnValue(RT_ERROR_MEMORY_ALLOCATION));

    rtError_t ret = ModelDebugRegister(mdl, 0, nullptr, &streamId, &taskId, stream_);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestModelDebugRegister_SyncTimeout)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    uint32_t streamId = 0U;
    uint32_t taskId = 0U;
    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(DebugRegisterTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(stream_, &Stream::Synchronize).stubs().will(returnValue(RT_ERROR_STREAM_SYNC_TIMEOUT));

    rtError_t ret = ModelDebugRegister(mdl, 0, nullptr, &streamId, &taskId, stream_);
    EXPECT_EQ(ret, RT_ERROR_STREAM_SYNC_TIMEOUT);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestModelDebugUnRegister_CheckTaskCanSendFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);
    mdl->SetDebugRegister(true);

    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t ret = ModelDebugUnRegister(mdl, stream_);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestModelDebugUnRegister_AllocTaskInfoFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);
    mdl->SetDebugRegister(true);

    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(returnValue(RT_ERROR_MEMORY_ALLOCATION));

    rtError_t ret = ModelDebugUnRegister(mdl, stream_);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestModelDebugUnRegister_SyncTimeout)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);
    mdl->SetDebugRegister(true);

    MOCKER_CPP_VIRTUAL(device_, &Device::IsSupportFeature)
        .stubs().will(returnValue(false));
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(DebugUnRegisterTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(stream_, &Stream::Synchronize).stubs().will(returnValue(RT_ERROR_STREAM_SYNC_TIMEOUT));

    rtError_t ret = ModelDebugUnRegister(mdl, stream_);
    EXPECT_EQ(ret, RT_ERROR_STREAM_SYNC_TIMEOUT);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestAicpuMdlDestroy_CheckTaskCanSendFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t ret = AicpuMdlDestroy(mdl);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestAicpuMdlDestroy_AllocTaskInfoFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(returnValue(RT_ERROR_MEMORY_ALLOCATION));

    rtError_t ret = AicpuMdlDestroy(mdl);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestAicpuMdlDestroy_SyncTimeout)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(ModelToAicpuTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(stream_, &Stream::Synchronize).stubs().will(returnValue(RT_ERROR_STREAM_SYNC_TIMEOUT));

    rtError_t ret = AicpuMdlDestroy(mdl);
    EXPECT_EQ(ret, RT_ERROR_STREAM_SYNC_TIMEOUT);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestAicpuMdlDestroy_SyncError)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(ModelToAicpuTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(stream_, &Stream::Synchronize).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t ret = AicpuMdlDestroy(mdl);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestMdlBindTaskSubmit_CheckTaskCanSendFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    rtStream_t stream;
    error = rtStreamCreate(&stream, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Stream *stm = rt_ut::UnwrapOrNull<Stream>(stream);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t ret = MdlBindTaskSubmit(mdl, stm, 0U);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtStreamDestroy(stream), RT_ERROR_NONE);
    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestMdlBindTaskSubmit_MaintainceTaskInitFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    rtStream_t stream;
    error = rtStreamCreate(&stream, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Stream *stm = rt_ut::UnwrapOrNull<Stream>(stream);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(DavidModelMaintainceTaskInit).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));
    MOCKER(TaskUnInitProc).stubs();
    MOCKER(TaskRollBack).stubs();

    rtError_t ret = MdlBindTaskSubmit(mdl, stm, 0U);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtStreamDestroy(stream), RT_ERROR_NONE);
    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestMdlBindTaskSubmit_SendTaskFail)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    rtStream_t stream;
    error = rtStreamCreate(&stream, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Stream *stm = rt_ut::UnwrapOrNull<Stream>(stream);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoSuccessMock));
    MOCKER(DavidModelMaintainceTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));
    MOCKER(TaskUnInitProc).stubs();
    MOCKER(TaskRollBack).stubs();

    rtError_t ret = MdlBindTaskSubmit(mdl, stm, 0U);
    EXPECT_NE(ret, RT_ERROR_NONE);

    EXPECT_EQ(rtStreamDestroy(stream), RT_ERROR_NONE);
    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestMdlAddEndGraph_EndGraphNumExceed)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    mdl->IncEndGraphNum();

    rtError_t ret = MdlAddEndGraph(mdl, stream_, 0U);
    EXPECT_EQ(ret, RT_ERROR_MODEL_ENDGRAPH);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}

TEST_F(TaskTestDavidModelC, TestMdlAddEndGraph_StreamNotBoundToModel)
{
    rtModel_t model = nullptr;
    rtError_t error = rtModelCreate(&model, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Model *mdl = rt_ut::UnwrapOrNull<Model>(model);
    ASSERT_NE(mdl, nullptr);

    rtError_t ret = MdlAddEndGraph(mdl, stream_, 0U);
    EXPECT_EQ(ret, RT_ERROR_STREAM_INVALID);

    EXPECT_EQ(rtModelDestroy(model), RT_ERROR_NONE);
}
