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
#include <string>

#define protected public
#define private public
#include "prof_params_adapter.h"
#include "message/prof_params.h"
#include "errno/error_code.h"

using namespace Analysis::Dvvp::Host::Adapter;
using namespace analysis::dvvp::common::error;

class PROF_PARAMS_ADAPTER_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PROF_PARAMS_ADAPTER_TEST, GenerateCapacityEvents)
{
    ProfParamsAdapter adapter;
    auto out = adapter.GenerateCapacityEvents();
    EXPECT_FALSE(out.empty());
    EXPECT_NE(std::string::npos, out.find("hisi_l3c0_1/dsid0"));
    EXPECT_NE(std::string::npos, out.find("hisi_l3c0_1/dsid7"));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, GenerateBandwidthEvents)
{
    ProfParamsAdapter adapter;
    auto out = adapter.GenerateBandwidthEvents();
    EXPECT_FALSE(out.empty());
    EXPECT_NE(std::string::npos, out.find("hisi_l3c0_1/read_allocate"));
    EXPECT_NE(std::string::npos, out.find("hisi_l3c0_1/write_noallocate"));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, CheckHostSysValid_GoodAndBad)
{
    ProfParamsAdapter adapter;
    // valid: cpu, mem
    (void)adapter.CheckHostSysValid("cpu");
    (void)adapter.CheckHostSysValid("mem");
    (void)adapter.CheckHostSysValid("cpu,mem");
    // invalid arbitrary string
    EXPECT_FALSE(adapter.CheckHostSysValid("not_valid_keyword"));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, CheckHostSysUsageValid_GoodAndBad)
{
    ProfParamsAdapter adapter;
    (void)adapter.CheckHostSysUsageValid("cpu");
    (void)adapter.CheckHostSysUsageValid("mem");
    EXPECT_FALSE(adapter.CheckHostSysUsageValid("not_valid_keyword"));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, EncodeSysConfJson_NullSafe)
{
    ProfParamsAdapter adapter;
    EXPECT_EQ("", adapter.EncodeSysConfJson(nullptr));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, EncodeSysConfJson_BasicEncode)
{
    ProfParamsAdapter adapter;
    auto conf = std::make_shared<ProfApiSysConf>();
    conf->aicoreSamplingInterval = 10;
    conf->cpuSamplingInterval = 20;
    conf->aicoreMetrics = "Default";
    auto out = adapter.EncodeSysConfJson(conf);
    EXPECT_FALSE(out.empty());
    EXPECT_NE(std::string::npos, out.find("aicoreSamplingInterval"));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, CheckApiConfigSupport_StorageLimit_AlwaysSuccess)
{
    ProfParamsAdapter adapter;
    EXPECT_EQ(PROFILING_SUCCESS, adapter.CheckApiConfigSupport(ACL_PROF_STORAGE_LIMIT));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, CheckApiConfigSupport_Unknown_Fail)
{
    ProfParamsAdapter adapter;
    // unknown type → not in map → return PROFILING_FAILED
    auto badType = static_cast<aclprofConfigType>(99999);
    EXPECT_EQ(PROFILING_FAILED, adapter.CheckApiConfigSupport(badType));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, CheckApiConfigIsValid_NullParams_Fail)
{
    ProfParamsAdapter adapter;
    EXPECT_EQ(PROFILING_FAILED,
              adapter.CheckApiConfigIsValid(nullptr, ACL_PROF_STORAGE_LIMIT, ""));
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, Init_AndStartCfgTrfToInnerParam)
{
    ProfParamsAdapter adapter;
    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    // exercise StartCfgTrfToInnerParam with various dataTypeConfig bits to flip flags
    adapter.StartCfgTrfToInnerParam(0, params);
    adapter.StartCfgTrfToInnerParam(UINT64_MAX, params);
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, SetHostSysParam_Variants)
{
    ProfParamsAdapter adapter;
    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    adapter.SetHostSysParam("cpu", params);
    adapter.SetHostSysParam("mem", params);
    adapter.SetHostSysParam("cpu,mem", params);
    adapter.SetHostSysParam("", params);
}

TEST_F(PROF_PARAMS_ADAPTER_TEST, SetHostSysUsageParam_Variants)
{
    ProfParamsAdapter adapter;
    auto params = std::make_shared<analysis::dvvp::message::ProfileParams>();
    adapter.SetHostSysUsageParam("cpu", params);
    adapter.SetHostSysUsageParam("mem", params);
    adapter.SetHostSysUsageParam("cpu,mem", params);
    adapter.SetHostSysUsageParam("", params);
}
