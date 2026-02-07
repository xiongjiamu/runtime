/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <malloc.h>
#include <stdio.h>
#include <cstdio>
#include <stdlib.h>
 
#include <cstdio>
#include <stdlib.h>
 
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "engine.hpp"
#include "event.hpp"
#include "task_res.hpp"
#include "ctrl_stream.hpp"
#include "coprocessor_stream.hpp"
#include "tsch_stream.hpp"
#include "engine_stream_observer.hpp"
#include "stream_sqcq_manage.hpp"
#include "scheduler.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#include "task_info.hpp"
#include "async_hwts_engine.hpp"
#include "profiler.hpp"
#undef private
#undef protected
#include "ffts_task.h"
#include "context.hpp"
#include "securec.h"
#include "api.hpp"
#include "api_impl.hpp"
#include "api_profile_decorator.hpp"
#include "api_profile_log_decorator.hpp"
#include "npu_driver.hpp"
#include "task_submit.hpp"
#include "capture_model_utils.hpp"
#include "thread_local_container.hpp"
#include "capture_adapt.hpp"
using namespace testing;
using namespace cce::runtime;
 
class QuataContextTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
 
    }
 
    static void TearDownTestCase()
    {
 
    }
 
    virtual void SetUp()
    {
        std::cout << "QuataContextTest SetUp" << std::endl;
        rtSetDevice(0);
        std::cout << "QuataContextTest SetUp end" << std::endl;
    }
 
    virtual void TearDown()
    {
        std::cout << "QuataContextTest TearDown" << std::endl;
        GlobalMockObject::verify();
        rtDeviceReset(0);
        std::cout << "QuataContextTest TearDown end" << std::endl;
    }
};
 
TEST_F(QuataContextTest, get_dev_resource)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, get_dev_resource_parm)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(nullptr, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, 100, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_BANDWITH);
    EXPECT_NE(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, get_aicorenum_form_dev_resource)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    uint32_t totalAicoreNr = 0;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtAicoreResGetCoreNr(&res, &totalAicoreNr);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(totalAicoreNr, res.aicoreRes.coreNr);
}
 
TEST_F(QuataContextTest, get_aicorenum_form_dev_resource_parm)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    uint32_t totalAicoreNr = 0;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtAicoreResGetCoreNr(nullptr, &totalAicoreNr);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtAicoreResGetCoreNr(&res, nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, cut_dev_resource)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtDevResource res_cut = {};
    uint32_t cutAicoreNr = 0;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    cutAicoreNr = res.aicoreRes.coreNr / 2;   
 
    error = rtAicoreResCut(&res, &res_cut, cutAicoreNr);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(cutAicoreNr, res_cut.aicoreRes.coreNr);
}
 
