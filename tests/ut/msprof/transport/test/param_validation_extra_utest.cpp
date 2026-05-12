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
#include <vector>

#define protected public
#define private public
#include "param_validation.h"
#include "platform/platform.h"
#include "errno/error_code.h"
#include "message/prof_params.h"
#include "config/config.h"

using namespace analysis::dvvp::common::validation;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;
using namespace Analysis::Dvvp::Common::Platform;

class PARAM_VALIDATION_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override { GlobalMockObject::verify(); }

    ParamValidation *V() { return ParamValidation::instance(); }
    std::shared_ptr<ProfileParams> NewParams() { return std::make_shared<ProfileParams>(); }
};

TEST_F(PARAM_VALIDATION_EXTRA_TEST, InitUninit)
{
    EXPECT_EQ(PROFILING_SUCCESS, V()->Init());
    EXPECT_EQ(PROFILING_SUCCESS, V()->Uninit());
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, IsValidSwitch)
{
    EXPECT_TRUE(V()->IsValidSwitch(""));
    EXPECT_TRUE(V()->IsValidSwitch("on"));
    EXPECT_TRUE(V()->IsValidSwitch("off"));
    EXPECT_FALSE(V()->IsValidSwitch("yes"));
    EXPECT_FALSE(V()->IsValidSwitch("0"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, IsValidSleepPeriod)
{
    EXPECT_TRUE(V()->IsValidSleepPeriod(1));
    EXPECT_TRUE(V()->IsValidSleepPeriod(100));
    EXPECT_FALSE(V()->IsValidSleepPeriod(0));
    EXPECT_FALSE(V()->IsValidSleepPeriod(-1));
    EXPECT_FALSE(V()->IsValidSleepPeriod(30 * 24 * 3600 + 1));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, IsValidInterval)
{
    EXPECT_TRUE(V()->IsValidInterval(1, "k"));
    EXPECT_TRUE(V()->IsValidInterval(1000, "k"));
    EXPECT_FALSE(V()->IsValidInterval(0, "k"));
    EXPECT_FALSE(V()->IsValidInterval(-1, "k"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, JobIdAndModeRegex)
{
    EXPECT_FALSE(V()->CheckParamsJobIdRegexMatch(""));
    EXPECT_TRUE(V()->CheckParamsJobIdRegexMatch("abc-123"));
    EXPECT_TRUE(V()->CheckParamsJobIdRegexMatch("0123456789"));
    EXPECT_FALSE(V()->CheckParamsJobIdRegexMatch("abc 123"));
    EXPECT_FALSE(V()->CheckParamsJobIdRegexMatch("abc#"));
    EXPECT_FALSE(V()->CheckParamsJobIdRegexMatch(std::string(600, 'a')));

    EXPECT_TRUE(V()->CheckParamsModeRegexMatch(""));
    EXPECT_TRUE(V()->CheckParamsModeRegexMatch(PROFILING_MODE_DEF));
    EXPECT_TRUE(V()->CheckParamsModeRegexMatch(PROFILING_MODE_SYSTEM_WIDE));
    EXPECT_FALSE(V()->CheckParamsModeRegexMatch("unknown"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, DataTagAndAppName)
{
    EXPECT_FALSE(V()->CheckDataTagIsValid(""));
    EXPECT_TRUE(V()->CheckDataTagIsValid("abc_DEF_123"));
    EXPECT_FALSE(V()->CheckDataTagIsValid("with.dot"));
    EXPECT_FALSE(V()->CheckDataTagIsValid("with space"));

    EXPECT_FALSE(V()->CheckAppNameIsValid(""));
    EXPECT_TRUE(V()->CheckAppNameIsValid("app-name_v1.0"));
    EXPECT_FALSE(V()->CheckAppNameIsValid("with space"));
    EXPECT_FALSE(V()->CheckAppNameIsValid("with#hash"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CoreIdSize)
{
    EXPECT_TRUE(V()->CheckCoreIdSizeIsValid(0));
    EXPECT_TRUE(V()->CheckCoreIdSizeIsValid(80));
    EXPECT_FALSE(V()->CheckCoreIdSizeIsValid(81));

    EXPECT_TRUE(V()->CheckAiCoreEventCoresIsValid({}));
    EXPECT_TRUE(V()->CheckAiCoreEventCoresIsValid({0, 1, 2}));
    EXPECT_FALSE(V()->CheckAiCoreEventCoresIsValid({0, -1, 2}));
    EXPECT_FALSE(V()->CheckAiCoreEventCoresIsValid(std::vector<int32_t>(100, 0)));

    EXPECT_TRUE(V()->CheckAivEventCoresIsValid({0, 1}));
    EXPECT_FALSE(V()->CheckAivEventCoresIsValid({-1}));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, LlcEvents)
{
    EXPECT_TRUE(V()->CheckLlcEventsIsValid(""));
    EXPECT_TRUE(V()->CheckLlcEventsIsValid("ev1_a,ev2/b"));
    EXPECT_TRUE(V()->CheckLlcEventsIsValid("abc123"));
    EXPECT_FALSE(V()->CheckLlcEventsIsValid("bad@event"));
    EXPECT_FALSE(V()->CheckLlcEventsIsValid("with#hash"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckDeviceId)
{
    EXPECT_FALSE(V()->CheckDeviceIdIsValid(""));
    EXPECT_TRUE(V()->CheckDeviceIdIsValid("0"));
    EXPECT_TRUE(V()->CheckDeviceIdIsValid("63"));
    EXPECT_FALSE(V()->CheckDeviceIdIsValid("64"));
    EXPECT_FALSE(V()->CheckDeviceIdIsValid("abc"));
    EXPECT_FALSE(V()->CheckDeviceIdIsValid("-1"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckParamsDevices)
{
    EXPECT_FALSE(V()->CheckParamsDevices("", "", ""));
    EXPECT_TRUE(V()->CheckParamsDevices("", "", "cpu"));
    EXPECT_TRUE(V()->CheckParamsDevices("", "all", ""));
    EXPECT_TRUE(V()->CheckParamsDevices("app", "0", ""));
    EXPECT_TRUE(V()->CheckParamsDevices("app", "0,1,2", ""));
    EXPECT_FALSE(V()->CheckParamsDevices("app", "0,abc", ""));
    EXPECT_FALSE(V()->CheckParamsDevices("app", "100", ""));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, HostSysOptions)
{
    EXPECT_FALSE(V()->CheckHostSysOptionsIsValid(""));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("cpu"));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("mem"));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("disk"));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("network"));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("osrt"));
    EXPECT_TRUE(V()->CheckHostSysOptionsIsValid("platform"));
    EXPECT_FALSE(V()->CheckHostSysOptionsIsValid("unknown"));

    EXPECT_FALSE(V()->CheckHostSysUsageOptionsIsValid(""));
    EXPECT_TRUE(V()->CheckHostSysUsageOptionsIsValid("cpu"));
    EXPECT_TRUE(V()->CheckHostSysUsageOptionsIsValid("mem"));
    EXPECT_FALSE(V()->CheckHostSysUsageOptionsIsValid("disk"));

    EXPECT_FALSE(V()->CheckHostSysPidIsValid(-1));
    (void)V()->CheckHostSysPidIsValid(1);
    EXPECT_FALSE(V()->CheckHostSysPidIsValid(0x7FFFFFFF));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, StarsAcsq)
{
    EXPECT_TRUE(V()->ProfStarsAcsqParamIsValid(""));
    EXPECT_TRUE(V()->ProfStarsAcsqParamIsValid("dsa"));
    EXPECT_TRUE(V()->ProfStarsAcsqParamIsValid("dsa,vdec,pcie"));
    EXPECT_FALSE(V()->ProfStarsAcsqParamIsValid("bad"));
    EXPECT_FALSE(V()->ProfStarsAcsqParamIsValid("dsa,bad"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, GetSocPmuInfo)
{
    std::string socPmu = "HA:e0";
    std::string evt;
    EXPECT_EQ(ProfSocPmuType::PMU_TYPE_HA, V()->GetSocPmuInfo(socPmu, evt));
    EXPECT_EQ("e0", evt);

    socPmu = "MATA:e1";
    EXPECT_EQ(ProfSocPmuType::PMU_TYPE_MATA, V()->GetSocPmuInfo(socPmu, evt));
    EXPECT_EQ("e1", evt);

    socPmu = "SMMU:e2";
    EXPECT_EQ(ProfSocPmuType::PMU_TYPE_SMMU, V()->GetSocPmuInfo(socPmu, evt));

    socPmu = "NOC:e3";
    EXPECT_EQ(ProfSocPmuType::PMU_TYPE_NOC, V()->GetSocPmuInfo(socPmu, evt));

    socPmu = "noHeader";
    EXPECT_EQ(ProfSocPmuType::PMU_TYPE_HA_NO_HEAD, V()->GetSocPmuInfo(socPmu, evt));
    EXPECT_EQ("noHeader", evt);
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, GetScaleInfo)
{
    std::string scaleStr = "opType:a,b,c";
    std::string scaleInfo;
    EXPECT_EQ(ProfScaleType::SCALE_OP_TYPE, V()->GetScaleInfo(scaleStr, scaleInfo));

    scaleStr = "opName:foo,bar";
    scaleInfo.clear();
    EXPECT_EQ(ProfScaleType::SCALE_OP_NAME, V()->GetScaleInfo(scaleStr, scaleInfo));

    scaleStr = "opType:";
    scaleInfo.clear();
    EXPECT_EQ(ProfScaleType::SCALE_OP_TYPE, V()->GetScaleInfo(scaleStr, scaleInfo));

    scaleStr = "unknown";
    scaleInfo.clear();
    EXPECT_EQ(ProfScaleType::SCALE_TYPE_UNKNOWN, V()->GetScaleInfo(scaleStr, scaleInfo));
    EXPECT_EQ("unknown", scaleInfo);
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, DuplicateChecks)
{
    EXPECT_TRUE(V()->CheckDuplicateSocPmu(""));
    EXPECT_TRUE(V()->CheckDuplicateSocPmu("HA:e0"));
    EXPECT_FALSE(V()->CheckDuplicateSocPmu("HA:e0,HA:e1"));

    EXPECT_TRUE(V()->CheckDuplicateScale(""));
    EXPECT_TRUE(V()->CheckDuplicateScale("opType:a"));
    EXPECT_FALSE(V()->CheckDuplicateScale("opType:a;opType:b"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, HexOrDec)
{
    std::string e = "0x1f";
    EXPECT_TRUE(V()->CheckHexOrDec(e, HEX_MODE));

    e = "1f";
    EXPECT_FALSE(V()->CheckHexOrDec(e, HEX_MODE));

    e = "100";
    EXPECT_TRUE(V()->CheckHexOrDec(e, DEC_MODE));
    EXPECT_EQ("0x64", e);

    e = "abc";
    EXPECT_FALSE(V()->CheckHexOrDec(e, DEC_MODE));

    e = "";
    EXPECT_FALSE(V()->CheckHexOrDec(e, HEX_MODE));
    e = "0x";
    EXPECT_FALSE(V()->CheckHexOrDec(e, HEX_MODE));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, ArgRange)
{
    EXPECT_TRUE(V()->CheckArgRange("name", "5", 1U, 10U));
    EXPECT_TRUE(V()->CheckArgRange("name", "1", 1U, 10U));
    EXPECT_TRUE(V()->CheckArgRange("name", "10", 1U, 10U));
    EXPECT_FALSE(V()->CheckArgRange("name", "11", 1U, 10U));
    EXPECT_FALSE(V()->CheckArgRange("name", "abc", 1U, 10U));
    EXPECT_FALSE(V()->CheckArgRange("name", "", 1U, 10U));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, InstrFreq)
{
    EXPECT_FALSE(V()->CheckInstrProfilingFreqValid(0));
    EXPECT_FALSE(V()->CheckInstrProfilingFreqValid(INSTR_PROFILING_SAMPLE_FREQ_MIN - 1));
    EXPECT_TRUE(V()->CheckInstrProfilingFreqValid(INSTR_PROFILING_SAMPLE_FREQ_MIN));
    EXPECT_TRUE(V()->CheckInstrProfilingFreqValid(INSTR_PROFILING_SAMPLE_FREQ_MAX));
    EXPECT_FALSE(V()->CheckInstrProfilingFreqValid(INSTR_PROFILING_SAMPLE_FREQ_MAX + 1));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, EventsSize)
{
    EXPECT_EQ(PROFILING_SUCCESS, V()->CheckEventsSize(""));
    EXPECT_EQ(PROFILING_SUCCESS, V()->CheckEventsSize("e0,e1"));
    EXPECT_EQ(PROFILING_SUCCESS, V()->CheckEventsSize("0,1,2,3,4,5,6,7"));
    EXPECT_EQ(PROFILING_FAILED, V()->CheckEventsSize("0,1,2,3,4,5,6,7,8"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, HbmAndDdrEvents)
{
    EXPECT_TRUE(V()->CheckHbmEventsIsValid({}));
    EXPECT_TRUE(V()->CheckHbmEventsIsValid({"read"}));
    EXPECT_TRUE(V()->CheckHbmEventsIsValid({"read", "write"}));
    EXPECT_FALSE(V()->CheckHbmEventsIsValid({"bad"}));

    EXPECT_TRUE(V()->CheckDdrEventsIsValid({}));
    EXPECT_TRUE(V()->CheckDdrEventsIsValid({"read"}));
    EXPECT_TRUE(V()->CheckDdrEventsIsValid({"master_id"}));
    EXPECT_FALSE(V()->CheckDdrEventsIsValid({"bad"}));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CpuEvents)
{
    EXPECT_TRUE(V()->CheckCtrlCpuEventIsValid({"0x1", "0x2"}));
    EXPECT_FALSE(V()->CheckCtrlCpuEventIsValid({"abc"}));
    EXPECT_TRUE(V()->CheckTsCpuEventIsValid({"0x1"}));

    EXPECT_TRUE(V()->CheckAiCoreEventsIsValid({"0x1"}));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckStorageLimit)
{
    auto params = NewParams();
    params->storageLimit = "";
    EXPECT_TRUE(V()->CheckStorageLimit(params));

    params->storageLimit = "MB";
    EXPECT_FALSE(V()->CheckStorageLimit(params));

    params->storageLimit = "100GB";
    EXPECT_FALSE(V()->CheckStorageLimit(params));

    params->storageLimit = "abcMB";
    EXPECT_FALSE(V()->CheckStorageLimit(params));

    params->storageLimit = "1000000000000MB";
    EXPECT_FALSE(V()->CheckStorageLimit(params));

    params->storageLimit = "100MB";  // below STORAGE_LIMIT_DOWN_THD
    EXPECT_FALSE(V()->CheckStorageLimit(params));

    params->storageLimit = "300MB";
    EXPECT_TRUE(V()->CheckStorageLimit(params));

    params->storageLimit = "999999999MB";
    EXPECT_TRUE(V()->CheckStorageLimit(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckProfilingIntervalIsValid)
{
    EXPECT_FALSE(V()->CheckProfilingIntervalIsValid(nullptr));

    auto params = NewParams();
    EXPECT_TRUE(V()->CheckProfilingIntervalIsValid(params));

    params->aiv_sampling_interval = 0;
    EXPECT_FALSE(V()->CheckProfilingIntervalIsValid(params));

    params = NewParams();
    params->llc_interval = -1;
    EXPECT_FALSE(V()->CheckProfilingIntervalIsValid(params));

    EXPECT_FALSE(V()->CheckProfilingIntervalIsValidTWO(nullptr));
    params = NewParams();
    EXPECT_TRUE(V()->CheckProfilingIntervalIsValidTWO(params));
    params->sys_sampling_interval = 0;
    EXPECT_FALSE(V()->CheckProfilingIntervalIsValidTWO(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckSystemTraceSwitchProfiling)
{
    EXPECT_FALSE(V()->CheckSystemTraceSwitchProfiling(nullptr));

    auto params = NewParams();
    EXPECT_TRUE(V()->CheckSystemTraceSwitchProfiling(params));

    params->cpu_profiling = "bad";
    EXPECT_FALSE(V()->CheckSystemTraceSwitchProfiling(params));

    params = NewParams();
    params->sys_profiling = "invalid";
    EXPECT_FALSE(V()->CheckSystemTraceSwitchProfiling(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckTsSwitchProfiling)
{
    auto params = NewParams();
    EXPECT_TRUE(V()->CheckTsSwitchProfiling(params));

    params->ts_task_track = "bad";
    EXPECT_FALSE(V()->CheckTsSwitchProfiling(params));

    params = NewParams();
    params->ts_cpu_usage = "x";
    EXPECT_FALSE(V()->CheckTsSwitchProfiling(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckPmuSwitchProfiling)
{
    auto params = NewParams();
    EXPECT_TRUE(V()->CheckPmuSwitchProfiling(params));

    params->ai_core_profiling = "bad";
    EXPECT_FALSE(V()->CheckPmuSwitchProfiling(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckProfilingSwitch)
{
    EXPECT_FALSE(V()->CheckProfilingSwitchIsValid(nullptr));

    auto params = NewParams();
    EXPECT_TRUE(V()->CheckProfilingSwitchIsValid(params));

    params->aiv_profiling = "bad";
    EXPECT_FALSE(V()->CheckProfilingSwitchIsValid(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckProfilingParams)
{
    EXPECT_FALSE(V()->CheckProfilingParams(nullptr));

    auto params = NewParams();
    params->hostProfiling = true;
    (void)V()->CheckProfilingParams(params);

    params->hostProfiling = false;
    params->devices = "";
    params->app = "";
    EXPECT_FALSE(V()->CheckProfilingParams(params));

    params->devices = "0";
    params->llc_profiling_events = "bad#";
    EXPECT_FALSE(V()->CheckProfilingParams(params));

    params->llc_profiling_events = "ok_event";
    params->aiv_sampling_interval = 0;
    EXPECT_FALSE(V()->CheckProfilingParams(params));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckSocPmuEventsValid_WithPlatformMock)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    int32_t maxEvent = 0;
    EXPECT_TRUE(V()->CheckSocPmuEventsSizeValid(ProfSocPmuType::PMU_TYPE_HA, 1U, maxEvent));
    EXPECT_FALSE(V()->CheckSocPmuEventsSizeValid(ProfSocPmuType::PMU_TYPE_HA, 100U, maxEvent));
    EXPECT_TRUE(V()->CheckSocPmuEventsSizeValid(ProfSocPmuType::PMU_TYPE_NOC, 1U, maxEvent));
    EXPECT_FALSE(V()->CheckSocPmuEventsSizeValid(ProfSocPmuType::PMU_TYPE_NOC, 100U, maxEvent));

    EXPECT_TRUE(V()->CheckSocPmuEventsValid(ProfSocPmuType::PMU_TYPE_HA, {"0x1", "0x2"}));
    EXPECT_FALSE(V()->CheckSocPmuEventsValid(ProfSocPmuType::PMU_TYPE_HA, {"bad"}));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CustomHexCharConfig)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(true));

    std::string events = "";
    EXPECT_EQ(PROFILING_FAILED, V()->CustomHexCharConfig(events, ","));

    events = "0x1,0x2";
    EXPECT_EQ(PROFILING_SUCCESS, V()->CustomHexCharConfig(events, ","));

    events = "100,200";
    EXPECT_EQ(PROFILING_SUCCESS, V()->CustomHexCharConfig(events, ","));

    events = "bad";
    EXPECT_EQ(PROFILING_FAILED, V()->CustomHexCharConfig(events, ","));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckAicoreMetrics)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&Platform::PmuToFeature)
        .stubs()
        .will(returnValue(PlatformFeature::PLATFORM_FEATURE_INVALID));

    EXPECT_TRUE(V()->CheckAicoreMetricsIsValid(""));
    EXPECT_FALSE(V()->CheckAicoreMetricsIsValid(std::string(200, 'a')));
    EXPECT_TRUE(V()->CheckAicoreMetricsIsValid("Custom:0x1,0x2"));
    EXPECT_FALSE(V()->CheckAicoreMetricsIsValid("Custom:bad"));
    EXPECT_TRUE(V()->CheckAicoreMetricsIsValid("PipeUtilization"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckParamL0L1Invalid_Unsupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(false));

    EXPECT_TRUE(V()->CheckParamL0L1Invalid("name", ""));
    EXPECT_FALSE(V()->CheckParamL0L1Invalid("name", "l0"));

    EXPECT_FALSE(V()->CheckParamEmptyInvalid("name", ""));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckParamL0L1Invalid_Supported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    EXPECT_TRUE(V()->CheckParamL0L1Invalid("name", ""));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("ge_api", "l0"));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("ge_api", "l1"));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("ge_api", "off"));
    EXPECT_FALSE(V()->CheckParamL0L1Invalid("ge_api", "bad"));

    EXPECT_TRUE(V()->CheckParamL0L1Invalid("task_trace", "l0"));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("task_trace", "l1"));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("task_trace", "l2"));
    EXPECT_TRUE(V()->CheckParamL0L1Invalid("task_trace", "l3"));
    EXPECT_FALSE(V()->CheckParamL0L1Invalid("task_trace", "bad"));

    EXPECT_TRUE(V()->CheckParamL0L1Invalid("task_time", "on"));

    EXPECT_TRUE(V()->CheckParamEmptyInvalid("name", ""));
    EXPECT_TRUE(V()->CheckParamEmptyInvalid("name", "on"));
    EXPECT_TRUE(V()->CheckParamEmptyInvalid("name", "off"));
    EXPECT_FALSE(V()->CheckParamEmptyInvalid("name", "bad"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckFreqIsValid)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(false));

    EXPECT_TRUE(V()->CheckFreqIsValid("sys_hardware_mem_freq", 50));
    EXPECT_TRUE(V()->CheckFreqIsValid("sys_io_sampling_freq", 50));
    EXPECT_TRUE(V()->CheckFreqIsValid("sys_interconnection_freq", 25));
    EXPECT_FALSE(V()->CheckFreqIsValid("not_a_freq", 50));
    EXPECT_FALSE(V()->CheckFreqIsValid("sys_io_sampling_freq", 200));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckFreqUnsupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const std::string) const)
        .stubs()
        .will(returnValue(false));

    EXPECT_FALSE(V()->CheckFreqIsValid("sys_io_sampling_freq", 50));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckMemServiceflow)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    EXPECT_FALSE(V()->CheckMemServiceflowValid("name", ""));
    EXPECT_TRUE(V()->CheckMemServiceflowValid("name", "config"));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckScaleIsValid_Unsupported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(false));

    std::string sType, sName, errInfo;
    EXPECT_FALSE(V()->CheckScaleIsValid("opType:a", sType, sName, errInfo));
}

TEST_F(PARAM_VALIDATION_EXTRA_TEST, CheckScaleIsValid_Supported)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    std::string sType, sName, errInfo;
    EXPECT_TRUE(V()->CheckScaleIsValid("opType:a;opName:b", sType, sName, errInfo));
    EXPECT_EQ("a", sType);
    EXPECT_EQ("b", sName);

    sType.clear();
    sName.clear();
    errInfo.clear();
    EXPECT_FALSE(V()->CheckScaleIsValid("opType:a;opType:b", sType, sName, errInfo));

    sType.clear();
    sName.clear();
    errInfo.clear();
    EXPECT_FALSE(V()->CheckScaleIsValid("opType:", sType, sName, errInfo));

    sType.clear();
    sName.clear();
    errInfo.clear();
    EXPECT_FALSE(V()->CheckScaleIsValid("opType:" + std::string(600, 'x'), sType, sName, errInfo));

    sType.clear();
    sName.clear();
    errInfo.clear();
    EXPECT_FALSE(V()->CheckScaleIsValid("badtype", sType, sName, errInfo));
}
