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
#include <iostream>
#include "errno/error_code.h"
#include "platform/platform.h"
#include "config_manager.h"
#include "acl/acl_prof.h"
#include "message/prof_params.h"
#include "msprofiler_acl_api.h"
#include "prof_acl_mgr.h"
#include "prof_params_adapter.h"
#include "validation/param_validation.h"

using namespace Analysis::Dvvp::Common::Platform;
using namespace Analysis::Dvvp::Common::Config;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::validation;

class PLATFORM_UTEST: public testing::Test {
protected:
    virtual void SetUp() {
    }
    virtual void TearDown() {
        Msprofiler::Api::ProfAclMgr::instance()->SetModeToOff();
        Msprofiler::Api::ProfAclMgr::instance()->params_ = nullptr;
        Platform::instance()->Uninit();
        GlobalMockObject::verify();
    }
};

TEST_F(PLATFORM_UTEST, Init) {
    GlobalMockObject::verify();
    auto platform = std::make_shared<Platform>();

    EXPECT_EQ(PROFILING_SUCCESS, platform->Init());
}

TEST_F(PLATFORM_UTEST, Uninit) {
    GlobalMockObject::verify();
    auto platform = std::make_shared<Platform>();

    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());
}

TEST_F(PLATFORM_UTEST, PlatformIsRpcSide) {
    GlobalMockObject::verify();
    auto platform = std::make_shared<Platform>();

    EXPECT_EQ(false, platform->PlatformIsRpcSide());
}

TEST_F(PLATFORM_UTEST, GetPlatform) {
    GlobalMockObject::verify();
    auto platform = std::make_shared<Platform>();

    EXPECT_EQ(SysPlatformType::INVALID, platform->GetPlatform());
}

TEST_F(PLATFORM_UTEST, NtsFeatureSupportedOnMdcV2) {
    auto platform = Platform::instance();
    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_MDC_V2));
    EXPECT_EQ(PROFILING_SUCCESS, platform->Init());
    EXPECT_EQ(true, platform->CheckIfSupport(PLATFORM_TASK_NTS));
    EXPECT_EQ("0x301,0x312,0x315,0x316,0x32e,0x701,0x202,0x203,0x1,0x35",
        platform->GetNtsPipeUtilizationMetrics());
}

TEST_F(PLATFORM_UTEST, NtsFeatureNotSupportedOnNonMdcV2) {
    auto platform = Platform::instance();
    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_V4_1_0));
    EXPECT_EQ(PROFILING_SUCCESS, platform->Init());
    EXPECT_EQ(false, platform->CheckIfSupport(PLATFORM_TASK_NTS));
}

TEST_F(PLATFORM_UTEST, NtsMetricsParamValidationExpandsDefaultEvents) {
    auto platform = Platform::instance();
    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_MDC_V2));
    EXPECT_EQ(PROFILING_SUCCESS, platform->Init());

    std::shared_ptr<analysis::dvvp::message::ProfileParams> params(new analysis::dvvp::message::ProfileParams);
    params->devices = "all";
    params->ntsMetrics = "PipeUtilization";

    EXPECT_EQ(true, ParamValidation::instance()->CheckProfilingParams(params));
    EXPECT_EQ("0x301,0x312,0x315,0x316,0x32e,0x701,0x202,0x203,0x1,0x35",
        params->ntsPmuProfilingEvents);
}

TEST_F(PLATFORM_UTEST, NtsMetricsParamValidationRejectsUnsupportedPlatform) {
    auto platform = Platform::instance();
    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());
    MOCKER_CPP(&ConfigManager::GetPlatformType)
        .stubs()
        .will(returnValue(PlatformType::CHIP_V4_1_0));
    EXPECT_EQ(PROFILING_SUCCESS, platform->Init());

    std::shared_ptr<analysis::dvvp::message::ProfileParams> params(new analysis::dvvp::message::ProfileParams);
    params->devices = "all";
    params->ntsMetrics = "PipeUtilization";

    EXPECT_EQ(false, ParamValidation::instance()->CheckProfilingParams(params));
    EXPECT_TRUE(params->ntsPmuProfilingEvents.empty());
}

