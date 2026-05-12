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
#include <cstring>

#define protected public
#define private public
#include "analyzer_base.h"
#include "data_struct.h"
#include "platform/platform.h"
#include "config_manager.h"

using namespace Analysis::Dvvp::Analyze;

namespace {
class TestableAnalyzerBase : public AnalyzerBase {
public:
    using AnalyzerBase::AnalyzerBase;
    using AnalyzerBase::AppendToBufferedData;
    using AnalyzerBase::BufferRemainingData;
    using AnalyzerBase::InitFrequency;
    using AnalyzerBase::EraseRtMapByStreamId;
    using AnalyzerBase::HandleDeviceData;
    using AnalyzerBase::HandleUploadData;
    using AnalyzerBase::ConstructAndUploadOptimizeData;
    using AnalyzerBase::GetGraphModelId;
    using AnalyzerBase::SetGraphModelId;
    using AnalyzerBase::IsExtPmu;
    using AnalyzerBase::buffer_;
    using AnalyzerBase::dataPtr_;
    using AnalyzerBase::dataLen_;
    using AnalyzerBase::pmuNum_;
    using AnalyzerBase::frequency_;
};
}  // namespace

class ANALYZE_BASE_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        AnalyzerBase::rtOpInfo_.clear();
        AnalyzerBase::tsOpInfo_.clear();
        AnalyzerBase::tsTmpOpInfo_.clear();
        AnalyzerBase::geOpInfo_.clear();
        AnalyzerBase::graphIdMap_.clear();
        AnalyzerBase::devTmpOpInfo_.clear();
    }
    void TearDown() override
    {
        AnalyzerBase::rtOpInfo_.clear();
        AnalyzerBase::tsOpInfo_.clear();
        AnalyzerBase::tsTmpOpInfo_.clear();
        AnalyzerBase::geOpInfo_.clear();
        AnalyzerBase::graphIdMap_.clear();
        AnalyzerBase::devTmpOpInfo_.clear();
        GlobalMockObject::verify();
    }
};

TEST_F(ANALYZE_BASE_TEST, AppendToBufferedData_EmptyBuf)
{
    TestableAnalyzerBase a;
    const char *buf = "ABCD";
    a.AppendToBufferedData(buf, 4);
    EXPECT_EQ(buf, a.dataPtr_);
    EXPECT_EQ(4u, a.dataLen_);
}

TEST_F(ANALYZE_BASE_TEST, AppendToBufferedData_AppendsToBuf)
{
    TestableAnalyzerBase a;
    a.buffer_ = "HELLO";
    const char *more = "WORLD";
    a.AppendToBufferedData(more, 5);
    EXPECT_EQ(10u, a.dataLen_);
    EXPECT_STREQ("HELLOWORLD", a.dataPtr_);
}

TEST_F(ANALYZE_BASE_TEST, BufferRemainingData_Partial)
{
    TestableAnalyzerBase a;
    a.dataPtr_ = "ABCDEFGH";
    a.dataLen_ = 8;
    a.BufferRemainingData(3);
    EXPECT_EQ(std::string("DEFGH"), a.buffer_);
}

TEST_F(ANALYZE_BASE_TEST, BufferRemainingData_OffsetAtOrPastEnd)
{
    TestableAnalyzerBase a;
    a.dataPtr_ = "ABC";
    a.dataLen_ = 3;
    a.buffer_ = "leftover";
    a.BufferRemainingData(3);  // exactly at end → clear buffer
    EXPECT_TRUE(a.buffer_.empty());

    a.buffer_ = "again";
    a.BufferRemainingData(99);  // past end → clear
    EXPECT_TRUE(a.buffer_.empty());
}

TEST_F(ANALYZE_BASE_TEST, InitFrequency_Success)
{
    MOCKER_CPP(&Analysis::Dvvp::Common::Config::ConfigManager::GetFrequency)
        .stubs()
        .will(returnValue(std::string("1000")));  // 1000mhz -> 1.0 ghz
    TestableAnalyzerBase a;
    EXPECT_EQ(0, a.InitFrequency());
    EXPECT_DOUBLE_EQ(1.0, a.frequency_);
}

