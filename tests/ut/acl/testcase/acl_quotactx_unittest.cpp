/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "acl/acl.h"
#include "acl/acl_rt.h"
#ifndef private
#define private public
#include "log_inner.h"
#endif
 
#include <string>
#include <cassert>
#include <iostream>
#include <types/tensor_desc_internal.h>
 
#include "toolchain/slog.h"
#include "toolchain/plog.h"
 
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include <mockcpp/ChainingMockHelper.h>
#include <gtest/gtest_pred_impl.h>
 
#include "runtime/dev.h"
#include "runtime/stream.h"
#include "runtime/context.h"
#include "runtime/event.h"
#include "runtime/mem.h"
#include "runtime/kernel.h"
#include "runtime/base.h"
#include "runtime/config.h"
#include "error_codes_api.h"
#include "utils/file_utils.h"
 
 
#include "framework/executor/ge_executor.h"
#include "common/util/error_manager/error_manager.h"
#include "json_parser.h"
#include "toolchain/dump.h"
 
#define protected public
#define private public
 
#include "toolchain/profiling.h"
#include "toolchain/profiling_manager.h"
#include "common/common_inner.h"
#include "single_op/op_model_manager.h"
#include "runtime/set_device_vxx.h"
 
 
#undef private
#undef protected
 
using namespace testing;
using namespace std;
using namespace acl;
 
class UTEST_ACL_Common_QuataCtx : public testing::Test
{
    public:
        UTEST_ACL_Common_QuataCtx(){}
    protected:
        virtual void SetUp()
        {
 
        }
        virtual void TearDown()
        {
 
            GlobalMockObject::verify();
            GlobalMockObject::reset();
        }
    protected:
 
};
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtGetDevResource)
{
    MOCKER(rtGetDevResource)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtGetDevResource(nullptr, 0, ACL_DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtAicoreResGetCoreNr)
{
    MOCKER(rtAicoreResGetCoreNr)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtAicoreResGetCoreNr(nullptr, nullptr);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtAicoreResCut)
{
    MOCKER(rtAicoreResCut)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtAicoreResCut(nullptr, nullptr, 0);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtCreateQuotaCtx)
{
    MOCKER(rtQuotaCtxCreate)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtCreateQuotaCtx(nullptr, nullptr, 1);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtQuotaCtxGetDevResource)
{
    aclrtQuotaCtx ctx = nullptr;
    MOCKER(rtQuotaCtxGetDevResource)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtQuotaCtxGetDevResource(ctx, nullptr, ACL_DEV_RESOURCE_TYPE_AICORE);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtChangeQuotaCtx)
{
    aclrtQuotaCtx ctx = nullptr;
    MOCKER(rtQuotaCtxChange)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtChangeQuotaCtx(ctx, nullptr, 1);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtSetCurrentQuotaCtx)
{
    aclrtQuotaCtx ctx = nullptr;
    MOCKER(rtQuotaCtxSetCurrent)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtSetCurrentQuotaCtx(ctx);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtCreateQuotaCtxStream)
{
    aclrtQuotaCtx ctx = nullptr;
    MOCKER(rtQuotaCtxStreamCreate)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtCreateQuotaCtxStream(nullptr, ctx);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtDestroyQuotaCtx)
{
    aclrtQuotaCtx ctx = nullptr;
    MOCKER(rtQuotaCtxDestroy)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtDestroyQuotaCtx(ctx);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}
 
TEST_F(UTEST_ACL_Common_QuataCtx, aclrtStreamGetQuotaCtx)
{
    aclrtStream stream = nullptr;
    MOCKER(rtStreamGetQuotaCtx)
        .stubs()
        .will(returnValue(ACL_RT_SUCCESS));
    ret = aclrtStreamGetQuotaCtx(stream, nullptr);
    EXPECT_NE(ret, ACL_RT_SUCCESS);
}