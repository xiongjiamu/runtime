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
#include <map>
#include <string>

#define protected public
#define private public
#include "adprof_collector.h"
#include "errno/error_code.h"

using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp;

extern "C" bool GetIsExit(void);
extern bool GetDeviceId(const std::map<std::string, std::string> &kvPairs, uint32_t &devId);
extern bool GetHostPid(const std::map<std::string, std::string> &kvPairs, int32_t &hostPid);
extern "C" int32_t AdprofStop();

// stub for adprof_collector.cpp's AdprofStart() driver call
drvError_t drvGetLocalDevIDByHostDevID(uint32_t devIndex, uint32_t *hostDeviceId)
{
    if (hostDeviceId != nullptr) {
        *hostDeviceId = devIndex;
    }
    return DRV_ERROR_NONE;
}

class ADPROF_COLLECTOR_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        // ensure clean state at start of each test
        auto *p = AdprofCollector::instance();
        p->started_ = false;
        p->keyValuePairs_.clear();
        p->jobs_.clear();
    }
    void TearDown() override
    {
        auto *p = AdprofCollector::instance();
        p->started_ = false;
        p->keyValuePairs_.clear();
        p->jobs_.clear();
        GlobalMockObject::verify();
    }
};

TEST_F(ADPROF_COLLECTOR_TEST, NotStartedByDefault)
{
    EXPECT_FALSE(AdprofCollector::instance()->AdprofStarted());
}

TEST_F(ADPROF_COLLECTOR_TEST, Init_MissingDevId_Fail)
{
    std::map<std::string, std::string> kv;
    kv["cpu_profiling"] = "on";
    EXPECT_EQ(PROFILING_FAILED, AdprofCollector::instance()->Init(kv));
    EXPECT_FALSE(AdprofCollector::instance()->AdprofStarted());
}

TEST_F(ADPROF_COLLECTOR_TEST, Init_Success_AndAlreadyStarted)
{
    std::map<std::string, std::string> kv = {{"dev_id", "0"}};
    EXPECT_EQ(PROFILING_SUCCESS, AdprofCollector::instance()->Init(kv));
    EXPECT_TRUE(AdprofCollector::instance()->AdprofStarted());
    // already started, returns success but is no-op
    EXPECT_EQ(PROFILING_SUCCESS, AdprofCollector::instance()->Init(kv));
}

TEST_F(ADPROF_COLLECTOR_TEST, UnInit_NotStarted_IsSuccess)
{
    EXPECT_EQ(PROFILING_SUCCESS, AdprofCollector::instance()->UnInit());
}

TEST_F(ADPROF_COLLECTOR_TEST, UnInit_AfterInit)
{
    std::map<std::string, std::string> kv = {{"dev_id", "0"}};
    AdprofCollector::instance()->Init(kv);
    EXPECT_TRUE(AdprofCollector::instance()->AdprofStarted());
    EXPECT_EQ(PROFILING_SUCCESS, AdprofCollector::instance()->UnInit());
    EXPECT_FALSE(AdprofCollector::instance()->AdprofStarted());
}

TEST_F(ADPROF_COLLECTOR_TEST, StartCollectJob_NotStarted_Fail)
{
    EXPECT_EQ(PROFILING_FAILED, AdprofCollector::instance()->StartCollectJob());
}

TEST_F(ADPROF_COLLECTOR_TEST, MakeCfg_ReturnsNonNull)
{
    auto cfg = AdprofCollector::instance()->MakeCfg();
    EXPECT_NE(nullptr, cfg);
    EXPECT_NE(nullptr, cfg->comParams);
}

TEST_F(ADPROF_COLLECTOR_TEST, Report_NotStarted_Fail)
{
    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->fileName = "x";
    chunk->chunkSize = 10;
    EXPECT_EQ(PROFILING_FAILED, AdprofCollector::instance()->Report(chunk));
}

TEST_F(ADPROF_COLLECTOR_TEST, Report_NullChunk_Fail)
{
    std::map<std::string, std::string> kv = {{"dev_id", "0"}};
    AdprofCollector::instance()->Init(kv);
    EXPECT_EQ(PROFILING_FAILED, AdprofCollector::instance()->Report(nullptr));
}

TEST_F(ADPROF_COLLECTOR_TEST, SpilitChunk_EmptyAndSplit)
{
    ProfileFileChunk f;
    f.chunkSize = 0;
    f.chunk = "";
    auto out = AdprofCollector::instance()->SpilitChunk(f, 100);
    EXPECT_TRUE(out.empty());

    f.chunkSize = 250;
    f.chunk = std::string(250, 'A');
    f.fileName = "x";
    out = AdprofCollector::instance()->SpilitChunk(f, 100);
    EXPECT_EQ(3u, out.size());  // 100 + 100 + 50
    EXPECT_EQ(100u, out[0].chunkSize);
    EXPECT_EQ(100u, out[1].chunkSize);
    EXPECT_EQ(50u, out[2].chunkSize);
}

TEST_F(ADPROF_COLLECTOR_TEST, GetDeviceId_Variants)
{
    std::map<std::string, std::string> kv;
    uint32_t id = 0;
    EXPECT_FALSE(GetDeviceId(kv, id));  // missing

    kv["dev_id"] = "abc";  // invalid
    EXPECT_FALSE(GetDeviceId(kv, id));

    kv["dev_id"] = "42";
    EXPECT_TRUE(GetDeviceId(kv, id));
    EXPECT_EQ(42u, id);
}

TEST_F(ADPROF_COLLECTOR_TEST, GetHostPid_Variants)
{
    std::map<std::string, std::string> kv;
    int32_t pid = 0;
    EXPECT_FALSE(GetHostPid(kv, pid));  // missing

    kv["host_pid"] = "abc";  // invalid
    EXPECT_FALSE(GetHostPid(kv, pid));

    kv["host_pid"] = "1234";
    EXPECT_TRUE(GetHostPid(kv, pid));
    EXPECT_EQ(1234, pid);
}

TEST_F(ADPROF_COLLECTOR_TEST, AdprofStop_AlwaysSuccess)
{
    EXPECT_EQ(PROFILING_SUCCESS, AdprofStop());
}

TEST_F(ADPROF_COLLECTOR_TEST, GetIsExit_Default)
{
    (void)GetIsExit();
}

TEST_F(ADPROF_COLLECTOR_TEST, ModifyParam_Int32_Variants)
{
    auto *p = AdprofCollector::instance();
    p->keyValuePairs_["my_int"] = "42";
    int32_t v = 0;
    p->ModifyParam(v, "my_int");
    EXPECT_EQ(42, v);

    p->keyValuePairs_["bad_int"] = "notanum";
    int32_t v2 = 100;
    p->ModifyParam(v2, "bad_int");  // parse fails, return; v2 unchanged
    EXPECT_EQ(100, v2);

    int32_t v3 = 7;
    p->ModifyParam(v3, "missing_key");  // not present, return; v3 unchanged
    EXPECT_EQ(7, v3);
}

TEST_F(ADPROF_COLLECTOR_TEST, ModifyParam_String_Variants)
{
    auto *p = AdprofCollector::instance();
    p->keyValuePairs_["my_str"] = "hello";
    std::string s;
    p->ModifyParam(s, "my_str");
    EXPECT_EQ("hello", s);

    std::string s2 = "default";
    p->ModifyParam(s2, "missing");  // not present, unchanged
    EXPECT_EQ("default", s2);
}
