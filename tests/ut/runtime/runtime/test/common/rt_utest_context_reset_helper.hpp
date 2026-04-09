/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_
#define TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "runtime/rt.h"
#include "context.hpp"
#include "device.hpp"
#include "runtime.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
namespace ut {

inline void ResetPrimaryDevice()
{
    rtError_t error = rtSetDevice(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

inline bool IsCurrentContextReadyForReset()
{
    Context * const curCtx = Runtime::Instance()->CurrentContext();
    return (curCtx != nullptr) && (curCtx->GetState() == ContextState::ACTIVE) &&
        (curCtx->Device_() != nullptr) && (curCtx->DefaultStream_() != nullptr);
}

inline void ClearCurrentDefaultStreamPending()
{
    Context * const curCtx = Runtime::Instance()->CurrentContext();
    if (!IsCurrentContextReadyForReset()) {
        return;
    }

    curCtx->DefaultStream_()->pendingNum_.Set(0U);
}

inline void ReleasePrimaryDeviceRefOnce()
{
    ClearCurrentDefaultStreamPending();
    rtError_t error = Runtime::Instance()->PrimaryContextRelease(0);
    EXPECT_TRUE((error == ACL_RT_SUCCESS) || (error == RT_ERROR_CONTEXT_DEL));
}

inline void ResetPrimaryDeviceIfActive()
{
    ReleasePrimaryDeviceRefOnce();
}

inline void ResetPrimaryDeviceIfActiveWithDeviceDown()
{
    // Keep the legacy helper name for existing cleanup call sites. Fixture
    // cleanup must not simulate DEV_RUNNING_DOWN; tests that verify running
    // down semantics should set that state explicitly in the test body.
    ResetPrimaryDeviceIfActive();
}

inline void SetUpApiContextTest()
{
    (void)rtSetDevice(0);
}

inline void TearDownApiContextTest()
{
    GlobalMockObject::verify();
    ResetPrimaryDeviceIfActiveWithDeviceDown();
    GlobalMockObject::verify();
}

class ApiContextTestBase : public testing::Test {
protected:
    void SetUp() override
    {
        SetUpApiContextTest();
    }

    void TearDown() override
    {
        TearDownApiContextTest();
    }
};

} // namespace ut
} // namespace runtime
} // namespace cce

#endif // TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_
