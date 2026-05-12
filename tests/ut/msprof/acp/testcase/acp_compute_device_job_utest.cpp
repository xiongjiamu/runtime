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
#include "acp_compute_device_job.h"
#include "errno/error_code.h"
#include "message/prof_params.h"

using namespace Collector::Dvvp::Acp;
using namespace Analysis::Dvvp::JobWrapper;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

class ACP_COMPUTE_DEVICE_JOB_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, CtorDtor)
{
    AcpComputeDeviceJob job(0);
    EXPECT_EQ(0, job.devIndexId_);
    EXPECT_FALSE(job.isStarted_);
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, StartProfWithNullParams)
{
    AcpComputeDeviceJob job(0);
    EXPECT_EQ(PROFILING_FAILED, job.StartProf(nullptr));
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, StartProfHandle_OK)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));
    EXPECT_NE(nullptr, job.collectionJobCommCfg_);
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, StopProfNotStarted)
{
    AcpComputeDeviceJob job(0);
    EXPECT_EQ(PROFILING_FAILED, job.StopProf());
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, CreateCollectionJobArray)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    job.params_ = params;
    job.tmpResultDir_ = params->result_dir;
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));

    EXPECT_EQ(PROFILING_SUCCESS, job.CreateAcpCollectionJobArray());
    EXPECT_EQ(PROFILING_SUCCESS, job.DoCreateCollectionJobArray());
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, ParsePmuConfig_Empty)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));

    auto cfg = std::make_shared<PMUEventsConfig>();
    EXPECT_EQ(PROFILING_SUCCESS, job.ParsePmuConfig(cfg));
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, ParseAiCoreConfig_WithEvents)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));

    auto cfg = std::make_shared<PMUEventsConfig>();
    cfg->aiCoreEvents = {"0x1", "0x2"};
    cfg->aiCoreEventsCoreIds = {0, 1};
    EXPECT_EQ(PROFILING_SUCCESS, job.ParseAiCoreConfig(cfg));
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, ParseAivConfig_WithEvents)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));

    auto cfg = std::make_shared<PMUEventsConfig>();
    cfg->aivEvents = {"0x3"};
    cfg->aivEventsCoreIds = {0};
    EXPECT_EQ(PROFILING_SUCCESS, job.ParseAivConfig(cfg));
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, ParseAiCoreConfig_TooManyEvents)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));

    auto cfg = std::make_shared<PMUEventsConfig>();
    cfg->aiCoreEvents = std::vector<std::string>(100, "0x1");
    int32_t r = job.ParseAiCoreConfig(cfg);
    (void)r;
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, GenerateFileName)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));
    job.collectionJobCommCfg_->devIdFlush = 0;
    std::string fn = job.GenerateFileName("data");
    EXPECT_FALSE(fn.empty());
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, JobAdapter_CreatePmuEventConfig)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->ai_ctrl_cpu_profiling_events = "0x1,0x2";
    params->ts_cpu_profiling_events = "0x3";
    params->hbm_profiling_events = "read,write";
    params->ai_core_profiling_events = "0x1,0x2,0x3";
    params->llc_profiling_events = "ev1";
    params->ddr_profiling_events = "read";
    params->aiv_profiling_events = "0x4";
    params->hostProfiling = true;
    auto cfg = job.CreatePmuEventConfig(params, 0);
    EXPECT_NE(nullptr, cfg);
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, JobAdapter_GenerateTimes)
{
    AcpComputeDeviceJob job(0);
    job.GetHostTime();
    job.GetHostAndDeviceTime(0);
    std::string ds = job.GenerateDevStartTime();
    EXPECT_FALSE(ds.empty());
    std::string hs = job.GenerateHostStartTime();
    EXPECT_FALSE(hs.empty());

    uint64_t mono = 0;
    uint64_t t = job.GenClockTimer(0, mono);
    (void)t;

    auto& s = job.GetLastStatus();
    (void)s;
}

TEST_F(ACP_COMPUTE_DEVICE_JOB_TEST, RegisterCollectionJobs_InstrProfilingOn)
{
    AcpComputeDeviceJob job(0);
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/test";
    params->instrProfiling = "on";
    EXPECT_EQ(PROFILING_SUCCESS, job.StartProfHandle(params));
    job.params_ = params;
    int32_t r = job.RegisterCollectionJobs();
    (void)r;
    job.UnRegisterCollectionJobs();
}
