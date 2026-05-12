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
#include "analyzer.h"
#include "analyzer_base.h"
#include "analyzer_ge.h"
#include "analyzer_ts.h"
#include "analyzer_ffts.h"
#include "analyzer_rt.h"
#include "analyzer_hwts.h"
#include "data_struct.h"
#include "config_manager.h"

using namespace Analysis::Dvvp::Analyze;
using namespace analysis::dvvp;

class ANALYZER_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        AnalyzerBase::rtOpInfo_.clear();
        AnalyzerBase::tsOpInfo_.clear();
        AnalyzerBase::tsTmpOpInfo_.clear();
        AnalyzerBase::geOpInfo_.clear();
        AnalyzerBase::geContextInfo_.clear();
        AnalyzerBase::geNodeInfo_.clear();
        AnalyzerBase::geApiInfo_.clear();
        AnalyzerBase::geModelInfo_.clear();
        AnalyzerBase::graphIdMap_.clear();
        AnalyzerBase::opDescInfos_.clear();
        AnalyzerBase::devTmpOpInfo_.clear();
        AnalyzerBase::isFftsPlus_ = false;
    }
    void TearDown() override
    {
        AnalyzerBase::rtOpInfo_.clear();
        AnalyzerBase::tsOpInfo_.clear();
        AnalyzerBase::tsTmpOpInfo_.clear();
        AnalyzerBase::geOpInfo_.clear();
        AnalyzerBase::graphIdMap_.clear();
        AnalyzerBase::opDescInfos_.clear();
        GlobalMockObject::verify();
    }
};

TEST_F(ANALYZER_EXTRA_TEST, ConstructAndBasicSetters)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->SetDevId("0");
    EXPECT_EQ("0", analyzer->devIdStr_);
    analyzer->SetGraphType(true);
    EXPECT_TRUE(analyzer->graphTypeFlag_);
    analyzer->SetOpType(true);
    EXPECT_TRUE(AnalyzerBase::opTypeFlag_);
    analyzer->SetOpType(false);
}

TEST_F(ANALYZER_EXTRA_TEST, Flush_NullUploader_NoOp)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->Flush();  // null uploader path
}

TEST_F(ANALYZER_EXTRA_TEST, PrintStats)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->PrintDeviceStats();
    analyzer->PrintHostStats();
}

TEST_F(ANALYZER_EXTRA_TEST, OnOptimizeData_NotInited_EarlyReturn)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->inited_ = false;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "ts_track.data";
    analyzer->OnOptimizeData(req);
}

TEST_F(ANALYZER_EXTRA_TEST, OnOptimizeData_NullOrEmptyFileName)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->OnOptimizeData(nullptr);
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "";
    analyzer->OnOptimizeData(req);
}

TEST_F(ANALYZER_EXTRA_TEST, OnOptimizeData_CtrlData_EndInfo_ClearsState)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    AnalyzerBase::isFftsPlus_ = true;
    AnalyzerBase::rtOpInfo_["k"] = RtOpInfo{};
    AnalyzerBase::tsOpInfo_["k"] = RtOpInfo{};
    AnalyzerBase::graphIdMap_[1] = 2;
    AnalyzerBase::opDescInfos_.push_back(ProfOpDesc{});

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "end_info";
    req->chunkModule = static_cast<int32_t>(
        analysis::dvvp::common::config::FileChunkDataModule::PROFILING_IS_CTRL_DATA);
    analyzer->OnOptimizeData(req);

    EXPECT_FALSE(AnalyzerBase::isFftsPlus_);
    EXPECT_TRUE(AnalyzerBase::rtOpInfo_.empty());
    EXPECT_TRUE(AnalyzerBase::tsOpInfo_.empty());
    EXPECT_TRUE(AnalyzerBase::graphIdMap_.empty());
    EXPECT_TRUE(AnalyzerBase::opDescInfos_.empty());
}

TEST_F(ANALYZER_EXTRA_TEST, OnOptimizeData_CtrlData_OtherFile_NoClear)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    AnalyzerBase::isFftsPlus_ = true;

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "ctrl.data";  // not "end_info"
    req->chunkModule = static_cast<int32_t>(
        analysis::dvvp::common::config::FileChunkDataModule::PROFILING_IS_CTRL_DATA);
    analyzer->OnOptimizeData(req);

    EXPECT_TRUE(AnalyzerBase::isFftsPlus_);
}

TEST_F(ANALYZER_EXTRA_TEST, OnOptimizeData_UnknownFile_Drop)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "random_unknown_file.bin";
    req->chunkSize = 0;
    analyzer->OnOptimizeData(req);
}

