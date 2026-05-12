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
#include <vector>

#define protected public
#define private public
#include "op_data_manager.h"
#include "op_analyzer_pmu.h"
#include "op_analyzer_biu.h"
#include "op_transport.h"
#include "data_struct.h"
#include "errno/error_code.h"
#include "message/message.h"

using namespace Dvvp::Acp::Analyze;
using namespace Analysis::Dvvp::Analyze;
using namespace analysis::dvvp;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::transport;

class OP_MISC_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        OpDataManager::instance()->UnInit();
    }
    void TearDown() override
    {
        OpDataManager::instance()->UnInit();
        GlobalMockObject::verify();
    }
};

TEST_F(OP_MISC_EXTRA_TEST, OpDataManager_AddAnalyzeAndMetrics)
{
    auto *mgr = OpDataManager::instance();
    EXPECT_EQ(0U, mgr->GetAnalyzeCount());

    mgr->AddAnalyzeCount();
    EXPECT_EQ(1U, mgr->GetAnalyzeCount());

    std::string m = "PipeUtilization";
    mgr->AddMetrics(m);

    // After 5 AddAnalyzeCount, AddMetrics should add another
    for (int i = 0; i < 4; ++i) mgr->AddAnalyzeCount();
    std::string m2 = "Memory";
    mgr->AddMetrics(m2);
    EXPECT_GE(mgr->GetMetricsInfo().size(), 1U);
}

TEST_F(OP_MISC_EXTRA_TEST, OpDataManager_AddSummaryInfo)
{
    auto *mgr = OpDataManager::instance();
    KernelDetail data;
    data.taskId = 1;
    data.streamId = 100;
    mgr->AddSummaryInfo(data);

    // EVENT_RECORD path
    KernelDetail evt;
    evt.streamId = 0x8000;
    mgr->AddSummaryInfo(evt);

    // Trigger summary flush after KERNEL_EXECUTE_TIME (5) inserts
    for (int i = 0; i < 5; ++i) {
        KernelDetail d;
        d.streamId = 10 + i;
        mgr->AddSummaryInfo(d);
    }
    EXPECT_FALSE(mgr->GetSummaryInfo().empty());
}

TEST_F(OP_MISC_EXTRA_TEST, OpDataManager_CheckSummaryInfo)
{
    auto *mgr = OpDataManager::instance();
    EXPECT_FALSE(mgr->CheckSummaryInfoData(1));  // size 0 < 1

    for (int i = 0; i < 5; ++i) {
        KernelDetail d;
        d.streamId = i;
        mgr->AddSummaryInfo(d);
    }
    (void)mgr->CheckSummaryInfoData(1);

    mgr->UnInit();
    for (int i = 0; i < 5; ++i) {
        KernelDetail d;
        d.streamId = i;
        d.beginTime = 100;
        d.endTime = 200;
        d.aicTotalCycle = 1;
        mgr->AddSummaryInfo(d);
    }
    EXPECT_TRUE(mgr->CheckSummaryInfoData(1));

    mgr->UnInit();
    EXPECT_FALSE(mgr->CheckSummaryInfoData(2));  // not enough
}

TEST_F(OP_MISC_EXTRA_TEST, OpAnalyzerPmu_IsStarsFftsData)
{
    OpAnalyzerPmu pmu;
    EXPECT_TRUE(pmu.IsStarsData("/path/stars_soc.data"));
    EXPECT_FALSE(pmu.IsStarsData("/path/other.data"));

    EXPECT_TRUE(pmu.IsFftsData("/path/ffts_profile.data"));
    EXPECT_FALSE(pmu.IsFftsData("/path/other.data"));

    pmu.PrintStats();
}

TEST_F(OP_MISC_EXTRA_TEST, OpAnalyzerPmu_ParseStarsNull)
{
    OpAnalyzerPmu pmu;
    pmu.ParseStarsData(nullptr);
}

TEST_F(OP_MISC_EXTRA_TEST, OpAnalyzerPmu_ParseStarsTiny)
{
    OpAnalyzerPmu pmu;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "stars.data";
    chunk->chunk = "a";
    chunk->chunkSize = 1;  // less than record size
    pmu.ParseStarsData(chunk);
}

TEST_F(OP_MISC_EXTRA_TEST, OpAnalyzerBiu_IsBiuPerfData)
{
    OpAnalyzerBiu biu;
    EXPECT_FALSE(biu.IsBiuPerfData("notbiu"));
    biu.PrintStats();
}

TEST_F(OP_MISC_EXTRA_TEST, OpTransport_Construct)
{
    OpTransport t;
    (void)t;
}

TEST_F(OP_MISC_EXTRA_TEST, OpTransport_FactoryCreate)
{
    OpTransportFactory factory;
    auto t = factory.CreateOpTransport("0");
    (void)t;
}

TEST_F(OP_MISC_EXTRA_TEST, OpTransport_SendBuffer)
{
    OpTransport t;
    int dummy[1] = {0};
    int32_t r = t.SendBuffer(dummy, sizeof(dummy));
    (void)r;

    t.WriteDone();
}
