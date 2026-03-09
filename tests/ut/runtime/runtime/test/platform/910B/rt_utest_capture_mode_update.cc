/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#define private public
#define protected public
#include "runtime.hpp"
#include "model.hpp"
#include "raw_device.hpp"
#include module.hpp"
#include "notify.hpp"
#include "event.hpp"
#include "task_info.hpp"
#include "task_info.h"
#include "ffts_task.h"
#include "device/device_error_proc.hpp"
#include "program.hpp"
#include "uma_arg_loader.hpp"
#include "npu_driver.hpp"
#include "ctrl_res_pool.hpp"
#include "stream_sqcq_manage.hpp"
#include "davinci_kernel_task.h"
#include "profiler.hpp"
#include "rdma_task.h"
#include "thread_local_container.hpp"
#undef private
#undef protected

using namespace testing;
using namespace cce::runtime;

class CloudV2CaptureModelUpdateTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {}

    static void TearDownTestCase()
    {}

    virtual void SetUp()
    {
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        isCfgOpWaitTaskTimeout = rtInstance->timeoutConfig_.isCfgOpWaitTaskTimeout;
        isCfgOpExcTaskTimeout = rtInstance->timeoutConfig_.isCfgOpExcTaskTimeout;
        rtInstance->timeoutConfig_.isCfgOpWaitTaskTimeout = false;
        rtInstance->timeoutConfig_.isCfgOpExcTaskTimeout = false;
        rtSetDevice(0);
        Device *device = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
        MOCKER_CPP_VIRTUAL(device, &Device::CheckFeatureSupport)
            .stubs()
            .with(eq(TS_FEATURE_SOFTWARE_SQ_ENABLE))
            .will(returnValue(true));
    }

    virtual void TearDown()
    {
        rtDeviceReset(0);
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->timeoutConfig_.isCfgOpWaitTaskTimeout = isCfgOpWaitTaskTimeout;
        rtInstance->timeoutConfig_.isCfgOpExcTaskTimeout = isCfgOpExcTaskTimeout;
        GlobalMockObject::verify();
    }

private:
    rtChipType_t oldChipType;
    bool isCfgOpWaitTaskTimeout{false};
    bool isCfgOpExcTaskTimeout{false};
};

