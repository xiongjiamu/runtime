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
#define protected public
#define private public
#include "runtime.hpp"
#undef protected
#undef private


using namespace cce::runtime;
class XpuProfilingTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "XpuProfilingTest SetUP" << std::endl;

        std::cout << "XpuProfilingTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "XpuProfilingTest end" << std::endl;
    }

    virtual void SetUp()
    {
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(XpuProfilingTest, xpu_profiling_command_handle_should_success)
{
    void *data = malloc(8);
    uint32_t len = 8;
    rtError_t error = rtXpuProfilingCommandHandle(PROF_CTRL_SWITCH, data, len);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    free data;
}

TEST_F(XpuProfilingTest, xpu_profiling_command_handle_should_fail_when_data_is_null)
{
    uint32_t len = 8;
    rtError_t error = rtXpuProfilingCommandHandle(PROF_CTRL_SWITCH, nullptr, len);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(XpuProfilingTest, xpu_profiling_command_handle_should_fail_when_type_is_wrong)
{
    void *data = malloc(8);
    uint32_t len = 8;
    rtError_t error = rtXpuProfilingCommandHandle(PROF_CTRL_INVALID, data, len);
    EXPECT_EQ(error, ACL_ERROR_RT_FEATURE_NOT_SUPPORT);
    free data;
}