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
#include <fstream>
#include <memory>
#include <sys/stat.h>

#define protected public
#define private public
#include "op_analyzer_pc_sampling.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "message/message.h"

using namespace Dvvp::Acp::Analyze;
using namespace analysis::dvvp;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::error;

namespace {
const std::string kPcTmpDir = "/tmp/transport_pc_sampling_extra";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class OP_ANALYZER_PC_SAMPLING_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kPcTmpDir, true);
        EnsureDir(kPcTmpDir);
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        Utils::RemoveDir(kPcTmpDir, true);
    }
};

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, IsPcSamplingData)
{
    OpAnalyzerPcSampling pc;
    EXPECT_TRUE(pc.IsPcSamplingData("pc_sampling.data"));
    EXPECT_TRUE(pc.IsPcSamplingData("/path/to/pc_sampling_xyz"));
    EXPECT_FALSE(pc.IsPcSamplingData("other.data"));
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, ParsePcSamplingData)
{
    OpAnalyzerPcSampling pc;
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "pc_sampling.data";

    // Construct a small valid SamplingInstrRecord buffer (size = sizeof(SamplingInstrRecord))
    constexpr size_t recSize = 12;  // approximate size
    chunk->chunk = std::string(recSize, '\0');
    chunk->chunkSize = recSize;
    pc.ParsePcSamplingData(chunk);
    EXPECT_TRUE(pc.isSamplingEnable_);

    // Repeat append to same file
    pc.ParsePcSamplingData(chunk);
    EXPECT_GE(pc.pcSamplingData_["pc_sampling.data"].totalSize, recSize);

    // Tiny chunk that won't yield records
    auto tiny = std::make_shared<ProfileFileChunk>();
    tiny->fileName = "pc_sampling_other.data";
    tiny->chunk = "ab";
    tiny->chunkSize = 2;
    pc.ParsePcSamplingData(tiny);
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, IsPcSamplingMode)
{
    OpAnalyzerPcSampling pc;
    EXPECT_FALSE(pc.IsPcSamplingMode());

    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "pc_sampling.data";
    chunk->chunk = "x";
    chunk->chunkSize = 1;
    pc.ParsePcSamplingData(chunk);
    EXPECT_TRUE(pc.IsPcSamplingMode());
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, AnalyzeSummary_NotEnabled)
{
    OpAnalyzerPcSampling pc;
    pc.isSamplingEnable_ = false;
    pc.AnalyzePcSamplingDataAndSaveSummary(kPcTmpDir);
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, GeneratePcSummary)
{
    OpAnalyzerPcSampling pc;
    SamplingInstrTotalRecord r;
    r.pcAddr = 100;
    pc.pcSamplingRecord_[100] = r;
    pc.GeneratePcSummary(kPcTmpDir);
    pc.GenerateSourceSummary(kPcTmpDir);
    pc.GenerateSummary(kPcTmpDir);
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, ReadObjdumpFile_NonExist)
{
    OpAnalyzerPcSampling pc;
    pc.ReadObjdumpFile("/no/such/file");
}

TEST_F(OP_ANALYZER_PC_SAMPLING_TEST, ReadObjdumpFile_WithContent)
{
    OpAnalyzerPcSampling pc;
    std::string path = kPcTmpDir + "/dump.txt";
    WriteText(path,
        "; /home/user/src/test.cpp:10\n"
        "  13f6: 48 8b 55 f8\n"
        "; /home/user/src/test.cpp:11\n"
        "  bad_hex_zzz: foo\n"
        "\n"
        "no_match_line\n");
    pc.ReadObjdumpFile(path);
}
