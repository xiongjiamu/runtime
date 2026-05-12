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
#include "op_analyzer.h"
#include "op_analyzer_pc_sampling.h"
#include "op_analyzer_pmu.h"
#include "op_analyzer_biu.h"
#include "op_analyzer_base.h"
#include "errno/error_code.h"
#include "message/message.h"

using namespace Dvvp::Acp::Analyze;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp;

class OP_ANALYZER_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(OP_ANALYZER_TEST, OpAnalyzerCtor)
{
    OpAnalyzer analyzer;
    (void)analyzer;
}

TEST_F(OP_ANALYZER_TEST, InitAnalyzerByDeviceId_BadStr)
{
    OpAnalyzer analyzer;
    analyzer.InitAnalyzerByDeviceId("abc");
    EXPECT_FALSE(analyzer.inited_);
}

TEST_F(OP_ANALYZER_TEST, OnOpData_NotInited)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = false;
    auto chunk = std::make_shared<ProfileFileChunk>();
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_TEST, OnOpData_NullOrEmptyFile)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    analyzer.OnOpData(nullptr);

    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "";
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_TEST, OnOpData_NotEndInfo)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "unknown_data";
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_TEST, OnOpData_EndInfoBadReplay)
{
    OpAnalyzer analyzer;
    analyzer.inited_ = true;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "end_info.abc";
    analyzer.OnOpData(chunk);
}

TEST_F(OP_ANALYZER_TEST, DispatchOpData_Unknown)
{
    OpAnalyzer analyzer;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "unknown";
    analyzer.DispatchOpData(chunk);
}

TEST_F(OP_ANALYZER_TEST, BlockInfoMatch_NoMatch)
{
    OpAnalyzer analyzer;
    KernelDetail v;
    analyzer.BlockInfoMatch("nonexistent", v);
}

TEST_F(OP_ANALYZER_TEST, SubTaskInfoMatch_NoMatch)
{
    OpAnalyzer analyzer;
    KernelDetail v;
    v.taskId = 999;
    v.streamId = 999;
    analyzer.SubTaskInfoMatch(v);
}

TEST_F(OP_ANALYZER_TEST, CeilPrecision)
{
    OpAnalyzer analyzer;
    float v = analyzer.CeilPrecision(1.23456f);
    (void)v;

    v = analyzer.CeilPrecision(0.0f);
    (void)v;
}

TEST_F(OP_ANALYZER_TEST, BlockAssociationEmpty)
{
    OpAnalyzer analyzer;
    analyzer.BlockAssociation();
}

TEST_F(OP_ANALYZER_TEST, SubTaskAssociationEmpty)
{
    OpAnalyzer analyzer;
    analyzer.SubTaskAssociation();
}

TEST_F(OP_ANALYZER_TEST, StoreAssociationEmpty)
{
    OpAnalyzer analyzer;
    analyzer.StoreAssociation();
}

TEST_F(OP_ANALYZER_TEST, OpAnalyzerPcSampling)
{
    OpAnalyzerPcSampling sampling;
    bool b = sampling.IsPcSamplingData("not_pc_sampling.data");
    (void)b;

    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "not_pc_sampling.data";
    sampling.ParsePcSamplingData(chunk);
}

TEST_F(OP_ANALYZER_TEST, OpAnalyzerBiu_IsBiuPerfData)
{
    OpAnalyzerBiu biu;
    bool b = biu.IsBiuPerfData("not_biu.data");
    (void)b;
}

TEST_F(OP_ANALYZER_TEST, OpAnalyzerPmu_IsDataChecks)
{
    OpAnalyzerPmu pmu;
    bool b1 = pmu.IsStarsData("not_stars.data");
    bool b2 = pmu.IsFftsData("not_ffts.data");
    (void)b1; (void)b2;

    pmu.PrintStats();
}

TEST_F(OP_ANALYZER_TEST, OpAnalyzerBase)
{
    OpAnalyzerBase base;
    (void)base;
}
