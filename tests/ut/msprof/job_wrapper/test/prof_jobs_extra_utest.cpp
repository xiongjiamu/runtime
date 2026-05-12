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
#include "prof_comm_job.h"
#include "prof_biu_perf_job.h"
#include "prof_stars_job.h"
#include "errno/error_code.h"
#include "message/prof_params.h"
#include "platform/platform.h"

using namespace Analysis::Dvvp::JobWrapper;
using namespace Analysis::Dvvp::Common::Platform;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

class PROF_JOBS_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }

    SHARED_PTR_ALIA<CollectionJobCfg> MakeCfg(bool hostProf = false)
    {
        auto cfg = std::make_shared<CollectionJobCfg>();
        cfg->comParams = std::make_shared<CollectionJobCommonParams>();
        cfg->comParams->devId = 0;
        cfg->comParams->devIdOnHost = 0;
        cfg->comParams->tmpResultDir = "/tmp";
        cfg->comParams->params = std::make_shared<ProfileParams>();
        cfg->comParams->params->hostProfiling = hostProf;
        cfg->comParams->params->job_id = "j1";
        cfg->comParams->jobCtx = std::make_shared<JobContext>();
        cfg->jobParams.dataPath = "/tmp/data";
        cfg->jobParams.cores = std::make_shared<std::vector<int32_t>>();
        cfg->jobParams.events = std::make_shared<std::vector<std::string>>();
        cfg->jobParams.aivCores = std::make_shared<std::vector<int32_t>>();
        cfg->jobParams.aivEvents = std::make_shared<std::vector<std::string>>();
        return cfg;
    }
};

// ProfDrvJob exposed via ProfStarsBlockLogJob
TEST_F(PROF_JOBS_EXTRA_TEST, ProfDrvJobHelpers)
{
    ProfStarsBlockLogJob j;
    auto cfg = MakeCfg();
    EXPECT_EQ(PROFILING_SUCCESS, j.Init(cfg));

    j.AddReader("k", 0, analysis::dvvp::driver::PROF_CHANNEL_AI_CORE, "/tmp/f");
    j.RemoveReader("k", 0, analysis::dvvp::driver::PROF_CHANNEL_AI_CORE);

    std::vector<std::string> events = {"read", "write", "other", "read"};
    EXPECT_EQ(3U, j.GetEventSize(events));
    EXPECT_FALSE(j.GetEventsStr(events, ",").empty());
    EXPECT_EQ("", j.GetEventsStr({}, ","));

    std::string fn = j.GenerateFileName("data", 0);
    EXPECT_FALSE(fn.empty());

    std::string b = j.BindFileWithChannel("data");
    EXPECT_FALSE(b.empty());
}

TEST_F(PROF_JOBS_EXTRA_TEST, ProfPeripheralJob_DefaultInit)
{
    ProfStarsSocProfileJob j;
    auto cfg = MakeCfg();
    cfg->comParams->params->interconnection_profiling = "on";
    EXPECT_EQ(PROFILING_SUCCESS, j.Init(cfg));

    EXPECT_EQ(PROFILING_SUCCESS, j.ProfPeripheralJob::SetPeripheralConfig());
}

TEST_F(PROF_JOBS_EXTRA_TEST, ProfBiuPerfJob_GenGroupVector)
{
    ProfBiuPerfJob j;
    uint32_t r = j.GenGroupVector(-1);
    EXPECT_EQ(0U, r);

    j.groupVector_.clear();
    r = j.GenGroupVector(8);  // <= DAVID_DIE0_AICORE_NUM
    EXPECT_EQ(3U, r);

    j.groupVector_.clear();
    r = j.GenGroupVector(64);  // > DAVID_DIE0_AICORE_NUM (default)
    EXPECT_GT(r, 3U);
}

TEST_F(PROF_JOBS_EXTRA_TEST, ProfBiuPerfJob_InitPathsUnsupportedDefault)
{
    ProfBiuPerfJob j;
    auto cfg = MakeCfg();
    cfg->comParams->params->instrProfiling = "on";
    int32_t r = j.Init(cfg);
    (void)r;  // depends on platform support
}

TEST_F(PROF_JOBS_EXTRA_TEST, ProfBiuPerfJob_InitWithMockedPlatform)
{
    MOCKER_CPP(&Platform::CheckIfSupport, bool(Platform::*)(const PlatformFeature) const)
        .stubs()
        .will(returnValue(true));

    ProfBiuPerfJob j;
    auto cfg = MakeCfg();
    cfg->comParams->params->instrProfiling = "on";
    EXPECT_EQ(PROFILING_SUCCESS, j.Init(cfg));

    // pc sampling path
    ProfBiuPerfJob j2;
    auto cfg2 = MakeCfg();
    cfg2->comParams->params->pcSampling = "on";
    EXPECT_EQ(PROFILING_SUCCESS, j2.Init(cfg2));

    // both off
    ProfBiuPerfJob j3;
    auto cfg3 = MakeCfg();
    EXPECT_EQ(PROFILING_FAILED, j3.Init(cfg3));

    // host profiling
    ProfBiuPerfJob j4;
    auto cfg4 = MakeCfg(true);
    cfg4->comParams->params->instrProfiling = "on";
    EXPECT_EQ(PROFILING_FAILED, j4.Init(cfg4));
}
