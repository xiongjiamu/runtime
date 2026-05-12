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

#define protected public
#define private public
#include "parser_transport.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp;

class PARSER_TRANSPORT_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PARSER_TRANSPORT_TEST, Construct_NullUploader)
{
    ParserTransport pt(nullptr);
    EXPECT_NE(nullptr, pt.analyzer_);
}

TEST_F(PARSER_TRANSPORT_TEST, SendBuffer_RawBytes_AlwaysOk)
{
    ParserTransport pt(nullptr);
    char buf[4] = {0};
    EXPECT_EQ(0, pt.SendBuffer(buf, sizeof(buf)));
}

TEST_F(PARSER_TRANSPORT_TEST, SendBuffer_FileChunk_AfterClose_Fail)
{
    ParserTransport pt(nullptr);
    pt.CloseSession();
    auto req = std::make_shared<ProfileFileChunk>();
    EXPECT_EQ(-1, pt.SendBuffer(req));  // analyzer was reset
}

TEST_F(PARSER_TRANSPORT_TEST, SendBuffer_FileChunk_AnalyzerPresent)
{
    ParserTransport pt(nullptr);
    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "";  // empty -> analyzer drops; no uploader call
    EXPECT_EQ(0, pt.SendBuffer(req));
}

TEST_F(PARSER_TRANSPORT_TEST, CloseSession_Idempotent)
{
    ParserTransport pt(nullptr);
    EXPECT_EQ(0, pt.CloseSession());
    EXPECT_EQ(0, pt.CloseSession());
}

TEST_F(PARSER_TRANSPORT_TEST, WriteDone_AfterClose)
{
    ParserTransport pt(nullptr);
    pt.WriteDone();
    pt.CloseSession();
    pt.WriteDone();  // no analyzer after close
}

TEST_F(PARSER_TRANSPORT_TEST, SetDevId_AfterClose_NoOp)
{
    ParserTransport pt(nullptr);
    pt.SetDevId("0");
    pt.CloseSession();
    pt.SetDevId("1");  // analyzer is nullptr; no crash
}

TEST_F(PARSER_TRANSPORT_TEST, SetType_AnyValue)
{
    ParserTransport pt(nullptr);
    pt.SetType(0);
    pt.SetType(42);
    pt.CloseSession();
    pt.SetType(7);  // after close
}