TEST_F(PLATFORM_UTEST, NtsMetricsReturnsEmptyBeforePlatformInit) {
    auto platform = Platform::instance();
    EXPECT_EQ(PROFILING_SUCCESS, platform->Uninit());

    EXPECT_EQ("", platform->GetNtsPipeUtilizationMetrics());
}

TEST_F(PLATFORM_UTEST, NtsMetricsValidationAcceptsNullAndEmptyParams) {
    EXPECT_EQ(true, ParamValidation::instance()->CheckNtsMetricsIsValid(nullptr));

    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    EXPECT_EQ(true, ParamValidation::instance()->CheckNtsMetricsIsValid(params));
}

TEST_F(PLATFORM_UTEST, NtsMetricsValidationRejectsEmptyDefaultEvents) {
    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    params->ntsMetrics = "PipeUtilization";

    MOCKER_CPP(&Platform::CheckIfSupport, bool (Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&Platform::GetNtsPipeUtilizationMetrics)
        .stubs()
        .will(returnValue(std::string()));

    EXPECT_EQ(false, ParamValidation::instance()->CheckNtsMetricsIsValid(params));
}

TEST_F(PLATFORM_UTEST, NtsMetricsValidationAcceptsCustomEventsAndRejectsInvalidInput) {
    MOCKER_CPP(&Platform::CheckIfSupport, bool (Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    params->ntsMetrics = "Custom:0x301,0x312";
    params->ntsPmuProfilingEvents = "0x301,0x312";
    EXPECT_EQ(true, ParamValidation::instance()->CheckNtsMetricsIsValid(params));

    params->ntsMetrics = "TaskTime";
    params->ntsPmuProfilingEvents.clear();
    EXPECT_EQ(false, ParamValidation::instance()->CheckNtsMetricsIsValid(params));
}

TEST_F(PLATFORM_UTEST, AclprofSetConfigRejectsInvalidNtsMetricsArgs) {
    EXPECT_EQ(15, static_cast<int32_t>(ACL_PROF_NTS_METRICS));
    EXPECT_EQ(16, static_cast<int32_t>(ACL_PROF_ARGS_MAX));

    std::string config("PipeUtilization");
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofSetConfig(ACL_PROF_NTS_METRICS, config.c_str(), 0));

    config = "TaskTime";
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofSetConfig(ACL_PROF_NTS_METRICS, config.c_str(), config.size()));
}

TEST_F(PLATFORM_UTEST, ProfParamsAdapterValidatesNtsMetrics) {
    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();

    EXPECT_EQ(PROFILING_SUCCESS,
        Analysis::Dvvp::Host::Adapter::ProfParamsAdapter::instance()->CheckApiConfigSupport(ACL_PROF_NTS_METRICS));
    EXPECT_EQ(PROFILING_SUCCESS,
        Analysis::Dvvp::Host::Adapter::ProfParamsAdapter::instance()->CheckApiConfigIsValid(params,
            ACL_PROF_NTS_METRICS, "PipeUtilization"));
    EXPECT_EQ("PipeUtilization", params->ntsMetrics);

    params->ntsMetrics.clear();
    EXPECT_EQ(PROFILING_FAILED,
        Analysis::Dvvp::Host::Adapter::ProfParamsAdapter::instance()->CheckApiConfigIsValid(params,
            ACL_PROF_NTS_METRICS, "Custom:0x301"));
    EXPECT_TRUE(params->ntsMetrics.empty());
}

TEST_F(PLATFORM_UTEST, ProfSetConfigReturnsInvalidParamWhenNtsMetricsRejected) {
    Msprofiler::Api::ProfAclMgr::instance()->mode_ = Msprofiler::Api::WORK_MODE_API_CTRL;
    Msprofiler::Api::ProfAclMgr::instance()->params_ =
        std::make_shared<analysis::dvvp::message::ProfileParams>();
    MOCKER(&Analysis::Dvvp::Common::Platform::Platform::PlatformIsHelperHostSide)
        .stubs()
        .will(returnValue(false));

    std::string config("TaskTime");
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM,
        Msprofiler::AclApi::ProfSetConfig(ACL_PROF_NTS_METRICS, config.c_str(), config.size()));
}
