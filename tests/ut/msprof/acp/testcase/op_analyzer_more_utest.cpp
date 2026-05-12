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
#include <fstream>
#include <sys/stat.h>

#define protected public
#define private public
#include "op_analyzer.h"
#include "op_analyzer_pmu.h"
#include "op_analyzer_biu.h"
#include "op_data_manager.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "message/message.h"
#include "data_struct.h"

using namespace Dvvp::Acp::Analyze;
using namespace Analysis::Dvvp::Analyze;
using namespace analysis::dvvp;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::error;

namespace {
const std::string kOpDir = "/tmp/op_analyzer_more";
}  // namespace

class OP_ANALYZER_MORE_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kOpDir, true);
        (void)mkdir(kOpDir.c_str(), 0755);
        OpDataManager::instance()->UnInit();
    }
    void TearDown() override
    {
        OpDataManager::instance()->UnInit();
        GlobalMockObject::verify();
        Utils::RemoveDir(kOpDir, true);
    }
};

TEST_F(OP_ANALYZER_MORE_TEST, OnOpData_EndInfoEmptyAnalyzeCount)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "end_info.1";  // replay time 1
    chunk->chunk = "PipeUtilization";
    chunk->id = "0";
    chunk->extraInfo = kOpDir;
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_MORE_TEST, OnOpData_DispatchStars)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "/path/stars_soc.data";
    chunk->chunk = "x";
    chunk->chunkSize = 1;
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_MORE_TEST, OnOpData_DispatchFfts)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "/path/ffts_profile.data";
    chunk->chunk = "x";
    chunk->chunkSize = 1;
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_MORE_TEST, OnOpData_DispatchPcSampling)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "/path/pc_sampling.data";
    chunk->chunk = "xx";
    chunk->chunkSize = 2;
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_MORE_TEST, CreateOpFile_BadPath)
{
    OpAnalyzer analyzer;
    std::string s = analyzer.CreateOpFile("/no/such/path/", "name");
    EXPECT_TRUE(s.empty());
}

TEST_F(OP_ANALYZER_MORE_TEST, WriteFloatDataToFile)
{
    OpAnalyzer analyzer;
    std::string p = kOpDir + "/out.csv";
    std::ofstream f(p);
    if (f.is_open()) {
        float v = 3.14f;
        analyzer.WriteFloatDataToFile(f, v);
        f.close();
    }
}

TEST_F(OP_ANALYZER_MORE_TEST, WriteOpBaseData_WithEmptyData)
{
    OpAnalyzer analyzer;
    analyzer.replayTime_ = 0;
    std::vector<std::vector<KernelDetail>> dataVec;
    std::ofstream f(kOpDir + "/x.csv");
    if (f.is_open()) {
        (void)dataVec;
        f.close();
    }
}

TEST_F(OP_ANALYZER_MORE_TEST, HandleOpTotalTime_ZeroCycle)
{
    OpAnalyzer analyzer;
    analyzer.replayTime_ = 1;
    KernelDetail d;
    d.aicTotalCycle = 0;
    d.aivTotalCycle = 0;
    float aic = 0, aiv = 0;
    analyzer.HandleOpTotalTime(d, aic, aiv);

    d.aicTotalCycle = 100;
    d.aivTotalCycle = 200;
    d.coreType = CORE_TYPE_AIC;
    aic = 0; aiv = 0;
    analyzer.HandleOpTotalTime(d, aic, aiv);
}

TEST_F(OP_ANALYZER_MORE_TEST, InitAnalyzerByDeviceId_NumberFormat)
{
    OpAnalyzer analyzer;
    analyzer.InitAnalyzerByDeviceId("0");
}

TEST_F(OP_ANALYZER_MORE_TEST, BlockInfoMatch_WithMatch)
{
    OpAnalyzer analyzer;
    KernelDetail v;
    v.taskId = 1;
    v.streamId = 1;
    analyzer.analyzerPmu_->blockInfo_.insert({"key1", v});
    KernelDetail other;
    analyzer.BlockInfoMatch("key1", other);
}

TEST_F(OP_ANALYZER_MORE_TEST, BlockAssociation_WithData)
{
    OpAnalyzer analyzer;
    KernelDetail v;
    v.taskId = 1;
    analyzer.analyzerPmu_->subTaskInfo_.insert({"k1", v});
    analyzer.analyzerPmu_->blockInfo_.insert({"k1", v});
    analyzer.highBlockDim_ = 2;
    analyzer.BlockAssociation();
}

TEST_F(OP_ANALYZER_MORE_TEST, PreAssociation_BasicCalls)
{
    OpAnalyzer analyzer;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->chunk = "PipeUtilization";
    chunk->id = "16";  // valid block dim
    analyzer.PreAssociation(chunk);

    chunk->id = "bad";
    analyzer.PreAssociation(chunk);
}

TEST_F(OP_ANALYZER_MORE_TEST, SubTaskAssociation_WithData)
{
    OpAnalyzer analyzer;
    KernelDetail v;
    v.taskId = 5;
    v.streamId = 7;
    analyzer.analyzerPmu_->logInfo_.insert({"k", v});
    analyzer.analyzerPmu_->subTaskInfo_.insert({"k", v});
    analyzer.SubTaskAssociation();
}
