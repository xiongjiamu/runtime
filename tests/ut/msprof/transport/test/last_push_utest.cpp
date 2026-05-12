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
#include "transport/hash_data.h"
#include "transport/uploader_mgr.h"
#include "message/prof_params.h"
#include "errno/error_code.h"
#include "config/config.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;
using namespace analysis::dvvp::common::config;

class LAST_PUSH_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        HashData::instance()->Uninit();
        UploaderMgr::instance()->Uninit();
    }
    void TearDown() override
    {
        HashData::instance()->Uninit();
        UploaderMgr::instance()->Uninit();
        GlobalMockObject::verify();
    }
};

TEST_F(LAST_PUSH_TEST, HashData_GenIdDuplicate)
{
    HashData::instance()->Init();
    auto *h = HashData::instance();
    const char *data = "abc";
    uint64_t id1 = h->GenHashId("DATA_PREPROCESS", data, 3);
    uint64_t id2 = h->GenHashId("DATA_PREPROCESS", data, 3);
    EXPECT_EQ(id1, id2);

    uint64_t id3 = h->GenHashId("UNKNOWN_MODULE", data, 3);
    EXPECT_EQ(0U, id3);
}

TEST_F(LAST_PUSH_TEST, HashData_GetHashInfo)
{
    HashData::instance()->Init();
    uint64_t id = HashData::instance()->GenHashId("some_info_string");
    EXPECT_NE(0U, id);
    std::string& info = HashData::instance()->GetHashInfo(id);
    EXPECT_EQ("some_info_string", info);

    // duplicate
    uint64_t id2 = HashData::instance()->GenHashId("some_info_string");
    EXPECT_EQ(id, id2);

    // empty
    uint64_t bad = HashData::instance()->GenHashId("");
    EXPECT_EQ(std::numeric_limits<uint64_t>::max(), bad);

    std::string &missing = HashData::instance()->GetHashInfo(99999);
    EXPECT_TRUE(missing.empty());
}

TEST_F(LAST_PUSH_TEST, HashData_GetHashKeys)
{
    HashData::instance()->Init();
    HashData::instance()->GenHashId("info1");
    HashData::instance()->GenHashId("info2");
    std::string saveHashData;
    int32_t r = HashData::instance()->GetHashKeys(saveHashData);
    (void)r;
    EXPECT_FALSE(saveHashData.empty());
}

TEST_F(LAST_PUSH_TEST, HashData_FillPbData)
{
    HashData::instance()->Init();
    auto fileChunk = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    HashData::instance()->FillPbData(0, "data", fileChunk, true);
    EXPECT_FALSE(fileChunk->fileName.empty());

    auto fileChunk2 = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    HashData::instance()->FillPbData("my_module", 1, "more data", fileChunk2, false);
    EXPECT_FALSE(fileChunk2->fileName.empty());
}

TEST_F(LAST_PUSH_TEST, HashData_SaveAfterInit)
{
    auto *h = HashData::instance();
    h->Init();
    h->GenHashId("DATA_PREPROCESS", "x", 1);
    h->SaveHashData(MSVP_MAX_DEV_NUM);
    h->SaveHashData(0);
    h->SaveNewHashData(true);
    h->SaveNewHashData(false);
}
