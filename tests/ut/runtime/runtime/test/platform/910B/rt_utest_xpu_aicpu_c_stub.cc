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
#define protected public
#include "kernel.hpp"
#include "program.hpp"
#include "arg_loader_xpu.hpp"
#include "stream_xpu.hpp"
#include "xpu_context.hpp"
#include "tprt_worker.hpp"
#include "stream.hpp"
#include "runtime.hpp"
#include "api.hpp"
#include "tprt.hpp"
#include "inner_thread_local.hpp"
#include "task_res_da.hpp"
#include "task_xpu.hpp"
#include "base.h"
#include "task_info.hpp"
#include "task_info_base.hpp"
#include "tprt_error_code.h"
#include "xpu_aicpu_c.hpp"
#include "arg_manage_david.hpp"
#include "utils.h"
#include "npu_driver.hpp"
#include "para_convertor.hpp"
#include "xpu_kernel_task.h"
#include "arg_manage_xpu.hpp"
#include "api_impl_david.hpp"
#undef protected
#undef private
#include "xpu_stub.h"

using namespace cce::runtime;

class XpuAicpuCStubTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
        cce::tprt::TprtManage::tprt_ = new (std::nothrow) cce::tprt::TprtManage();
    }

    virtual void TearDown()
    {
        DELETE_O(cce::tprt::TprtManage::tprt_);
    }
};

TEST_F(XpuAicpuCStubTest, XpuLaunchKernelV2_NotSupport)
{
    Kernel *kernel = nullptr;
    uint32_t blockDim = 1;
    RtArgsWithType argsWithType = {};
    Stream *stm = nullptr;
    TaskCfg taskCfg = {};

    rtError_t error = XpuLaunchKernelV2(kernel, blockDim, &argsWithType, stm, taskCfg);
    EXPECT_EQ(error, RT_ERROR_FEATURE_NOT_SUPPORT);
}
