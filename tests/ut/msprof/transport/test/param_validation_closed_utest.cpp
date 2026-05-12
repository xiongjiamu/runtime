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
#include <vector>
#include <string>

#define protected public
#define private public
#include "param_validation.h"
#include "platform/platform.h"
#include "config_manager.h"

using namespace analysis::dvvp::common::validation;
using namespace Analysis::Dvvp::Common::Platform;
using namespace Analysis::Dvvp::Common::Config;

class PARAM_VALIDATION_CLOSED_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckAiCoreEventsIsValid_DefaultPlatform)
{
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckAiCoreEventsIsValid({"0x1", "0x2"}));
    EXPECT_FALSE(v->CheckAiCoreEventsIsValid(std::vector<std::string>(100, "0x1")));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckAiCoreEventsIsValid_OutOfRange)
{
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckAiCoreEventsIsValid({"0xFFFFFFFF"}));
    EXPECT_FALSE(v->CheckAiCoreEventsIsValid({"0x0"}));  // < minEvent
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckAiCoreEventsIsValid_MockPlatform)
{
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_MDC_LITE));
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckAiCoreEventsIsValid({"0x1"}));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckAiCoreEventsIsValid_CloudV3)
{
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_CLOUD_V3));
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckAiCoreEventsIsValid({"0x0", "0x1"}));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckLlcConfigValid_Mini)
{
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::MINI_TYPE));
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckLlcConfigValid("read"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckLlcConfigValid_Cloud)
{
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CLOUD_TYPE));
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckLlcConfigValid("read"));
    EXPECT_TRUE(v->CheckLlcConfigValid("write"));
    EXPECT_FALSE(v->CheckLlcConfigValid("bad"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_Unsupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(false));
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckTaskBlockValid("name", "all"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_EmptyConfig)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckTaskBlockValid("name", ""));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_OkAll)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckTaskBlockValid("name", "all"));
    EXPECT_TRUE(v->CheckTaskBlockValid("name", "off"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_OnNotSupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CLOUD_TYPE));
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckTaskBlockValid("name", "on"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_OnSupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_CLOUD_V3));
    auto *v = ParamValidation::instance();
    EXPECT_TRUE(v->CheckTaskBlockValid("name", "on"));
}

TEST_F(PARAM_VALIDATION_CLOSED_TEST, CheckTaskBlockValid_BadValue)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    auto *v = ParamValidation::instance();
    EXPECT_FALSE(v->CheckTaskBlockValid("name", "garbage"));
}
