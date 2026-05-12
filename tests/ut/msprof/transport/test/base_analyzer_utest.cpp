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
#include <string>

#define protected public
#define private public
#include "base_analyzer.h"
#include "errno/error_code.h"

using namespace Dvvp::Collect::Platform;
using namespace analysis::dvvp::common::error;

class BASE_ANALYZER_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        BaseAnalyzer().UnInit();
    }
    void TearDown() override
    {
        BaseAnalyzer().UnInit();
        GlobalMockObject::verify();
    }
};

TEST_F(BASE_ANALYZER_TEST, InitFullMaps)
{
    BaseAnalyzer a;
    a.Init();
    EXPECT_GT(BaseAnalyzer::pmuFuncMap_.size(), 30U);
    EXPECT_GT(BaseAnalyzer::aicPmuMap_.size(), 5U);
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsPmuNum_Empty)
{
    BaseAnalyzer a;
    EXPECT_EQ(0U, a.GetMetricsPmuNum("any"));
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsPmuNum_Known)
{
    BaseAnalyzer a;
    a.Init();
    EXPECT_GT(a.GetMetricsPmuNum("PipeUtilization"), 0U);
    EXPECT_EQ(0U, a.GetMetricsPmuNum("UnknownMetrics"));
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsPmuNum_Custom)
{
    BaseAnalyzer a;
    a.Init();
    EXPECT_EQ(1U, a.GetMetricsPmuNum("Custom:0x1"));
    EXPECT_EQ(3U, a.GetMetricsPmuNum("Custom:0x1,0x2,0x3"));
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsTopName_Custom)
{
    BaseAnalyzer a;
    a.Init();
    std::string n = a.GetMetricsTopName("Custom:0x1,0x2");
    EXPECT_FALSE(n.empty());
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsTopName_KnownMetric)
{
    BaseAnalyzer a;
    a.Init();
    std::string n = a.GetMetricsTopName("PipeUtilization");
    EXPECT_FALSE(n.empty());

    EXPECT_EQ("", a.GetMetricsTopName("UnknownXYZ"));
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsTopName_EmptyState)
{
    BaseAnalyzer a;
    (void)a.GetMetricsTopName("PipeUtilization");
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsPmuName)
{
    BaseAnalyzer a;
    a.Init();
    EXPECT_EQ("", a.GetMetricsPmuName("0xnotexist"));
    EXPECT_FALSE(a.GetMetricsPmuName("0x8").empty());
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsFunc_Custom)
{
    BaseAnalyzer a;
    a.Init();
    auto *f = a.GetMetricsFunc("Custom:abc", 0);
    EXPECT_NE(nullptr, f);
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsFunc_Aic)
{
    BaseAnalyzer a;
    a.Init();
    // valid metric, valid index (within range)
    auto *f = a.GetMetricsFunc("PipeUtilization", 0);
    (void)f;
    // invalid index out of metric range
    f = a.GetMetricsFunc("PipeUtilization", 999);
    EXPECT_EQ(nullptr, f);
    // unknown metric
    f = a.GetMetricsFunc("UnknownXYZ", 0);
    EXPECT_EQ(nullptr, f);
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsFunc_Aiv)
{
    BaseAnalyzer a;
    a.Init();
    // index > maxPmuNum_ triggers GetAivMetricsFunc
    auto *f = a.GetMetricsFunc("PipeUtilization", 10);  // 10 > 8
    (void)f;
}

TEST_F(BASE_ANALYZER_TEST, GetMetricsFunc_EmptyMaps)
{
    BaseAnalyzer a;
    (void)a.GetMetricsFunc("PipeUtilization", 0);
}

TEST_F(BASE_ANALYZER_TEST, GetTotalTime_NullCalculator)
{
    BaseAnalyzer a;
    float t = a.GetTotalTime(1000, 1.0, 1, 1);
    (void)t;
}

TEST_F(BASE_ANALYZER_TEST, GetTotalTime_WithCalculator)
{
    BaseAnalyzer a;
    a.Init();
    float t = a.GetTotalTime(1000, 1.0, 1, 1);
    (void)t;
}

TEST_F(BASE_ANALYZER_TEST, UnInit)
{
    BaseAnalyzer a;
    a.Init();
    a.UnInit();
    EXPECT_EQ(0U, BaseAnalyzer::pmuFuncMap_.size());
}