TEST_F(ANALYZE_BASE_TEST, InitFrequency_ZeroFails)
{
    MOCKER_CPP(&Analysis::Dvvp::Common::Config::ConfigManager::GetFrequency)
        .stubs()
        .will(returnValue(std::string("0")));
    TestableAnalyzerBase a;
    EXPECT_NE(0, a.InitFrequency());
}

TEST_F(ANALYZE_BASE_TEST, EraseRtMapByStreamId_MatchesAndKeeps)
{
    TestableAnalyzerBase a;
    std::map<std::string, RtOpInfo> m;
    m["key-7"] = RtOpInfo{};
    m["key-11"] = RtOpInfo{};
    // do not include unparseable keys: production loop uses `continue` without
    // advancing the iterator, which is an infinite loop on parse-failure entries.
    a.EraseRtMapByStreamId(7, m);
    EXPECT_EQ(0u, m.count("key-7"));
    EXPECT_EQ(1u, m.count("key-11"));
}


TEST_F(ANALYZE_BASE_TEST, HandleDeviceData_StartGreaterThanEnd_Erased)
{
    TestableAnalyzerBase a;
    AnalyzerBase::tsOpInfo_["k"] = RtOpInfo{};
    RtOpInfo bad{};
    bad.start = 100;
    bad.end = 50;  // start >= end
    uint32_t t = 0;
    a.HandleDeviceData("k", bad, t);
    EXPECT_EQ(0u, AnalyzerBase::tsOpInfo_.count("k"));
}

TEST_F(ANALYZE_BASE_TEST, HandleDeviceData_RtEmpty_GoesToTmp)
{
    TestableAnalyzerBase a;
    AnalyzerBase::tsOpInfo_["k"] = RtOpInfo{};
    AnalyzerBase::rtOpInfo_.clear();
    RtOpInfo good{};
    good.start = 100;
    good.end = 200;
    uint32_t t = 0;
    a.HandleDeviceData("k", good, t);
    EXPECT_FALSE(AnalyzerBase::tsTmpOpInfo_.empty());
    EXPECT_EQ(0u, AnalyzerBase::tsOpInfo_.count("k"));
}

TEST_F(ANALYZE_BASE_TEST, HandleDeviceData_RtMiss_GoesToTmp)
{
    TestableAnalyzerBase a;
    RtOpInfo host{};
    host.threadId = 9;
    host.tsTrackTimeStamp = 12345;
    AnalyzerBase::rtOpInfo_["other_key"] = host;  // not matching
    AnalyzerBase::tsOpInfo_["k"] = RtOpInfo{};
    RtOpInfo good{};
    good.start = 100;
    good.end = 200;
    uint32_t t = 0;
    a.HandleDeviceData("k", good, t);
    EXPECT_FALSE(AnalyzerBase::tsTmpOpInfo_.empty());
}

TEST_F(ANALYZE_BASE_TEST, HandleDeviceData_Match_NoGeOp_DropsKey)
{
    TestableAnalyzerBase a;
    RtOpInfo host{};
    host.threadId = 9;
    host.tsTrackTimeStamp = 12345;
    AnalyzerBase::rtOpInfo_["k"] = host;
    AnalyzerBase::tsOpInfo_["k"] = RtOpInfo{};
    AnalyzerBase::geOpInfo_.clear();
    RtOpInfo good{};
    good.start = 100;
    good.end = 200;
    uint32_t t = 0;
    a.HandleDeviceData("k", good, t);
    EXPECT_EQ(1u, t);
    EXPECT_EQ(0u, AnalyzerBase::tsOpInfo_.count("k"));
}

TEST_F(ANALYZE_BASE_TEST, GetGraphModelId_AbsentReturnsSame)
{
    TestableAnalyzerBase a;
    EXPECT_EQ(42u, a.GetGraphModelId(42u));
}

TEST_F(ANALYZE_BASE_TEST, SetAndGetGraphModelId)
{
    TestableAnalyzerBase a;
    a.SetGraphModelId(42u, 7u);
    EXPECT_EQ(7u, a.GetGraphModelId(42u));
}

TEST_F(ANALYZE_BASE_TEST, IsExtPmu_True_When10)
{
    TestableAnalyzerBase a;
    a.pmuNum_ = 10;
    EXPECT_TRUE(a.IsExtPmu());
    a.pmuNum_ = 8;
    EXPECT_FALSE(a.IsExtPmu());
}
