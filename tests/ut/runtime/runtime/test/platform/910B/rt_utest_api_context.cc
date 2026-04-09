/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#include "config.h"
#include "runtime.hpp"
#include "runtime/context.h"
#include "rt_error_codes.h"
#include "api_impl.hpp"
#include "api_decorator.hpp"
#include "api_profile_log_decorator.hpp"
#include "api_profile_decorator.hpp"
#include "profiler.hpp"
#include "binary_loader.hpp"
#include "../../common/rt_utest_context_reset_helper.hpp"
#undef private


using namespace testing;
using namespace cce::runtime;

class CloudV2ApiContextTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        std::cout<<"CloudV2ApiContextTest test start start. "<<std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout<<"CloudV2ApiContextTest test start end. "<<std::endl;

    }

    virtual void SetUp()
    {
        ut::SetUpApiContextTest();
    }

    virtual void TearDown()
    {
        ut::TearDownApiContextTest();
    }
};

TEST_F(CloudV2ApiContextTest, TestRtsCtxDestroy)
{
    rtError_t error;
    error = rtsCtxDestroy(NULL);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(CloudV2ApiContextTest, TestRtsCtxGetAndSetCurrent)
{
    rtError_t error;
    int32_t state = 0;
    int32_t devId = 0;
    uint32_t flag;
    error = rtsGetPrimaryCtxState(devId, &flag, &state);
    EXPECT_EQ(error, RT_ERROR_NONE);


    rtContext_t ctxA, ctxB, ctxC;
    rtContext_t current = NULL;
    int32_t currentDevId = -1;

    error = rtsCtxGetCurrent(NULL);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtCtxGetDevice(&currentDevId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(currentDevId, devId);

    error = rtsGetPrimaryCtxState(devId, &flag, &state);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsCtxCreate(&ctxA, 0, devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsCtxCreate(&ctxB, 0, devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsCtxCreate(&ctxC, 1, devId);
    EXPECT_EQ(error,  ACL_ERROR_RT_PARAM_INVALID);

    error = rtsCtxSetCurrent(ctxA);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtCtxGetDevice(&currentDevId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(currentDevId, devId);

    error = rtsCtxGetCurrent(&current);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(current, ctxA);

    error = rtsCtxSetCurrent(ctxB);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtCtxGetDevice(&currentDevId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(currentDevId, devId);

    error = rtsCtxGetCurrent(&current);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(current, ctxB);

    error = rtSetDevice(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsCtxGetCurrent(&current);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtCtxDestroy(ctxA);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtCtxDestroy(ctxB);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtDeviceReset(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsGetPrimaryCtxState(devId, &flag, &state);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(CloudV2ApiContextTest, TestRtsGetPrimaryCtxState)
{
    rtError_t error;
    int32_t state = 0;
    int32_t devId = 0;
    uint32_t flag;
    rtContext_t ctx = nullptr;
    rtsCtxCreate(&ctx, 0, devId);
    error = rtsGetPrimaryCtxState(1, &flag, &state);
    bool isInUse = false;
    ContextManage::QueryContextInUse(0, isInUse);
    rtCtxDestroy(ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

}
TEST_F(CloudV2ApiContextTest, TestRtsCtxGetAndSetSysParamOpt)
{
    rtError_t error;
    int64_t val;
    // abnormal test not set
    error = rtsCtxGetSysParamOpt(SYS_OPT_DETERMINISTIC, &val);
    EXPECT_EQ(error, ACL_ERROR_RT_SYSPARAMOPT_NOT_SET);

    error = rtsCtxSetSysParamOpt(SYS_OPT_DETERMINISTIC, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtsCtxGetSysParamOpt(SYS_OPT_DETERMINISTIC, &val);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(val, 1);

    // abnormal test
    error =rtsCtxSetSysParamOpt(SYS_OPT_RESERVED, 1);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);

    error =rtsCtxGetSysParamOpt(SYS_OPT_RESERVED, &val);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(CloudV2ApiContextTest, TestRtsCtxGetCurrentDefaultStream)
{
    rtStream_t stream;
    rtError_t error = rtsCtxGetCurrentDefaultStream(&stream);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(stream, nullptr);
    error = rtsCtxGetCurrentDefaultStream(nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(CloudV2ApiContextTest, TestContextThreadRefCountTracksBinding)
{
    rtContext_t ctxA = nullptr;
    rtContext_t ctxB = nullptr;
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);

    ASSERT_EQ(rtsCtxCreate(&ctxA, 0, devId), RT_ERROR_NONE);
    Context *const ctxAPtr = static_cast<Context *>(ctxA);
    ASSERT_NE(ctxAPtr, nullptr);
    EXPECT_EQ(ctxAPtr->GetThreadRefCount(), 1U);

    ASSERT_EQ(rtsCtxCreate(&ctxB, 0, devId), RT_ERROR_NONE);
    Context *const ctxBPtr = static_cast<Context *>(ctxB);
    ASSERT_NE(ctxBPtr, nullptr);
    EXPECT_EQ(ctxAPtr->GetThreadRefCount(), 0U);
    EXPECT_EQ(ctxBPtr->GetThreadRefCount(), 1U);

    EXPECT_EQ(rtsCtxSetCurrent(ctxA), RT_ERROR_NONE);
    EXPECT_EQ(ctxAPtr->GetThreadRefCount(), 1U);
    EXPECT_EQ(ctxBPtr->GetThreadRefCount(), 0U);

    EXPECT_EQ(rtSetDevice(devId), RT_ERROR_NONE);
    EXPECT_EQ(ctxAPtr->GetThreadRefCount(), 0U);
    EXPECT_EQ(ctxBPtr->GetThreadRefCount(), 0U);

    EXPECT_EQ(rtCtxDestroy(ctxA), RT_ERROR_NONE);
    EXPECT_EQ(rtCtxDestroy(ctxB), RT_ERROR_NONE);
}

TEST_F(CloudV2ApiContextTest, TestDestroyedContextHandleRejected)
{
    rtContext_t ctx = nullptr;
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);
    ASSERT_EQ(rtsCtxCreate(&ctx, 0, devId), RT_ERROR_NONE);
    ASSERT_EQ(rtCtxDestroy(ctx), RT_ERROR_NONE);

    EXPECT_NE(rtCtxSetCurrent(ctx), RT_ERROR_NONE);
    EXPECT_NE(rtCtxDestroy(ctx), RT_ERROR_NONE);

    rtContext_t current = nullptr;
    EXPECT_EQ(rtCtxGetCurrent(&current), ACL_ERROR_RT_CONTEXT_NULL);
}

TEST_F(CloudV2ApiContextTest, TestInvalidMagicContextRejected)
{
    rtContext_t ctx = nullptr;
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);
    ASSERT_EQ(rtsCtxCreate(&ctx, 0, devId), RT_ERROR_NONE);

    Context *const ctxPtr = static_cast<Context *>(ctx);
    ASSERT_NE(ctxPtr, nullptr);
    EXPECT_EQ(ctxPtr->GetState(), ContextState::ACTIVE);
    EXPECT_TRUE(ctxPtr->HasValidMagic());

    rtError_t errorCode = RT_ERROR_NONE;
    EXPECT_TRUE(ContextManage::CheckContextIsValid(ctxPtr, false, ContextAccessMode::USER, &errorCode));
    EXPECT_EQ(errorCode, RT_ERROR_NONE);

    ctxPtr->magic_.store(Context::CONTEXT_MAGIC_INVALID);
    EXPECT_FALSE(ctxPtr->HasValidMagic());
    EXPECT_EQ(ctxPtr->GetState(), ContextState::ACTIVE);

    errorCode = RT_ERROR_NONE;
    EXPECT_FALSE(ContextManage::CheckContextIsValid(ctxPtr, false, ContextAccessMode::USER, &errorCode));
    EXPECT_EQ(errorCode, RT_ERROR_CONTEXT_NULL);

    rtContext_t current = nullptr;
    EXPECT_EQ(rtCtxGetCurrent(&current), ACL_ERROR_RT_CONTEXT_NULL);
    EXPECT_EQ(current, nullptr);

    ctxPtr->magic_.store(Context::CONTEXT_MAGIC);
    EXPECT_TRUE(ctxPtr->HasValidMagic());
    EXPECT_EQ(rtCtxSetCurrent(ctx), RT_ERROR_NONE);
    EXPECT_EQ(rtCtxDestroy(ctx), RT_ERROR_NONE);
}

TEST_F(CloudV2ApiContextTest, TestFinalizingContextBlockedForUserButAllowedForInternal)
{
    rtContext_t ctx = nullptr;
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);
    ASSERT_EQ(rtsCtxCreate(&ctx, 0, devId), RT_ERROR_NONE);

    Context *const ctxPtr = static_cast<Context *>(ctx);
    ASSERT_NE(ctxPtr, nullptr);
    EXPECT_EQ(ctxPtr->GetState(), ContextState::ACTIVE);
    ASSERT_TRUE(ctxPtr->TearDownIsCanExecute());
    EXPECT_EQ(ctxPtr->GetState(), ContextState::FINALIZING);

    rtError_t errorCode = RT_ERROR_NONE;
    EXPECT_FALSE(ContextManage::CheckContextIsValid(ctxPtr, false, ContextAccessMode::USER, &errorCode));
    EXPECT_EQ(errorCode, RT_ERROR_CONTEXT_DEL);

    errorCode = RT_ERROR_NONE;
    EXPECT_TRUE(ContextManage::CheckContextIsValid(ctxPtr, true, ContextAccessMode::INTERNAL, &errorCode));
    EXPECT_EQ(errorCode, RT_ERROR_NONE);
    EXPECT_EQ(ctxPtr->GetInUseCount(), 1U);
    EXPECT_EQ(ctxPtr->ContextOutUse(), 0U);

    ctxPtr->SetTearDownExecuteResult(TEARDOWN_ERROR);
    EXPECT_EQ(ctxPtr->GetState(), ContextState::ACTIVE);
    EXPECT_EQ(rtCtxDestroy(ctx), RT_ERROR_NONE);
}

TEST_F(CloudV2ApiContextTest, TestPrimaryContextResetKeepsObjectAndCanReinit)
{
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);

    Runtime * const rt = Runtime::Instance();
    Context * const primaryBefore = rt->CurrentContext();
    ASSERT_NE(primaryBefore, nullptr);
    ASSERT_TRUE(primaryBefore->IsPrimary());
    EXPECT_EQ(primaryBefore->GetState(), ContextState::ACTIVE);

    ASSERT_EQ(rtDeviceReset(devId), RT_ERROR_NONE);
    EXPECT_EQ(primaryBefore->GetState(), ContextState::NOT_INITIALIZED);
    EXPECT_TRUE(ContextManage::IsContextTracked(primaryBefore));

    rtContext_t current = nullptr;
    EXPECT_EQ(rtCtxGetCurrent(&current), ACL_ERROR_RT_CONTEXT_NULL);
    EXPECT_EQ(current, nullptr);

    ASSERT_EQ(rtSetDevice(devId), RT_ERROR_NONE);
    Context * const primaryAfter = rt->CurrentContext();
    ASSERT_NE(primaryAfter, nullptr);
    EXPECT_EQ(primaryAfter, primaryBefore);
    EXPECT_EQ(primaryAfter->GetState(), ContextState::ACTIVE);
}

TEST_F(CloudV2ApiContextTest, TestExplicitContextResetRequiresDestroy)
{
    rtContext_t ctx = nullptr;
    int32_t devId = 0;
    ASSERT_EQ(rtGetDevice(&devId), RT_ERROR_NONE);
    ASSERT_EQ(rtsCtxCreate(&ctx, 0, devId), RT_ERROR_NONE);

    Context * const ctxPtr = static_cast<Context *>(ctx);
    ASSERT_NE(ctxPtr, nullptr);
    ASSERT_FALSE(ctxPtr->IsPrimary());
    EXPECT_EQ(ctxPtr->GetState(), ContextState::ACTIVE);

    ASSERT_EQ(rtDeviceReset(devId), RT_ERROR_NONE);
    EXPECT_EQ(ctxPtr->GetState(), ContextState::NOT_INITIALIZED);
    EXPECT_TRUE(ContextManage::IsContextTracked(ctxPtr));

    rtContext_t current = nullptr;
    EXPECT_EQ(rtCtxGetCurrent(&current), ACL_ERROR_RT_CONTEXT_NULL);
    EXPECT_EQ(current, nullptr);
    EXPECT_NE(rtCtxSetCurrent(ctx), RT_ERROR_NONE);

    EXPECT_EQ(rtCtxDestroy(ctx), RT_ERROR_NONE);
    EXPECT_FALSE(ContextManage::IsContextTracked(ctxPtr));
}