TEST_F(QuataContextTest, cut_dev_resource_parm)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtDevResource res_cut = {};
    uint32_t cutAicoreNr = 0;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtGetDevResource(&res, devId, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    cutAicoreNr = res.aicoreRes.coreNr;
 
    error = rtAicoreResCut(nullptr, &res_cut, cutAicoreNr);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtAicoreResCut(&res, nullptr, cutAicoreNr);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    cutAicoreNr = 100;
 
    error = rtAicoreResCut(&res, &res_cut, cutAicoreNr);
    EXPECT_NE(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, creat_quata_ctx)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtQuotaCtx_t quotaCtx = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, creat_quata_ctx_parm)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtQuotaCtx_t quotaCtx = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    res.aicoreRes.coreNr++;  // coreNr != bits(bitmap)
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    res.aicoreRes.coreNr = 0;
    res.aicoreRes.bitmap = 0;
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_NE(error, RT_ERROR_NONE);
}
 
 
TEST_F(QuataContextTest, set_current_quata_ctx)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtQuotaCtx_t quotaCtx = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxSetCurrent(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, get_dev_res_form_ctx)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtDevResource res_ctx = {};
    rtQuotaCtx_t quotaCtx = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxGetDevResource(quotaCtx, &res_ctx, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(res_ctx.devId, res.devId);
    EXPECT_EQ(res_ctx.type, res.type);
    EXPECT_EQ(res_ctx.aicoreRes.bitmap, res.aicoreRes.bitmap);
    EXPECT_EQ(res_ctx.aicoreRes.coreNr, res.aicoreRes.coreNr);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, get_dev_res_form_ctx_parm)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtDevResource res_ctx = {};
    rtQuotaCtx_t quotaCtx = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxGetDevResource(nullptr, &res_ctx, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxGetDevResource(quotaCtx, nullptr, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxGetDevResource(quotaCtx, &res_ctx, DEV_RESOURCE_TYPE_BANDWITH);
    EXPECT_NE(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, change_ctx_dev_res)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtDevResource res_change = {};
    rtDevResource res_ctx = {};
    rtQuotaCtx_t quotaCtx = nullptr;
    uint32_t cutAicoreNr = 10;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtAicoreResCut(&res, &res_change, cutAicoreNr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxChange(quotaCtx, &res_change, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxGetDevResource(quotaCtx, &res_ctx, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(res_ctx.devId, res_change.devId);
    EXPECT_EQ(res_ctx.type, res_change.type);
    EXPECT_EQ(res_ctx.aicoreRes.bitmap, res_change.aicoreRes.bitmap);
    EXPECT_EQ(res_ctx.aicoreRes.coreNr, res_change.aicoreRes.coreNr);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, creat_quata_ctx_stream)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtQuotaCtx_t quotaCtx = nullptr;
    rtStream_t stream = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP(&Context::StreamCreate).stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
 
    error = rtQuotaCtxStreamCreate(&stream, quotaCtx, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, get_quata_ctx_from_stream)
{
    int32_t devId;
    rtError_t error;
    rtDevResource res = {};
    rtQuotaCtx_t quotaCtx = nullptr;
    rtQuotaCtx_t quotaCtx_stream = nullptr;
    rtStream_t stream = nullptr;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    res.devId = devId;
    res.type = DEV_RESOURCE_TYPE_AICORE;
    res.aicoreRes.coreNr = 20;
    res.aicoreRes.bitmap = 0b11111111111111111111;
 
    MOCKER_CPP(&Context::ExecuteAicoreKernelDrive)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = rtQuotaCtxCreate(&quotaCtx, &res, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxStreamCreate(&stream, quotaCtx, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtStreamGetQuotaCtx(stream, &quotaCtx_stream);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    error = rtQuotaCtxDestroy(quotaCtx);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, execute_aicore_kernel_drive)
{
    int32_t devId;
    Context *ctx = NULL;
    Stream *stream = nullptr;
    rtError_t error;
    Device *device = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
    void *memBase = (void*)100;
 
    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Context *curCtx = Runtime::Instance()->CurrentContext();
 
    Api *api = Api::Instance();
    MOCKER_CPP_VIRTUAL(api, &Api::CpuKernelLaunchExWithArgs).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(device->Driver_(), &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memBase, sizeof(memBase)), any(), any(), any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(device->Driver_(), &Driver::MemCopySync)
       .stubs()
       .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(device->Driver_(), &Driver::DevMemFree)
       .stubs()
       .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&Stream::Synchronize)
        .defaults()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = curCtx->ExecuteAicoreKernelDrive(MY_LOG_DEBUG, FUNC_SET_SQ_POOL_ID, 1,
            0b1111, 0, devId, stream);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    ((Runtime *)Runtime::Instance())->DeviceRelease(device);
}
 
TEST_F(QuataContextTest, apiDecorator_test)
{
    rtError_t error;
    ApiImpl impl;
    Stream *stm = nullptr;
    ApiDecorator apiDecorator(&impl);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxStreamCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxStreamCreate(nullptr, nullptr, 0, 0, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxCreate(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxSetCurrent)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxSetCurrent(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxChange)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxChange(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxDestroy)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxDestroy(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::StreamGetQuotaCtx)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.StreamGetQuotaCtx(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResGetCoreNr)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.AicoreResGetCoreNr(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResCut)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.AicoreResCut(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::GetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.GetDevResource(nullptr, 0, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxGetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiDecorator.QuotaCtxGetDevResource(nullptr, nullptr, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, apiProfileDecorator_test)
{
    rtError_t error;
    ApiImpl impl;
 
    Profiler profiler(&impl);
    ApiProfileDecorator apiProfileDecorator(&impl, &profiler);
    
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxStreamCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxStreamCreate(nullptr, nullptr, 0, 0, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxCreate(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxSetCurrent)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxSetCurrent(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxChange)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxChange(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxDestroy)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxDestroy(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::StreamGetQuotaCtx)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.StreamGetQuotaCtx(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResGetCoreNr)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.AicoreResGetCoreNr(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResCut)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.AicoreResCut(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::GetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.GetDevResource(nullptr, 0, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxGetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileDecorator.QuotaCtxGetDevResource(nullptr, nullptr, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
}
 
TEST_F(QuataContextTest, apiProfileLogDecorator_test)
{
    rtError_t error;
    ApiImpl impl;
 
    Profiler profiler(&impl);
    ApiProfileLogDecorator apiProfileLogDecorator(&impl, &profiler);
    
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxStreamCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxStreamCreate(nullptr, nullptr, 0, 0, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxCreate)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxCreate(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxSetCurrent)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxSetCurrent(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxChange)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxChange(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxDestroy)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxDestroy(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::StreamGetQuotaCtx)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.StreamGetQuotaCtx(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResGetCoreNr)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.AicoreResGetCoreNr(nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::AicoreResCut)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.AicoreResCut(nullptr, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::GetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.GetDevResource(nullptr, 0, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
 
    MOCKER_CPP_VIRTUAL(impl, &ApiImpl::QuotaCtxGetDevResource)
        .stubs()
        .with()
        .will(returnValue(RT_ERROR_NONE));
    error = apiProfileLogDecorator.QuotaCtxGetDevResource(nullptr, nullptr, DEV_RESOURCE_TYPE_AICORE);
    EXPECT_EQ(error, RT_ERROR_NONE);
}