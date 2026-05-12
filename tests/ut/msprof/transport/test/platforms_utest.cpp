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
#include "david_v121_platform.h"
#include "david_platform.h"
#include "cloud_v2_platform.h"
#include "nano_platform.h"
#include "errno/error_code.h"

using namespace Dvvp::Collect::Platform;

class PLATFORMS_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PLATFORMS_TEST, DavidV121Platform)
{
    DavidV121Platform p;
    EXPECT_GT(p.GetMaxMonitorNumber(), 0);
    EXPECT_GT(p.GetQosMonitorNumber(), 0);
    EXPECT_FALSE(p.GetPipeUtilizationMetrics().empty());
    EXPECT_FALSE(p.GetMemoryMetrics().empty());
    EXPECT_FALSE(p.GetMemoryL0Metrics().empty());
    EXPECT_FALSE(p.GetMemoryUBMetrics().empty());
    EXPECT_FALSE(p.GetArithmeticUtilizationMetrics().empty());
    EXPECT_FALSE(p.GetResourceConflictRatioMetrics().empty());
    EXPECT_FALSE(p.GetL2CacheMetrics().empty());
    EXPECT_FALSE(p.GetL2CacheEvents().empty());
    p.InsertSysFeature();
    int32_t r = p.InitOnlineAnalyzer();
    (void)r;
}

TEST_F(PLATFORMS_TEST, DavidPlatform)
{
    DavidPlatform p;
    (void)p.GetMaxMonitorNumber();
    int32_t r = p.InitOnlineAnalyzer();
    (void)r;
}

TEST_F(PLATFORMS_TEST, CloudV2Platform)
{
    CloudV2Platform p;
    int32_t r = p.InitOnlineAnalyzer();
    (void)r;
}

TEST_F(PLATFORMS_TEST, NanoPlatform)
{
    NanoPlatform p;
    (void)p;
}
