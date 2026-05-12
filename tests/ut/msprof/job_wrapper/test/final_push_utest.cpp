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
#include "collection_register.h"
#include "collection_job.h"
#include "prof_stars_job.h"
#include "errno/error_code.h"
#include "message/prof_params.h"

using namespace Analysis::Dvvp::JobWrapper;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

namespace {
class FakeJob : public ICollectionJob {
public:
    FakeJob() : initRet_(PROFILING_SUCCESS), procRet_(PROFILING_SUCCESS), uninitRet_(PROFILING_SUCCESS), global_(false) {}
    int32_t Init(const SHARED_PTR_ALIA<CollectionJobCfg>) override { return initRet_; }
    int32_t Process() override { return procRet_; }
    int32_t Uninit() override { return uninitRet_; }
    bool IsGlobalJobLevel() override { return global_; }
    int32_t initRet_, procRet_, uninitRet_;
    bool global_;
};
}  // namespace

class FINAL_PUSH_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        CollectionRegisterMgr::instance()->collectionJobs_.clear();
    }
    void TearDown() override
    {
        CollectionRegisterMgr::instance()->collectionJobs_.clear();
        GlobalMockObject::verify();
    }
};

TEST_F(FINAL_PUSH_TEST, CollectionRegister_InvalidInputs)
{
    auto *mgr = CollectionRegisterMgr::instance();
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRegisterAndRun(-1, BIU_PERF_COLLECTION_JOB, nullptr));
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRegisterAndRun(0, NR_MAX_COLLECTION_JOB, nullptr));

    auto job = std::make_shared<FakeJob>();
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRegisterAndRun(-1, BIU_PERF_COLLECTION_JOB, job));
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRegisterAndRun(0, BIU_PERF_COLLECTION_JOB, nullptr));

    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRun(-1, BIU_PERF_COLLECTION_JOB));
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRun(0, BIU_PERF_COLLECTION_JOB));  // not registered
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobUnregisterAndStop(-1, BIU_PERF_COLLECTION_JOB));
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobUnregisterAndStop(0, BIU_PERF_COLLECTION_JOB));
}

TEST_F(FINAL_PUSH_TEST, CollectionRegister_RegisterAndRun)
{
    auto *mgr = CollectionRegisterMgr::instance();
    auto job = std::make_shared<FakeJob>();
    int32_t r = mgr->CollectionJobRegisterAndRun(0, BIU_PERF_COLLECTION_JOB, job);
    EXPECT_EQ(PROFILING_SUCCESS, r);

    // re-register same fails (already registered)
    auto job2 = std::make_shared<FakeJob>();
    r = mgr->CollectionJobRegisterAndRun(0, BIU_PERF_COLLECTION_JOB, job2);
    EXPECT_EQ(PROFILING_FAILED, r);

    // Run an already-registered job
    EXPECT_EQ(PROFILING_SUCCESS, mgr->CollectionJobRun(0, BIU_PERF_COLLECTION_JOB));

    // Unregister and stop
    EXPECT_EQ(PROFILING_SUCCESS, mgr->CollectionJobUnregisterAndStop(0, BIU_PERF_COLLECTION_JOB));

    // Unregister non-existent
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobUnregisterAndStop(0, BIU_PERF_COLLECTION_JOB));
}

TEST_F(FINAL_PUSH_TEST, CollectionRegister_GlobalLevel)
{
    auto *mgr = CollectionRegisterMgr::instance();
    auto job = std::make_shared<FakeJob>();
    job->global_ = true;
    EXPECT_EQ(PROFILING_SUCCESS, mgr->CollectionJobRegisterAndRun(0, BIU_PERF_COLLECTION_JOB, job));

    // Now devId=1 should also see the global job and not allow re-register
    auto job2 = std::make_shared<FakeJob>();
    EXPECT_EQ(PROFILING_FAILED, mgr->CollectionJobRegisterAndRun(1, BIU_PERF_COLLECTION_JOB, job2));
}

TEST_F(FINAL_PUSH_TEST, CollectionRegister_InsertHelper)
{
    auto *mgr = CollectionRegisterMgr::instance();
    int32_t dev = -1;
    EXPECT_FALSE(mgr->InsertCollectionJob(dev, BIU_PERF_COLLECTION_JOB, nullptr));

    SHARED_PTR_ALIA<ICollectionJob> job;
    EXPECT_FALSE(mgr->GetAndDelCollectionJob(-1, BIU_PERF_COLLECTION_JOB, job));
    EXPECT_FALSE(mgr->GetAndDelCollectionJob(0, BIU_PERF_COLLECTION_JOB, job));
}

TEST_F(FINAL_PUSH_TEST, ICollectionJob_Defaults)
{
    FakeJob fake;
    fake.collectionId_ = 5;
    fake.fileName_ = "myfile";
    EXPECT_EQ(5, fake.GetCollectionId());
    EXPECT_EQ("myfile", fake.JobFileName());
    EXPECT_FALSE(fake.IsGlobalJobLevel());
}
