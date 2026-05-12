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
#include "transport/uploader.h"
#include "transport/transport.h"
#include "errno/error_code.h"
#include "message/message.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp;

namespace {
class StubTransport : public ITransport {
public:
    int32_t SendBuffer(CONST_VOID_PTR /*buffer*/, int32_t length) override { return length; }
    int32_t SendBuffer(SHARED_PTR_ALIA<ProfileFileChunk> /*req*/) override { return PROFILING_SUCCESS; }
    int32_t CloseSession() override { return PROFILING_SUCCESS; }
    void WriteDone() override {}
    void SetDevId(const std::string &) override {}
};
}  // namespace

class UPLOADER_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(UPLOADER_EXTRA_TEST, UploadDataNotInited)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    Uploader u(t);
    char data[16] = {0};
    EXPECT_EQ(PROFILING_FAILED, u.UploadData(data, sizeof(data)));
    EXPECT_EQ(PROFILING_FAILED, u.UploadData(nullptr, 0));
    SHARED_PTR_ALIA<ProfileFileChunk> chunk;
    EXPECT_EQ(PROFILING_FAILED, u.UploadData(chunk));
}

TEST_F(UPLOADER_EXTRA_TEST, UploadDataInited)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    Uploader u(t);
    EXPECT_EQ(PROFILING_SUCCESS, u.Init(16));

    EXPECT_EQ(PROFILING_FAILED, u.UploadData(nullptr, 0));

    char data[16] = {0};
    EXPECT_EQ(PROFILING_SUCCESS, u.UploadData(data, sizeof(data)));

    auto chunk = std::make_shared<ProfileFileChunk>();
    chunk->chunk = "x";
    chunk->chunkSize = 1;
    EXPECT_EQ(PROFILING_SUCCESS, u.UploadData(chunk));
}

TEST_F(UPLOADER_EXTRA_TEST, FlushAndStop)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    Uploader u(t);
    EXPECT_EQ(PROFILING_SUCCESS, u.Init(16));
    u.Flush();
    EXPECT_EQ(PROFILING_SUCCESS, u.Stop(true));
    EXPECT_EQ(PROFILING_SUCCESS, u.Stop(false));
}

TEST_F(UPLOADER_EXTRA_TEST, SetTransportStopped)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    Uploader u(t);
    u.SetTransportStopped();
    auto tr = u.GetTransport();
    EXPECT_NE(nullptr, tr);
}

TEST_F(UPLOADER_EXTRA_TEST, PipeTransport)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    Uploader u(t);
    EXPECT_EQ(PROFILING_FAILED, u.RegisterPipeTransportCallback(nullptr));
    EXPECT_EQ(PROFILING_FAILED, u.UnRegisterPipeTransportCallback());

    SHARED_PTR_ALIA<ITransport> pipe(new StubTransport());
    u.SetPipeTransport(pipe);
    EXPECT_EQ(PROFILING_SUCCESS, u.RegisterPipeTransportCallback(nullptr));
    EXPECT_EQ(PROFILING_SUCCESS, u.UnRegisterPipeTransportCallback());

    u.RegisterTransportGenHashIdFuncPtr(nullptr);
}

TEST_F(UPLOADER_EXTRA_TEST, UinitFlow)
{
    SHARED_PTR_ALIA<ITransport> t(new StubTransport());
    auto u = std::make_shared<Uploader>(t);
    EXPECT_EQ(PROFILING_SUCCESS, u->Init(16));
    SHARED_PTR_ALIA<ITransport> pipe(new StubTransport());
    u->SetPipeTransport(pipe);
    EXPECT_EQ(PROFILING_SUCCESS, u->Uinit());
    EXPECT_EQ(PROFILING_SUCCESS, u->Uinit());  // double uninit
}