TEST_F(ANALYZER_EXTRA_TEST, IsNeedUpdateIndexId_Variants)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    auto &kp = analyzer->analyzerTs_->keypointOpInfo_;
    EXPECT_FALSE(analyzer->IsNeedUpdateIndexId());  // empty

    Analysis::Dvvp::Analyze::KeypointOp info{};
    info.endTime = 0;
    info.uploaded = false;
    kp["1"] = info;
    EXPECT_FALSE(analyzer->IsNeedUpdateIndexId());  // endTime==0

    info.endTime = 100;
    info.uploaded = true;
    kp["2"] = info;
    EXPECT_FALSE(analyzer->IsNeedUpdateIndexId());  // uploaded==true

    info.endTime = 100;
    info.uploaded = false;
    kp["3"] = info;
    EXPECT_TRUE(analyzer->IsNeedUpdateIndexId());
}

TEST_F(ANALYZER_EXTRA_TEST, GetOpIndexId_EmptyOrSingleIncomplete)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    auto &kp = analyzer->analyzerTs_->keypointOpInfo_;
    EXPECT_EQ(0u, analyzer->GetOpIndexId(100));

    Analysis::Dvvp::Analyze::KeypointOp info{};
    info.endTime = 0;
    kp["1"] = info;
    EXPECT_EQ(0u, analyzer->GetOpIndexId(100));  // single incomplete
}

TEST_F(ANALYZER_EXTRA_TEST, GetOpIndexId_InRange)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    auto &kp = analyzer->analyzerTs_->keypointOpInfo_;
    Analysis::Dvvp::Analyze::KeypointOp info{};
    info.startTime = 100;
    info.endTime = 200;
    info.indexId = 42;
    kp["1"] = info;
    info.startTime = 300;
    info.endTime = 400;
    info.indexId = 99;
    kp["2"] = info;

    EXPECT_EQ(42u, analyzer->GetOpIndexId(150));
    EXPECT_EQ(99u, analyzer->GetOpIndexId(350));
    EXPECT_EQ(0u, analyzer->GetOpIndexId(50));  // out of any range
}

TEST_F(ANALYZER_EXTRA_TEST, UpdateOpIndexId_StaticShape_NoOp)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->profileMode_ = PROFILE_MODE_STATIC_SHAPE;
    std::multimap<std::string, Analysis::Dvvp::Analyze::OpTime> opTimes;
    Analysis::Dvvp::Analyze::OpTime ot{};
    ot.indexId = 0;
    opTimes.insert({"a", ot});
    analyzer->UpdateOpIndexId(opTimes);  // static branch returns early
    EXPECT_EQ(0u, opTimes.begin()->second.indexId);
}

TEST_F(ANALYZER_EXTRA_TEST, ConstructAndUploadData_StartGreaterThanEnd_Drop)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    Analysis::Dvvp::Analyze::OpTime ot{};
    ot.start = 200;
    ot.end = 100;  // invalid
    std::string id = "x-0";
    analyzer->ConstructAndUploadData(id, ot);  // early return, no uploader_ deref
    EXPECT_EQ(0u, analyzer->resultCount_);
}

TEST_F(ANALYZER_EXTRA_TEST, UploadAppOp_AllModes_NoData)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    std::multimap<std::string, Analysis::Dvvp::Analyze::OpTime> empty;
    analyzer->profileMode_ = PROFILE_MODE_STEP_TRACE;
    analyzer->UploadAppOp(empty);
    analyzer->profileMode_ = PROFILE_MODE_STATIC_SHAPE;
    analyzer->UploadAppOp(empty);
    analyzer->profileMode_ = PROFILE_MODE_SINGLE_OP;
    analyzer->UploadAppOp(empty);
}

TEST_F(ANALYZER_EXTRA_TEST, UploadKeypointOp_StaticShape_GraphTypeFlag)
{
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->profileMode_ = PROFILE_MODE_STATIC_SHAPE;
    analyzer->graphTypeFlag_ = true;
    auto &kp = analyzer->analyzerTs_->keypointOpInfo_;
    Analysis::Dvvp::Analyze::KeypointOp info{};
    info.endTime = 0;  // not ready -> continue
    kp["1"] = info;
    info.endTime = 200;
    info.modelId = 7;  // graphId==modelId path
    kp["2"] = info;
    analyzer->UploadKeypointOp();  // exits inner loop via return
}

TEST_F(ANALYZER_EXTRA_TEST, TsDataPostProc_InvalidModeEmpty_NoOp)
{
    // With empty opTimes/keypointOpInfo, mode stays INVALID and UploadAppOp is a no-op.
    auto analyzer = std::make_shared<Analyzer>(nullptr);
    analyzer->profileMode_ = PROFILE_MODE_INVALID;
    analyzer->TsDataPostProc();
    EXPECT_EQ(PROFILE_MODE_INVALID, analyzer->profileMode_);
}

