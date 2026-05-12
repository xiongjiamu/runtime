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

#define protected public
#define private public
#include "prof_stars_job.h"
#include "prof_biu_perf_job.h"
#include "prof_comm_job.h"
#include "collection_job.h"
#include "errno/error_code.h"
#include "message/prof_params.h"

using namespace Analysis::Dvvp::JobWrapper;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

class PROF_STARS_JOB_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }

    SHARED_PTR_ALIA<CollectionJobCfg> MakeCfg(bool hostProf = false)
    {
        auto cfg = std::make_shared<CollectionJobCfg>();
        cfg->comParams = std::make_shared<CollectionJobCommonParams>();
        cfg->comParams->devId = 0;
        cfg->comParams->params = std::make_shared<ProfileParams>();
        cfg->comParams->params->hostProfiling = hostProf;
        cfg->comParams->params->job_id = "j1";
        cfg->comParams->params->result_dir = "/tmp/test";
        cfg->comParams->jobCtx = std::make_shared<JobContext>();
        cfg->jobParams.dataPath = "/tmp/test/data";
        cfg->jobParams.cores = std::make_shared<std::vector<int32_t>>();
        cfg->jobParams.events = std::make_shared<std::vector<std::string>>();
        cfg->jobParams.aivCores = std::make_shared<std::vector<int32_t>>();
        cfg->jobParams.aivEvents = std::make_shared<std::vector<std::string>>();
        return cfg;
    }
};

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocLogJob_InitNullCfg)
{
    ProfStarsSocLogJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(nullptr));
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocLogJob_InitHostProfiling)
{
    ProfStarsSocLogJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(MakeCfg(true)));
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocLogJob_InitSystemMode)
{
    ProfStarsSocLogJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->profMode = "system";
    EXPECT_EQ(PROFILING_FAILED, job.Init(cfg));
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocLogJob_InitOk)
{
    ProfStarsSocLogJob job;
    auto cfg = MakeCfg();
    (void)job.Init(cfg);
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocLogJob_ProcessNullCfg)
{
    ProfStarsSocLogJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Process());
    EXPECT_EQ(PROFILING_SUCCESS, job.Uninit());
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsBlockLogJob)
{
    ProfStarsBlockLogJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(nullptr));
    EXPECT_EQ(PROFILING_FAILED, job.Init(MakeCfg(true)));
    EXPECT_EQ(PROFILING_SUCCESS, job.Init(MakeCfg()));
}

TEST_F(PROF_STARS_JOB_TEST, ProfFftsProfileJob_InitNullCfg)
{
    ProfFftsProfileJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(nullptr));
}

TEST_F(PROF_STARS_JOB_TEST, ProfFftsProfileJob_HostProfiling)
{
    ProfFftsProfileJob job;
    auto cfg = MakeCfg(true);
    EXPECT_EQ(PROFILING_FAILED, job.Init(cfg));
}

TEST_F(PROF_STARS_JOB_TEST, ProfFftsProfileJob_BothOff)
{
    ProfFftsProfileJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->ai_core_profiling = "off";
    cfg->comParams->params->aiv_profiling = "off";
    EXPECT_EQ(PROFILING_FAILED, job.Init(cfg));
}

TEST_F(PROF_STARS_JOB_TEST, ProfFftsProfileJob_TaskBased)
{
    ProfFftsProfileJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->ai_core_profiling = "on";
    cfg->comParams->params->aiv_profiling = "on";
    cfg->comParams->params->ai_core_profiling_mode = "task-based";
    cfg->comParams->params->aiv_profiling_mode = "task-based";
    cfg->comParams->params->taskBlock = "on";
    (void)job.Init(cfg);
}

TEST_F(PROF_STARS_JOB_TEST, ProfFftsProfileJob_SampleBased)
{
    ProfFftsProfileJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->ai_core_profiling = "on";
    cfg->comParams->params->aiv_profiling = "on";
    cfg->comParams->params->ai_core_profiling_mode = "sample-based";
    cfg->comParams->params->aiv_profiling_mode = "sample-based";
    cfg->comParams->params->aicore_sampling_interval = 10;
    cfg->comParams->params->aiv_sampling_interval = 20;
    (void)job.Init(cfg);
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocProfileJob_InitHostProf)
{
    ProfStarsSocProfileJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(nullptr));
    EXPECT_EQ(PROFILING_FAILED, job.Init(MakeCfg(true)));
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocProfileJob_InitOK)
{
    ProfStarsSocProfileJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->interconnection_profiling = "on";
    EXPECT_EQ(PROFILING_SUCCESS, job.Init(cfg));
    int32_t r = job.SetPeripheralConfig();
    (void)r;
}

TEST_F(PROF_STARS_JOB_TEST, ProfStarsSocProfileJob_SetConfigP_HardwareMem)
{
    ProfStarsSocProfileJob job;
    auto cfg = MakeCfg();
    cfg->comParams->params->hardware_mem = "on";
    cfg->comParams->params->hardware_mem_sampling_interval = 10;
    job.collectionJobCfg_ = cfg;
    int32_t period = 0;
    StarsSocProfileConfigT cfgP;
    (void)memset_s(&cfgP, sizeof(cfgP), 0, sizeof(cfgP));
    job.SetConfigP(period, &cfgP);
}

TEST_F(PROF_STARS_JOB_TEST, ProfBiuPerfJob)
{
    ProfBiuPerfJob job;
    EXPECT_EQ(PROFILING_FAILED, job.Init(nullptr));
    EXPECT_EQ(PROFILING_FAILED, job.Init(MakeCfg(true)));

    auto cfg = MakeCfg();
    int32_t r = job.Init(cfg);
    (void)r;
}
