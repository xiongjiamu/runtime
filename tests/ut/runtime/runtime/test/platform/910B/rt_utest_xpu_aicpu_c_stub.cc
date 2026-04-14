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
#include "xpu_aicpu_c.hpp"
#include "stream.hpp"
#include "kernel.hpp"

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
    }

    virtual void TearDown()
    {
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
