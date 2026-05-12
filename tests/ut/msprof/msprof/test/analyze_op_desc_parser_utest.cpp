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
#include <vector>

#define protected public
#define private public
#include "op_desc_parser.h"
#include "data_struct.h"
#include "utils/utils.h"
#include "acl_prof.h"

using namespace Analysis::Dvvp::Analyze;
using namespace analysis::dvvp::common::utils;

namespace {
ProfOpDesc MakeOpDesc(uint64_t opIndex, uint32_t modelId = 1u, uint32_t threadId = 7u, uint32_t devId = 0u,
                      uint32_t flag = 0u)
{
    ProfOpDesc d{};
    d.modelId = modelId;
    d.flag = flag;
    d.threadId = threadId;
    d.opIndex = opIndex;
    d.duration = 200u;
    d.start = 100u;
    d.end = 300u;
    d.executionTime = 150u;
    d.cubeFops = 11u;
    d.vectorFops = 22u;
    d.devId = devId;
    // signature must be re-computed last
    d.signature = Utils::GenerateSignature(
        reinterpret_cast<const uint8_t *>(&d) + sizeof(uint32_t),
        sizeof(ProfOpDesc) - sizeof(uint32_t));
    return d;
}
}  // namespace

class ANALYZE_OP_DESC_PARSER_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpDescSize)
{
    EXPECT_EQ(sizeof(ProfOpDesc), OpDescParser::GetOpDescSize());
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpNum_InvalidParams)
{
    uint32_t opNum = 0;
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetOpNum(nullptr, 0, &opNum));

    ProfOpDesc d = MakeOpDesc(1u);
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetOpNum(&d, sizeof(d), nullptr));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpNum_LenNotMultiple)
{
    char buf[8] = {0};
    uint32_t opNum = 0;
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetOpNum(buf, sizeof(buf), &opNum));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpNum_Success)
{
    auto d1 = MakeOpDesc(1u);
    auto d2 = MakeOpDesc(2u);
    std::vector<ProfOpDesc> buf{d1, d2};
    uint32_t opNum = 0;
    EXPECT_EQ(ACL_SUCCESS,
              OpDescParser::GetOpNum(buf.data(), static_cast<uint32_t>(buf.size() * sizeof(ProfOpDesc)), &opNum));
    EXPECT_EQ(2u, opNum);
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpNum_InvalidSignature)
{
    ProfOpDesc d{};
    d.modelId = 42u;
    d.signature = 0xDEADBEEFu;  // wrong
    uint32_t opNum = 0;
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetOpNum(&d, sizeof(d), &opNum));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetModelId_Variants)
{
    uint32_t v = 0;
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetModelId(nullptr, 0, 0, &v));

    auto d = MakeOpDesc(1u, 42u);
    EXPECT_EQ(ACL_SUCCESS, OpDescParser::GetModelId(&d, sizeof(d), 0, &v));
    EXPECT_EQ(42u, v);

    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetModelId(&d, sizeof(d), 99, &v));  // index out of range
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetThreadId_GetDeviceId)
{
    auto d = MakeOpDesc(1u, 1u, 7u, 5u);
    uint32_t v = 0;
    EXPECT_EQ(ACL_SUCCESS, OpDescParser::GetThreadId(&d, sizeof(d), 0, &v));
    EXPECT_EQ(7u, v);

    EXPECT_EQ(ACL_SUCCESS, OpDescParser::GetDeviceId(&d, sizeof(d), 0, &v));
    EXPECT_EQ(5u, v);

    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetThreadId(nullptr, 0, 0, &v));
    EXPECT_NE(ACL_SUCCESS, OpDescParser::GetDeviceId(nullptr, 0, 0, &v));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpStart_End_Duration_Exec_CubeFops_VecFops)
{
    auto d = MakeOpDesc(1u);
    auto len = static_cast<uint32_t>(sizeof(d));
    EXPECT_EQ(100u, OpDescParser::GetOpStart(&d, len, 0));
    EXPECT_EQ(300u, OpDescParser::GetOpEnd(&d, len, 0));
    EXPECT_EQ(200u, OpDescParser::GetOpDuration(&d, len, 0));
    EXPECT_EQ(150u, OpDescParser::GetOpExecutionTime(&d, len, 0));
    EXPECT_EQ(11u, OpDescParser::GetOpCubeFops(&d, len, 0));
    EXPECT_EQ(22u, OpDescParser::GetOpVectorFops(&d, len, 0));

    EXPECT_EQ(0u, OpDescParser::GetOpStart(nullptr, 0, 0));
    EXPECT_EQ(0u, OpDescParser::GetOpEnd(nullptr, 0, 0));
    EXPECT_EQ(0u, OpDescParser::GetOpDuration(nullptr, 0, 0));
    EXPECT_EQ(0u, OpDescParser::GetOpExecutionTime(nullptr, 0, 0));
    EXPECT_EQ(0u, OpDescParser::GetOpCubeFops(nullptr, 0, 0));
    EXPECT_EQ(0u, OpDescParser::GetOpVectorFops(nullptr, 0, 0));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpFlag)
{
    auto d = MakeOpDesc(1u, 1u, 7u, 0u, ACL_SUBSCRIBE_OP_THREAD);
    auto len = static_cast<uint32_t>(sizeof(d));
    EXPECT_EQ(static_cast<uint32_t>(ACL_SUBSCRIBE_OP_THREAD), OpDescParser::GetOpFlag(&d, len, 0));
    EXPECT_EQ(static_cast<uint32_t>(ACL_SUBSCRIBE_NONE), OpDescParser::GetOpFlag(nullptr, len, 0));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpAttriValue_ThreadIdMatched)
{
    auto d = MakeOpDesc(1u, 1u, 9u, 0u, ACL_SUBSCRIBE_OP_THREAD);
    auto len = static_cast<uint32_t>(sizeof(d));
    const char *p = OpDescParser::GetOpAttriValue(&d, len, 0, ACL_SUBSCRIBE_ATTRI_THREADID);
    ASSERT_NE(nullptr, p);
    EXPECT_STREQ("9", p);
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpAttriValue_NullData)
{
    EXPECT_EQ(nullptr, OpDescParser::GetOpAttriValue(nullptr, 0, 0, ACL_SUBSCRIBE_ATTRI_THREADID));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpAttriValue_FlagMismatch)
{
    auto d = MakeOpDesc(1u, 1u, 9u, 0u, 0u);  // flag 0
    auto len = static_cast<uint32_t>(sizeof(d));
    EXPECT_EQ(nullptr, OpDescParser::GetOpAttriValue(&d, len, 0, ACL_SUBSCRIBE_ATTRI_THREADID));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, SetOpAndGet_TypeNameRoundtrip)
{
    auto *p = OpDescParser::instance();
    uint64_t key = p->SetOpTypeAndOpName("MyType", "MyName");
    EXPECT_NE(0u, key);

    auto d = MakeOpDesc(key);
    auto len = static_cast<uint32_t>(sizeof(d));
    size_t typeLen = 0;
    EXPECT_EQ(ACL_SUCCESS, p->GetOpTypeLen(&d, len, &typeLen, 0));
    EXPECT_EQ(std::string("MyType").size() + 1, typeLen);
    std::vector<char> typeBuf(typeLen, '\0');
    EXPECT_EQ(ACL_SUCCESS, p->GetOpType(&d, len, typeBuf.data(), static_cast<uint32_t>(typeLen), 0));
    EXPECT_STREQ("MyType", typeBuf.data());

    size_t nameLen = 0;
    EXPECT_EQ(ACL_SUCCESS, p->GetOpNameLen(&d, len, &nameLen, 0));
    EXPECT_EQ(std::string("MyName").size() + 1, nameLen);
    std::vector<char> nameBuf(nameLen, '\0');
    EXPECT_EQ(ACL_SUCCESS, p->GetOpName(&d, len, nameBuf.data(), static_cast<uint32_t>(nameLen), 0));
    EXPECT_STREQ("MyName", nameBuf.data());
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpType_AfterEraseFails)
{
    auto *p = OpDescParser::instance();
    uint64_t key = p->SetOpTypeAndOpName("X", "Y");
    EXPECT_NE(0u, key);
    auto d = MakeOpDesc(key);
    auto len = static_cast<uint32_t>(sizeof(d));
    char tbuf[8] = {0};
    EXPECT_EQ(ACL_SUCCESS, p->GetOpType(&d, len, tbuf, sizeof(tbuf), 0));
    // second call: key already erased
    EXPECT_NE(ACL_SUCCESS, p->GetOpType(&d, len, tbuf, sizeof(tbuf), 0));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpTypeLen_NullParams)
{
    auto d = MakeOpDesc(1u);
    size_t l = 0;
    EXPECT_NE(ACL_SUCCESS, OpDescParser::instance()->GetOpTypeLen(nullptr, 0, &l, 0));
    EXPECT_NE(ACL_SUCCESS, OpDescParser::instance()->GetOpTypeLen(&d, sizeof(d), nullptr, 0));
}

TEST_F(ANALYZE_OP_DESC_PARSER_TEST, GetOpName_NullParams)
{
    auto d = MakeOpDesc(1u);
    char buf[4] = {0};
    EXPECT_NE(ACL_SUCCESS, OpDescParser::instance()->GetOpName(nullptr, 0, buf, sizeof(buf), 0));
    EXPECT_NE(ACL_SUCCESS, OpDescParser::instance()->GetOpName(&d, sizeof(d), nullptr, sizeof(buf), 0));
    EXPECT_NE(ACL_SUCCESS, OpDescParser::instance()->GetOpName(&d, sizeof(d), buf, 0, 0));
}
