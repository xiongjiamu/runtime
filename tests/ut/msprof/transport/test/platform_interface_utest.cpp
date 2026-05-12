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
#include "platform_interface.h"
#include "errno/error_code.h"

using namespace Dvvp::Collect::Platform;
using namespace analysis::dvvp::common::error;

class PLATFORM_INTERFACE_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PLATFORM_INTERFACE_TEST, DefaultFreqGetters)
{
    PlatformInterface intf;
    EXPECT_NO_THROW(intf.GetDeviceOscDefaultFreq());
    EXPECT_NO_THROW(intf.GetAicDefaultFreq());
    EXPECT_NO_THROW(intf.GetAivDefaultFreq());
}

TEST_F(PLATFORM_INTERFACE_TEST, AllMetricsGetters)
{
    PlatformInterface intf;
    (void)intf.GetSmmuEventStr();
    (void)intf.GetL2CacheEvents();
    (void)intf.GetArithmeticUtilizationMetrics();
    (void)intf.GetPipeUtilizationMetrics();
    (void)intf.GetPipeUtilizationExctMetrics();
    (void)intf.GetPipelineExecuteUtilizationMetrics();
    (void)intf.GetPipeStallCycleMetrics();
    (void)intf.GetResourceConflictRatioMetrics();
    (void)intf.GetMemoryMetrics();
    (void)intf.GetMemoryL0Metrics();
    (void)intf.GetMemoryUBMetrics();
    (void)intf.GetL2CacheMetrics();
    (void)intf.GetScalarMetrics();
    (void)intf.GetMemoryAccessMetrics();
}

TEST_F(PLATFORM_INTERFACE_TEST, GetAiPmuMetrics_InvalidCustom)
{
    PlatformInterface intf;
    std::string value;
    int32_t r = intf.GetAiPmuMetrics("Custom:bad", value);
    EXPECT_EQ(PROFILING_FAILED, r);
}

TEST_F(PLATFORM_INTERFACE_TEST, GetAiPmuMetrics_ValidCustom)
{
    PlatformInterface intf;
    std::string value;
    int32_t r = intf.GetAiPmuMetrics("Custom:0x1,0x2", value);
    (void)r;
}

TEST_F(PLATFORM_INTERFACE_TEST, GetAiPmuMetrics_UnsupportedFeature)
{
    PlatformInterface intf;
    std::string value;
    int32_t r = intf.GetAiPmuMetrics("UnknownMetric", value);
    EXPECT_EQ(PROFILING_FAILED, r);
}

TEST_F(PLATFORM_INTERFACE_TEST, PmuMetricsToFeature)
{
    PlatformInterface intf;
    auto f = intf.PmuMetricsToFeature("UnknownMetric");
    EXPECT_EQ(PlatformFeature::PLATFORM_FEATURE_INVALID, f);
}

TEST_F(PLATFORM_INTERFACE_TEST, FeatureIsSupport_Empty)
{
    PlatformInterface intf;
    EXPECT_FALSE(intf.FeatureIsSupport(PLATFORM_FEATURE_INVALID));
}

TEST_F(PLATFORM_INTERFACE_TEST, MonitorNumber)
{
    PlatformInterface intf;
    EXPECT_GT(intf.GetMaxMonitorNumber(), 0);
    EXPECT_GT(intf.GetQosMonitorNumber(), 0);
}

TEST_F(PLATFORM_INTERFACE_TEST, InitOnlineAnalyzerOk)
{
    PlatformInterface intf;
    EXPECT_EQ(PROFILING_SUCCESS, intf.InitOnlineAnalyzer());
}

TEST_F(PLATFORM_INTERFACE_TEST, GettersAnalyzerNull)
{
    PlatformInterface intf;
    EXPECT_EQ(0U, intf.GetMetricsPmuNum("name"));
    EXPECT_EQ("", intf.GetMetricsTopName("name"));
    EXPECT_EQ(nullptr, intf.GetMetricsFunc("name", 0));
    EXPECT_FLOAT_EQ(0.0f, intf.GetTotalTime(1000, 1.0, 1, 1));
}

TEST_F(PLATFORM_INTERFACE_TEST, GettersAnalyzerInitialized)
{
    PlatformInterface intf;
    EXPECT_EQ(PROFILING_SUCCESS, intf.InitOnlineAnalyzer());
    (void)intf.GetMetricsPmuNum("name");
    (void)intf.GetMetricsTopName("name");
    (void)intf.GetMetricsFunc("name", 0);
    (void)intf.GetTotalTime(1000, 1.0, 1, 1);
}

TEST_F(PLATFORM_INTERFACE_TEST, SetSubscribeFeature)
{
    PlatformInterface intf;
    intf.SetSubscribeFeature();
}

TEST_F(PLATFORM_INTERFACE_TEST, DefaultAicoreAndDataType)
{
    PlatformInterface intf;
    (void)intf.GetDefaultAicoreMetrics();
    (void)intf.GetDefaultDataTypeConfig();
}

TEST_F(PLATFORM_INTERFACE_TEST, GetMetricsValueAll)
{
    PlatformInterface intf;
    // exercise all branches of GetMetricsValue map
    (void)intf.GetMetricsValue(PLATFORM_TASK_AU_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_PU_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_PUEXCT_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_PEU_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_PSC_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_RCR_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_MEMORY_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_MEMORYL0_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_MEMORYUB_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_L2_CACHE_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_SCALAR_RATIO_PMU);
    (void)intf.GetMetricsValue(PLATFORM_TASK_MEMORY_ACCESS_PMU);
    (void)intf.GetMetricsValue(PLATFORM_FEATURE_INVALID);  // not in map
}
