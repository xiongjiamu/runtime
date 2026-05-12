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
#include "config_manager.h"
#include "errno/error_code.h"

using namespace Analysis::Dvvp::Common::Config;
using namespace analysis::dvvp::common::error;

class CONFIG_MANAGER_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(CONFIG_MANAGER_TEST, InitMultipleTimes)
{
    auto *mgr = ConfigManager::instance();
    EXPECT_EQ(PROFILING_SUCCESS, mgr->Init());
    EXPECT_EQ(PROFILING_SUCCESS, mgr->Init());  // idempotent
}

TEST_F(CONFIG_MANAGER_TEST, Uninit)
{
    auto *mgr = ConfigManager::instance();
    mgr->Uninit();
    mgr->Uninit();  // double uninit
    EXPECT_EQ(PROFILING_SUCCESS, mgr->Init());  // re-init
}

TEST_F(CONFIG_MANAGER_TEST, GetVersionSpecificMetrics_NonV4)
{
    auto *mgr = ConfigManager::instance();
    std::string m = "PipeUtilization";
    mgr->GetVersionSpecificMetrics(m);
}

TEST_F(CONFIG_MANAGER_TEST, GetVersionSpecificMetrics_OtherMetric)
{
    auto *mgr = ConfigManager::instance();
    std::string m = "Memory";
    mgr->GetVersionSpecificMetrics(m);
    EXPECT_EQ("Memory", m);
}

TEST_F(CONFIG_MANAGER_TEST, GetFrequencyDefault)
{
    auto *mgr = ConfigManager::instance();
    std::string f = mgr->GetFrequency();
    (void)f;
}

TEST_F(CONFIG_MANAGER_TEST, GetAicDefFrequency)
{
    auto *mgr = ConfigManager::instance();
    std::string f = mgr->GetAicDefFrequency();
    (void)f;
}

TEST_F(CONFIG_MANAGER_TEST, GetChipIdStr)
{
    auto *mgr = ConfigManager::instance();
    std::string s = mgr->GetChipIdStr();
    EXPECT_FALSE(s.empty());

    // remove TYPE_CONFIG entry to test default
    mgr->configMap_.erase("type");
    std::string s2 = mgr->GetChipIdStr();
    EXPECT_FALSE(s2.empty());
    mgr->Init();  // restore
}

TEST_F(CONFIG_MANAGER_TEST, GetPlatformTypeDefault)
{
    auto *mgr = ConfigManager::instance();
    PlatformType pt = mgr->GetPlatformType();
    (void)pt;
}

TEST_F(CONFIG_MANAGER_TEST, GetPlatformType_NoEntry)
{
    auto *mgr = ConfigManager::instance();
    auto saved = mgr->configMap_;
    mgr->configMap_.erase("type");
    EXPECT_EQ(PlatformType::MINI_TYPE, mgr->GetPlatformType());
    mgr->configMap_ = saved;
}

TEST_F(CONFIG_MANAGER_TEST, GetPlatformType_BadValue)
{
    auto *mgr = ConfigManager::instance();
    auto saved = mgr->configMap_;
    mgr->configMap_["type"] = "abc";
    EXPECT_EQ(PlatformType::MINI_TYPE, mgr->GetPlatformType());
    mgr->configMap_ = saved;
}

TEST_F(CONFIG_MANAGER_TEST, IsDriverSupportLlc_NonSupported)
{
    auto *mgr = ConfigManager::instance();
    auto saved = mgr->configMap_;
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::MINI_TYPE));
    EXPECT_FALSE(mgr->IsDriverSupportLlc());
    mgr->configMap_ = saved;
}

TEST_F(CONFIG_MANAGER_TEST, IsDriverSupportLlc_Supported)
{
    auto *mgr = ConfigManager::instance();
    auto saved = mgr->configMap_;
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::CLOUD_TYPE));
    EXPECT_TRUE(mgr->IsDriverSupportLlc());
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::DC_TYPE));
    EXPECT_TRUE(mgr->IsDriverSupportLlc());
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::MDC_TYPE));
    EXPECT_TRUE(mgr->IsDriverSupportLlc());
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::CHIP_V4_1_0));
    EXPECT_TRUE(mgr->IsDriverSupportLlc());
    mgr->configMap_ = saved;
}

TEST_F(CONFIG_MANAGER_TEST, GetPerfDataDir)
{
    auto *mgr = ConfigManager::instance();
    std::string d = mgr->GetPerfDataDir(0);
    EXPECT_NE(std::string::npos, d.find("0"));

    std::string defWork = mgr->GetDefaultWorkDir();
    EXPECT_FALSE(defWork.empty());
}

TEST_F(CONFIG_MANAGER_TEST, InitFrequencyBranches)
{
    auto *mgr = ConfigManager::instance();
    auto saved = mgr->configMap_;
    mgr->configMap_["type"] = std::to_string(static_cast<uint32_t>(PlatformType::CLOUD_TYPE));
    mgr->InitFrequency();
    EXPECT_FALSE(mgr->GetFrequency().empty());

    mgr->configMap_["type"] = "abc";
    mgr->InitFrequency();
    mgr->configMap_ = saved;
}
