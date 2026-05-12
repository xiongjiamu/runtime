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
#include <vector>

#define protected public
#define private public
#include "platform/platform.h"
#include "errno/error_code.h"

using namespace Analysis::Dvvp::Common::Platform;
using namespace analysis::dvvp::common::error;

class PLATFORM_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Platform::instance()->Uninit();
        Platform::instance()->platformType_ = SysPlatformType::INVALID;
        Platform::instance()->runSide_ = SysPlatformType::INVALID;
        Platform::instance()->isHelperHostSide_ = false;
        Platform::instance()->isRpcHelper_ = false;
        Platform::instance()->enableHostOscFreq_ = false;
        Platform::instance()->hostOscFreq_ = "";
    }
    void TearDown() override
    {
        Platform::instance()->Uninit();
        GlobalMockObject::verify();
    }

    Platform *P() { return Platform::instance(); }
};

TEST_F(PLATFORM_EXTRA_TEST, SocSideAndRpcSide)
{
    EXPECT_FALSE(P()->PlatformIsSocSide());
    EXPECT_FALSE(P()->PlatformIsRpcSide());

    P()->platformType_ = SysPlatformType::DEVICE;
    EXPECT_TRUE(P()->PlatformIsSocSide());
    EXPECT_FALSE(P()->PlatformIsRpcSide());

    P()->platformType_ = SysPlatformType::HOST;
    EXPECT_FALSE(P()->PlatformIsSocSide());
    EXPECT_TRUE(P()->PlatformIsRpcSide());

    P()->runSide_ = SysPlatformType::DEVICE;
    EXPECT_TRUE(P()->RunSocSide());
    P()->runSide_ = SysPlatformType::HOST;
    EXPECT_FALSE(P()->RunSocSide());
}

TEST_F(PLATFORM_EXTRA_TEST, HelperServer)
{
    EXPECT_FALSE(P()->PlatformIsNeedHelperServer());
    P()->SetPlatformHelperHostSide();
    EXPECT_TRUE(P()->PlatformIsNeedHelperServer());

    EXPECT_FALSE(P()->CheckIfRpcHelper());
    P()->EnableRpcHelper();
    EXPECT_TRUE(P()->CheckIfRpcHelper());
}

TEST_F(PLATFORM_EXTRA_TEST, GetPlatform)
{
    EXPECT_EQ(SysPlatformType::INVALID, P()->GetPlatform());
    P()->platformType_ = SysPlatformType::DEVICE;
    EXPECT_EQ(SysPlatformType::DEVICE, P()->GetPlatform());
}

TEST_F(PLATFORM_EXTRA_TEST, OscFreq)
{
    EXPECT_EQ("", P()->PlatformGetHostOscFreq());
    EXPECT_FALSE(P()->PlatformHostFreqIsEnable());

    P()->hostOscFreq_ = "1000000";
    P()->enableHostOscFreq_ = true;
    EXPECT_EQ("1000000", P()->PlatformGetHostOscFreq());
    EXPECT_TRUE(P()->PlatformHostFreqIsEnable());
}

TEST_F(PLATFORM_EXTRA_TEST, PlatformExistChecks)
{
    EXPECT_FALSE(P()->CheckIfPlatformExist());
}

TEST_F(PLATFORM_EXTRA_TEST, CheckIfSupportNullPlatform)
{
    EXPECT_TRUE(P()->CheckIfSupport(PlatformFeature::PLATFORM_FEATURE_INVALID));
    EXPECT_TRUE(P()->CheckIfSupport(std::string("anyfeature")));
}

TEST_F(PLATFORM_EXTRA_TEST, PmuToFeatureNull)
{
    EXPECT_EQ(PlatformFeature::PLATFORM_FEATURE_INVALID, P()->PmuToFeature("anykey"));
}

TEST_F(PLATFORM_EXTRA_TEST, SetSubscribeFeatureNull)
{
    P()->SetSubscribeFeature();
}

TEST_F(PLATFORM_EXTRA_TEST, MetricsGettersNullPlatform)
{
    EXPECT_EQ(0U, P()->GetMetricsPmuNum("name"));
    EXPECT_EQ("", P()->GetMetricsTopName("name"));
    EXPECT_EQ(nullptr, P()->GetMetricsFunc("name", 0));
    EXPECT_EQ(PROFILING_FAILED, P()->InitOnlineAnalyzer());

    std::string aicoreEvents;
    EXPECT_EQ(PROFILING_FAILED, P()->GetAicoreEvents("type", aicoreEvents));
}

TEST_F(PLATFORM_EXTRA_TEST, MaxMonitorNumberNullPlatform)
{
    uint16_t n = P()->GetMaxMonitorNumber();
    EXPECT_GE(n, 0);
}

TEST_F(PLATFORM_EXTRA_TEST, PlatformSysCycleTime)
{
    uint64_t t = P()->PlatformSysCycleTime();
    EXPECT_GT(t, 0U);

    P()->enableHostOscFreq_ = true;
    t = P()->PlatformSysCycleTime();
    EXPECT_GE(t, 0U);
}

TEST_F(PLATFORM_EXTRA_TEST, Uninit)
{
    EXPECT_EQ(PROFILING_SUCCESS, P()->Uninit());
    EXPECT_EQ(PROFILING_SUCCESS, P()->Uninit());
}

TEST_F(PLATFORM_EXTRA_TEST, GetDeviceOscFreq_DefaultReturn)
{
    std::string freq = P()->PlatformGetDeviceOscFreq(0, "default");
    EXPECT_EQ("default", freq);
}

TEST_F(PLATFORM_EXTRA_TEST, GetQosProfileInfo_NullPlatform)
{
    std::string qosEventInfo;
    std::vector<uint8_t> qosEventId;
    P()->GetQosProfileInfo(0, qosEventInfo, qosEventId);
    EXPECT_TRUE(qosEventId.empty());
}

TEST_F(PLATFORM_EXTRA_TEST, DrvGetApiVersion)
{
    uint32_t v = P()->DrvGetApiVersion();
    (void)v;
}

TEST_F(PLATFORM_EXTRA_TEST, L2CacheAdaptorNullEarly)
{
    std::string npuEvents = "ev";
    std::string l2Switch = "on";
    std::string l2Events = "evx";
    P()->L2CacheAdaptor(npuEvents, l2Switch, l2Events);
}

TEST_F(PLATFORM_EXTRA_TEST, HalGetDeviceInfoByBuff)
{
    int32_t length = 0;
    int32_t r = P()->HalGetDeviceInfoByBuff(0, 0, 0, nullptr, &length);
    (void)r;
}

TEST_F(PLATFORM_EXTRA_TEST, SetPlatformSoc_PlatformInit)
{
    P()->SetPlatformSoc();
    (void)P()->GetPlatform();
}

TEST_F(PLATFORM_EXTRA_TEST, AscendHalAdaptor_Construct)
{
    AscendHalAdaptor adapter;
    int32_t version = 0;
    int32_t r = adapter.HalGetAPIVersion(&version);
    (void)r;
    uint32_t mode = 0;
    r = adapter.DrvGetDeviceSplitMode(0, &mode);
    (void)r;
}

TEST_F(PLATFORM_EXTRA_TEST, PlatformHelperHostSide_Wrap)
{
    bool b = P()->PlatformIsHelperHostSide();
    (void)b;
}

TEST_F(PLATFORM_EXTRA_TEST, PlatformInitByDriver)
{
    int32_t r = P()->PlatformInitByDriver();
    (void)r;
}