TEST_F(CloudV2CaptureModelUpdateTest, rtTaskGetKernelParams_Success)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0, &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTaskKernelParams_t params;
    ret = rtTaskGetKernelParams(task, &params);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(params.type, RT_TASK_KERNEL);
    EXPECT_EQ(params.flag, RT_TASK_VALID);
    EXPECT_EQ(params.funcHandle, kernel);
    EXPECT_EQ(params.argsHandle, argsHandle);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtTaskSetKernelParams_Success)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_STREAM_CAPTURE_MODE_THREAD_LOCAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0, &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t newKernel = (rtKernel_t)0xABCDEF012;
    rtArgsHandle_t newArgsHandle = (rtArgsHandle_t)0xDEF12345;

    rtTaskKernelParams_t params;
    params.type = RT_TASK_KERNEL;
    params.flag = RT_TASK_VALID;
    params.funcHandle = newKernel;
    params.argsHandle = newArgsHandle;
    params.cfg = nullptr;
    params.numBlocks = 1;

    ret = rtTaskSetKernelParams(task, &params);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtTaskSetKernelParams_DisableTask)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0, &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTaskKernelParams_t params;
    params.type = RT_TASK_KERNEL;
    params.flag = RT_TASK_INVALID;

    ret = rtTaskSetKernelParams(task, &params);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtModelUpdate_Success)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0, &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t newKernel = (rtKernel_t)0xABCDEF012;
    rtArgsHandle_t newArgsHandle = (rtArgsHandle_t)0xDEF12345;

    rtTaskKernelParams_t params;
    params.type = RT_TASK_KERNEL;
    params.flag = RT_TASK_VALID;
    params.funcHandle = newKernel;
    params.argsHandle = newArgsHandle;
    params.cfg = nullptr;
    params.numBlocks = 1;

    ret = rtTaskSetKernelParams(task, &params);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelUpdate(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtModelUpdate_MultipleTasks)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task1, task2;
    ret = rtModelGetTask(model, 0, 0, &task1);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelGetTask(model, 0, 1, &task2);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t newKernel = (rtKernel_t)0xABCDEF012;
    rtArgsHandle_t newArgsHandle = (rtArgsHandle_t)0xDEF12345;

    rtTaskKernelParams_t params1, params2;
    params1.type = RT_TASK_KERNEL;
    params1.flag = RT_TASK_VALID;
    params1.funcHandle = newKernel;
    params1.argsHandle = newArgsHandle;
    params1.cfg = nullptr;
    params1.numBlocks = 1;

    params2.type = RT_TASK_KERNEL;
    params2.flag = RT_TASK_VALID;
    params2.funcHandle = newKernel;
    params2.argsHandle = newArgsHandle;
    params2.cfg = nullptr;
    params2.numBlocks = 1;

    ret = rtTaskSetKernelParams(task1, &params1);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtTaskSetKernelParams(task2, &params2);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelUpdate(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtModelUpdate_StatusCheck)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0, &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t newKernel = (rtKernel_t)0xABCDEF012;
    rtArgsHandle_t newArgsHandle = (rtArgsHandle_t)0xDEF12345;

    rtTaskKernelParams_t params;
    params.type = RT_TASK_KERNEL;
    params.flag = RT_TASK_VALID;
    params.funcHandle = newKernel;
    params.argsHandle = newArgsHandle;
    params.cfg = nullptr;
    params.numBlocks = 1;

    ret = rtTaskSetKernelParams(task, &params);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelUpdate(model);
    EXPECT_EQ(ret) = RT_ERROR_NONE;

    rtTaskKernelParams_t getParams;
    ret = rtTaskGetKernelParams(task, &getParams);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(getParams.funcHandle, newKernel);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtTaskSetKernelParams_InvalidParams)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTask_t task;
    ret = rtModelGetTask(model, 0, 0) &task);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtTaskKernelParams_t params;
    params.type = RT_TASK_KERNEL;
    params.flag = RT_TASK_VALID;
    params.funcHandle = nullptr;
    params.argsHandle = nullptr;
    params.cfg = nullptr;
    params.numBlocks = 0;

    ret = rtTaskSetKernelParams(task, &params);
    EXPECT_NE(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}

TEST_F(CloudV2CaptureModelUpdateTest, rtModelUpdate_WithoutSetParams)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtSocType_t socType = GlobalContainer::GetSocType();
    GlobalContainer::SetSocType(OC_ASCEND910B2);

    rtContext_t ctx;
    rtError_t ret = rtCtxCreate(&ctx, 0, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtStream_t stream;
    ret = rtStreamCreate(&stream, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamBeginCapture(stream, RT_STREAM_CAPTURE_MODE_GLOBAL);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtKernel_t kernel = (rtKernel_t)0x12345678;
    rtArgsHandle_t argsHandle = (rtArgsHandle_t)0x87654321;

    rtFftsPlusTaskInfo_t fftsPlusTaskInfo;
    fftsPlusTaskInfo.fftsPlusSqe = nullptr;
    rtFftsPlusKernelLaunchCfg_t kernelLaunchCfg = {};
    fftsPlusTaskInfo.kernelLaunchCfg = &kernelLaunchCfg;

    ret = rtKernelLaunch(stream, kernel, argsHandle, &fftsPlusTaskInfo);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtModel_t model;
    ret = rtStreamEndCapture(stream, &model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtModelUpdate(model);
    EXPECT_NE(ret, RT_ERROR_NONE);

    ret = rtModelDestroy(model);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtStreamDestroy(stream);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    ret = rtCtxDestroy(ctx);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    GlobalContainer::SetSocType(socType);
    GlobalMockObject::verify();
}
