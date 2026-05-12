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
#include <unistd.h>

#define protected public
#define private public
#include "acp_pipe_transfer.h"
#include "message/prof_params.h"
#include "errno/error_code.h"

using namespace Collector::Dvvp::Acp;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

class ACP_PIPE_TRANSFER_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(ACP_PIPE_TRANSFER_TEST, AcpPipeRead_NoEnv)
{
    unsetenv("ACP_PIPE_FD");
    auto p = AcpPipeRead();
    EXPECT_EQ(nullptr, p);
}

TEST_F(ACP_PIPE_TRANSFER_TEST, AcpPipeRead_BadFd)
{
    setenv("ACP_PIPE_FD", "abc", 1);
    auto p = AcpPipeRead();
    EXPECT_EQ(nullptr, p);
    unsetenv("ACP_PIPE_FD");
}

TEST_F(ACP_PIPE_TRANSFER_TEST, AcpPipeRead_InvalidPipe)
{
    setenv("ACP_PIPE_FD", "-1", 1);
    auto p = AcpPipeRead();
    EXPECT_EQ(nullptr, p);
    unsetenv("ACP_PIPE_FD");
}

TEST_F(ACP_PIPE_TRANSFER_TEST, AcpPipeWrite_Read_Roundtrip)
{
    auto params = std::make_shared<ProfileParams>();
    params->ai_core_metrics = "PipeUtilization";
    params->result_dir = "/tmp/test";
    params->aicScale = "all";
    params->instrProfiling = "off";
    params->pcSampling = "off";
    int32_t fdPipe = -1;
    int32_t r = AcpPipeWrite(params, fdPipe);
    EXPECT_EQ(PROFILING_SUCCESS, r);
    EXPECT_NE(-1, fdPipe);

    setenv("ACP_PIPE_FD", std::to_string(fdPipe).c_str(), 1);
    auto params2 = AcpPipeRead();
    EXPECT_NE(nullptr, params2);
    EXPECT_EQ("PipeUtilization", params2->ai_core_metrics);
    unsetenv("ACP_PIPE_FD");
}
