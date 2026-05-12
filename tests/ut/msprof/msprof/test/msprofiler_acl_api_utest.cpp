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
#include <vector>

#include "msprofiler_acl_api.h"
#include "data_struct.h"
#include "utils/utils.h"
#include "op_desc_parser.h"

using namespace Msprofiler::AclApi;
using namespace Analysis::Dvvp::Analyze;
using namespace analysis::dvvp::common::utils;

namespace {
Analysis::Dvvp::Analyze::ProfOpDesc MakeProfOpDesc(uint64_t opIdx = 1)
{
    Analysis::Dvvp::Analyze::ProfOpDesc d{};
    d.modelId = 7;
    d.threadId = 1;
    d.opIndex = opIdx;
    d.start = 100;
    d.end = 200;
    d.duration = 100;
    d.executionTime = 50;
    d.devId = 0;
    d.signature = Utils::GenerateSignature(
        reinterpret_cast<const uint8_t *>(&d) + sizeof(uint32_t),
        sizeof(d) - sizeof(uint32_t));
    return d;
}
}  // namespace

class MSPROFILER_ACL_API_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(MSPROFILER_ACL_API_TEST, ProfGetOpDescSize_NullArg)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, ProfGetOpDescSize(nullptr));
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfGetOpDescSize_Success)
{
    size_t sz = 0;
    EXPECT_EQ(ACL_SUCCESS, ProfGetOpDescSize(&sz));
    EXPECT_EQ(sizeof(ProfOpDesc), sz);
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfGetOpNum_Success)
{
    auto d = MakeProfOpDesc();
    uint32_t n = 0;
    EXPECT_EQ(ACL_SUCCESS, ProfGetOpNum(&d, sizeof(d), &n));
    EXPECT_EQ(1u, n);
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfGetOpNum_Invalid)
{
    uint32_t n = 0;
    char buf[8] = {0};
    EXPECT_NE(ACL_SUCCESS, ProfGetOpNum(buf, sizeof(buf), &n));  // not aligned to ProfOpDesc
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfGetOpTypeLen_Roundtrip)
{
    OpDescParser::instance()->SetOpTypeAndOpName("MyType_AclApi", "MyName_AclApi");
    // SetOpTypeAndOpName returned a new opIndex; we still can use it via opDesc.opIndex
    // by reading directly from the singleton's last opIndex_:
    uint64_t key = OpDescParser::instance()->opIndex_;
    auto d = MakeProfOpDesc(key);
    size_t typeLen = 0;
    EXPECT_EQ(ACL_SUCCESS, ProfGetOpTypeLen(&d, sizeof(d), 0, &typeLen));
    EXPECT_GT(typeLen, 0u);
    std::vector<char> buf(typeLen, '\0');
    EXPECT_EQ(ACL_SUCCESS, ProfGetOpType(&d, sizeof(d), 0, buf.data(), typeLen));
    EXPECT_STREQ("MyType_AclApi", buf.data());
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfAclGetOpVal_Dispatch)
{
    auto d = MakeProfOpDesc();
    size_t sz = 0;
    EXPECT_EQ(ACL_SUCCESS, ProfAclGetOpVal(ACL_OP_DESC_SIZE, &d, sizeof(d), 0, &sz, sizeof(sz)));
    EXPECT_EQ(sizeof(ProfOpDesc), sz);

    uint32_t n = 0;
    EXPECT_EQ(ACL_SUCCESS, ProfAclGetOpVal(ACL_OP_NUM, &d, sizeof(d), 0, &n, sizeof(n)));

    // unknown type returns PROFILING_FAILED
    int dummy = 0;
    EXPECT_NE(ACL_SUCCESS, ProfAclGetOpVal(99999u, &d, sizeof(d), 0, &dummy, sizeof(dummy)));
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfAclGetOpTime_Dispatch)
{
    auto d = MakeProfOpDesc();
    EXPECT_EQ(100u, ProfAclGetOpTime(ACL_OP_START, &d, sizeof(d), 0));
    EXPECT_EQ(200u, ProfAclGetOpTime(ACL_OP_END, &d, sizeof(d), 0));
    EXPECT_EQ(100u, ProfAclGetOpTime(ACL_OP_DURATION, &d, sizeof(d), 0));
    EXPECT_NE(0u, ProfAclGetOpTime(99999u, &d, sizeof(d), 0));  // unknown branch
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfAclGetOpAttriVal_InvalidType)
{
    auto d = MakeProfOpDesc();
    EXPECT_EQ(nullptr, ProfAclGetOpAttriVal(99999u, &d, sizeof(d), 0, 0));
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfAclDrvGetDevNum_ReturnsValue)
{
    // call returns whatever DrvGetDevNum returns; just exercise call site
    (void)ProfAclDrvGetDevNum();
}

TEST_F(MSPROFILER_ACL_API_TEST, ProfSetConfig_AlwaysCalled)
{
    // ProfSetConfig dispatches to backing impl; basic call coverage
    (void)ProfSetConfig(static_cast<aclprofConfigType>(0), nullptr, 0);
}
