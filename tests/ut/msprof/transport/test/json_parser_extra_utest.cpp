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
#include <string>
#include <sys/stat.h>

#define protected public
#define private public
#include "json_parser.h"
#include "errno/error_code.h"
#include "utils/utils.h"

using namespace Msprofiler::Parser;
using namespace analysis::dvvp::common::utils;

namespace {
const std::string kJpDir = "/tmp/transport_json_parser_extra";

void WriteFile(const std::string &p, const std::string &content)
{
    std::ofstream ofs(p);
    ofs << content;
    ofs.close();
}
}  // namespace

class JSON_PARSER_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kJpDir, true);
        (void)mkdir(kJpDir.c_str(), 0755);
        JsonParser::instance()->UnInit();
    }
    void TearDown() override
    {
        JsonParser::instance()->UnInit();
        GlobalMockObject::verify();
        Utils::RemoveDir(kJpDir, true);
    }
};

TEST_F(JSON_PARSER_EXTRA_TEST, InitNonExistentFile)
{
    JsonParser::instance()->Init("/no/such/json.json");
    EXPECT_TRUE(JsonParser::instance()->isInited_);
}

TEST_F(JSON_PARSER_EXTRA_TEST, InitEmptyFile)
{
    std::string path = kJpDir + "/empty.json";
    WriteFile(path, "");
    JsonParser::instance()->Init(path);
}

TEST_F(JSON_PARSER_EXTRA_TEST, InitInvalidJson)
{
    std::string path = kJpDir + "/bad.json";
    WriteFile(path, "not json content");
    JsonParser::instance()->Init(path);
}

TEST_F(JSON_PARSER_EXTRA_TEST, InitValidJsonEmpty)
{
    std::string path = kJpDir + "/empty_obj.json";
    WriteFile(path, "{}");
    JsonParser::instance()->Init(path);
}

TEST_F(JSON_PARSER_EXTRA_TEST, ValidJsonWithModulesReporters)
{
    std::string path = kJpDir + "/full.json";
    WriteFile(path,
        "{\"cann\":{"
        "\"modules\":["
        "{\"module\":\"ACL\",\"profSwitch\":\"on\"},"
        "{\"module\":\"RUNTIME\",\"profSwitch\":\"off\"},"
        "{\"module\":\"unknown_module\",\"profSwitch\":\"on\"}"
        "],"
        "\"reporters\":["
        "{\"reporter\":\"API_EVENT\",\"reporterSwitch\":\"on\",\"reportBufferLen\":100},"
        "{\"reporter\":\"COMPACT\",\"reporterSwitch\":\"off\"},"
        "{\"reporter\":\"unknown_reporter\"}"
        "]"
        "}}");
    JsonParser::instance()->Init(path);
}

TEST_F(JSON_PARSER_EXTRA_TEST, ValidJsonWithChannels)
{
    std::string path = kJpDir + "/chan.json";
    WriteFile(path,
        "{\"device\":{"
        "\"channels\":["
        "{\"channel\":1,\"peroid\":100,\"channelBufferSize\":1024,"
            "\"driverBufferSize\":2048,\"threshold\":10,"
            "\"profSwitch\":\"on\",\"reporterSwitch\":\"on\"},"
        "{\"channel\":2,\"peroid\":-1},"
        "{\"channel\":99999},"
        "{\"channel\":-1}"
        "]"
        "}}");
    JsonParser::instance()->Init(path);
}

TEST_F(JSON_PARSER_EXTRA_TEST, CheckIdMethods)
{
    auto *jp = JsonParser::instance();
    EXPECT_TRUE(jp->CheckJsonModuleId("ACL"));
    EXPECT_TRUE(jp->CheckJsonModuleId("RUNTIME"));
    EXPECT_TRUE(jp->CheckJsonModuleId("MSPROF"));
    EXPECT_FALSE(jp->CheckJsonModuleId("invalid_xyz"));

    EXPECT_TRUE(jp->CheckJsonReporterId("API_EVENT"));
    EXPECT_TRUE(jp->CheckJsonReporterId("COMPACT"));
    EXPECT_FALSE(jp->CheckJsonReporterId("invalid_xyz"));

    EXPECT_FALSE(jp->CheckJsonChannelId(-1));
    EXPECT_FALSE(jp->CheckJsonChannelId(999999));
}

TEST_F(JSON_PARSER_EXTRA_TEST, GetterDefaults)
{
    auto *jp = JsonParser::instance();
    EXPECT_TRUE(jp->GetJsonModuleReporterSwitch(0));
    EXPECT_EQ(0U, jp->GetJsonModuleReporterBufferLen(0));
    EXPECT_TRUE(jp->GetJsonChannelReporterSwitch(0));
    EXPECT_TRUE(jp->GetJsonChannelProfSwitch(0));
    EXPECT_EQ(0U, jp->GetJsonChannelReportBufferLen(0));
    EXPECT_EQ(0U, jp->GetJsonChannelDriverBufferLen(0));
    EXPECT_EQ(0U, jp->GetJsonChannelPeroid(0));
    EXPECT_EQ(0U, jp->GetJsonChannelThreshold(0));
}

TEST_F(JSON_PARSER_EXTRA_TEST, ReInit)
{
    JsonParser::instance()->Init("/no/such/json.json");
    EXPECT_TRUE(JsonParser::instance()->isInited_);
    JsonParser::instance()->Init("/no/such/json2.json");  // no-op since inited
    JsonParser::instance()->UnInit();
    EXPECT_FALSE(JsonParser::instance()->isInited_);
    JsonParser::instance()->UnInit();
}
