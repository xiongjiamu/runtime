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
#include <memory>

#define protected public
#define private public
#include "adprof_collector_proxy.h"
#include "errno/error_code.h"

using namespace analysis::dvvp::common::error;

class ADPROF_PROXY_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        // Reset to unbound state by binding null wrappers; subsequent BindFunction tests overwrite them.
        AdprofCollectorProxy::instance()->reportFunctionPointer = nullptr;
        AdprofCollectorProxy::instance()->adprofStartedFunctionPointer = nullptr;
    }
    void TearDown() override
    {
        AdprofCollectorProxy::instance()->reportFunctionPointer = nullptr;
        AdprofCollectorProxy::instance()->adprofStartedFunctionPointer = nullptr;
        GlobalMockObject::verify();
    }
};

TEST_F(ADPROF_PROXY_TEST, AdprofStarted_Unbound)
{
    EXPECT_FALSE(AdprofCollectorProxy::instance()->AdprofStarted());
}

TEST_F(ADPROF_PROXY_TEST, Report_Unbound)
{
    auto chunk = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    EXPECT_EQ(PROFILING_FAILED, AdprofCollectorProxy::instance()->Report(chunk));
}

TEST_F(ADPROF_PROXY_TEST, BindFunction_Then_Use)
{
    bool started = false;
    auto reportFn = [](SHARED_PTR_ALIA<analysis::dvvp::ProfileFileChunk>) -> int32_t {
        return PROFILING_SUCCESS;
    };
    auto startedFn = [&started]() -> bool { return started; };

    AdprofCollectorProxy::instance()->BindFunction(reportFn, startedFn);

    EXPECT_FALSE(AdprofCollectorProxy::instance()->AdprofStarted());

    started = true;
    EXPECT_TRUE(AdprofCollectorProxy::instance()->AdprofStarted());

    auto chunk = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    EXPECT_EQ(PROFILING_SUCCESS, AdprofCollectorProxy::instance()->Report(chunk));
}

TEST_F(ADPROF_PROXY_TEST, BindFunction_NullCallable)
{
    // BindFunction is a best-effort; ensure passing null doesn't crash
    AdprofCollectorProxy::instance()->BindFunction(nullptr, nullptr);
    auto chunk = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    EXPECT_EQ(PROFILING_FAILED, AdprofCollectorProxy::instance()->Report(chunk));
}