// ===== Sub-analyzer Is*Data predicates =====
TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_IsXxxData_Matchers)
{
    AnalyzerGe ge;
    EXPECT_TRUE(ge.IsGeApiOrEventData("foo.api_event.bin"));
    EXPECT_FALSE(ge.IsGeApiOrEventData("nothing"));

    EXPECT_TRUE(ge.IsGeCompactData("xx.node_basic_info.0"));
    EXPECT_FALSE(ge.IsGeCompactData("nothing"));

    EXPECT_TRUE(ge.IsGeContextData("xx.context_id_info"));
    EXPECT_FALSE(ge.IsGeContextData("nothing"));

    EXPECT_TRUE(ge.IsGeGraphIdMapData("xx.graph_id_map"));
    EXPECT_FALSE(ge.IsGeGraphIdMapData("nothing"));

    (void)ge.IsGeData("anything.api_event");
    (void)ge.IsGeData("random");
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerRt_IsRtCompactData)
{
    AnalyzerRt rt;
    EXPECT_TRUE(rt.IsRtCompactData("x.task_track.data"));
    EXPECT_FALSE(rt.IsRtCompactData("nothing"));
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerHwts_IsHwtsData)
{
    AnalyzerHwts hwts;
    EXPECT_TRUE(hwts.IsHwtsData("hwts.data.0"));
    EXPECT_FALSE(hwts.IsHwtsData("nothing"));
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerTs_IsTsData)
{
    AnalyzerTs ts;
    EXPECT_TRUE(ts.IsTsData("ts_track.data.0"));
    EXPECT_FALSE(ts.IsTsData("nothing"));
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerFfts_IsFftsData)
{
    AnalyzerFfts ffts;
    EXPECT_TRUE(ffts.IsFftsData("stars_soc.data.0"));
    EXPECT_FALSE(ffts.IsFftsData("nothing"));
}

TEST_F(ANALYZER_EXTRA_TEST, SubAnalyzer_PrintStats)
{
    AnalyzerGe ge;
    AnalyzerRt rt;
    AnalyzerHwts hwts;
    AnalyzerTs ts;
    AnalyzerFfts ffts;
    ge.PrintStats();
    rt.PrintStats();
    hwts.PrintStats();
    ts.PrintStats();
    ffts.PrintStats();
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_GetStreamType_NotFound)
{
    AnalyzerGe ge;
    int32_t st = -1;
    EXPECT_FALSE(ge.GetStreamType(999, st));
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_GetStreamType_Hit)
{
    AnalyzerGe ge;
    Analysis::Dvvp::Analyze::StreamInfo s{0, 0, KNOWN_SHAPE_STREAM};
    ge.steamState_[3] = s;
    int32_t st = -1;
    EXPECT_TRUE(ge.GetStreamType(3, st));
    EXPECT_EQ(KNOWN_SHAPE_STREAM, st);
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_IsOpInfoCompleted)
{
    AnalyzerGe ge;
    EXPECT_FALSE(ge.IsOpInfoCompleted("missing-0"));
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_GetIsAllStaticShape_DefaultsTrue)
{
    AnalyzerGe ge;
    EXPECT_TRUE(ge.GetIsAllStaticShape());
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_GetModelId_AndOpNameType_Defaults)
{
    AnalyzerGe ge;
    (void)ge.GetModelId(std::string("missing-0"));
    (void)ge.GetModelId(uint32_t(999));
    (void)ge.GetOpName("missing-0");
    (void)ge.GetOpType("missing-0");
}

// ===== Parse with tiny / empty chunks =====
TEST_F(ANALYZER_EXTRA_TEST, AnalyzerGe_Parse_EmptyChunk)
{
    AnalyzerGe ge;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "x.api_event";
    req->chunk = "";
    req->chunkSize = 0;
    ge.GeApiAndEventParse(req);
    ge.GeCompactParse(req);
    ge.GeContextParse(req);
    ge.GeGraphIdMapParse(req);
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerRt_RtCompactParse_EmptyChunk)
{
    AnalyzerRt rt;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "x.task_track";
    req->chunk = "";
    req->chunkSize = 0;
    rt.RtCompactParse(req);
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerHwts_HwtsParse_EmptyChunk)
{
    AnalyzerHwts hwts;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "hwts.data.0";
    req->chunk = "";
    req->chunkSize = 0;
    hwts.HwtsParse(req);
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerFfts_FftsParse_EmptyChunk)
{
    AnalyzerFfts ffts;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "stars_soc.data.0";
    req->chunk = "";
    req->chunkSize = 0;
    ffts.FftsParse(req);
}

TEST_F(ANALYZER_EXTRA_TEST, AnalyzerTs_Parse_EmptyChunk)
{
    AnalyzerTs ts;
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "ts_track.data.0";
    req->chunk = "";
    req->chunkSize = 0;
    ts.Parse(req);
}
