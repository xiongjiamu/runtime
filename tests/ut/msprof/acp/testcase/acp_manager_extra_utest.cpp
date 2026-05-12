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
#include <vector>

#define protected public
#define private public
#include "acp_manager.h"
#include "acp_pipe_transfer.h"
#include "errno/error_code.h"
#include "message/prof_params.h"
#include "error_codes/rt_error_codes.h"

using namespace Collector::Dvvp::Acp;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

namespace {
rtError_t FakeMalloc(void **devPtr, uint64_t size, rtMemType_t /*type*/, const uint16_t /*moduleId*/)
{
    static uint8_t backing[1024];
    *devPtr = backing;
    (void)size;
    return ACL_RT_SUCCESS;
}
rtError_t FakeFree(void * /*devPtr*/)
{
    return ACL_RT_SUCCESS;
}
rtError_t FakeMemcpyAsync(void * /*dst*/, uint64_t /*destMax*/, const void * /*src*/, uint64_t /*cnt*/,
    rtMemcpyKind_t /*kind*/, rtStream_t /*stream*/)
{
    return ACL_RT_SUCCESS;
}
}  // namespace

class ACP_MANAGER_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        AcpManager::instance()->UnInit();
        AcpManager::instance()->rtMallocFunc_ = nullptr;
        AcpManager::instance()->rtFreeFunc_ = nullptr;
        AcpManager::instance()->rtMemcpyAsyncFunc_ = nullptr;
        AcpManager::instance()->blockDim_ = 0;
        AcpManager::instance()->binaryHandle_ = nullptr;
    }
    void TearDown() override
    {
        AcpManager::instance()->UnInit();
        GlobalMockObject::verify();
    }

    AcpManager *M() { return AcpManager::instance(); }
};

TEST_F(ACP_MANAGER_EXTRA_TEST, InitInvalidDevId)
{
    EXPECT_EQ(PROFILING_FAILED, M()->Init(-1));
    EXPECT_EQ(PROFILING_FAILED, M()->Init(99));
}

TEST_F(ACP_MANAGER_EXTRA_TEST, InitWithMockedPipeRead)
{
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/acp_test";
    params->ai_core_metrics = "PipeUtilization";
    MOCKER_CPP(AcpPipeRead)
        .stubs()
        .will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));

    // Second init should use cached params
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(1));
}

TEST_F(ACP_MANAGER_EXTRA_TEST, InitWithNullPipeRead)
{
    SHARED_PTR_ALIA<ProfileParams> nullParams;
    MOCKER_CPP(AcpPipeRead)
        .stubs()
        .will(returnValue(nullParams));
    EXPECT_EQ(PROFILING_FAILED, M()->Init(0));
}

TEST_F(ACP_MANAGER_EXTRA_TEST, HandleAcpMetricsCustom)
{
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/acp_test";
    params->ai_core_metrics = "Custom:0x1,0x2,0x3,0x4,0x5";
    MOCKER_CPP(AcpPipeRead)
        .stubs()
        .will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));
    EXPECT_GT(M()->GetKernelReplayTime(), 0U);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, HandleAcpMetricsGroup)
{
    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/acp_test";
    params->ai_core_metrics = "PipeUtilization,Memory";
    MOCKER_CPP(AcpPipeRead)
        .stubs()
        .will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));
    EXPECT_EQ(2U, M()->GetKernelReplayTime());
}

TEST_F(ACP_MANAGER_EXTRA_TEST, SetTaskBlockDim)
{
    M()->SetTaskBlockDim(64);
    EXPECT_EQ(64U, M()->blockDim_);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, BinaryManagement)
{
    int dummy = 1;
    VOID_PTR handle = &dummy;
    RtDevBinary binary{};
    binary.magic = 0x1234;
    binary.version = 1;
    uint8_t data[64] = {};
    binary.data = data;
    binary.length = sizeof(data);

    M()->AddBinary(handle, binary);

    // duplicate add (update)
    M()->AddBinary(handle, binary);

    // invalid binary
    RtDevBinary bad{};
    bad.data = nullptr;
    bad.length = 0;
    M()->AddBinary(handle, bad);
    M()->AddBinary(nullptr, binary);

    int dummy2 = 2;
    VOID_PTR addr = &dummy2;
    M()->AddBinaryBaseAddr(handle, addr);

    M()->AddBinaryBaseAddr(nullptr, addr);

    M()->SaveBinaryHandle(handle);
    EXPECT_EQ(handle, M()->GetBinaryHandle());

    M()->SaveBinaryHandle(handle);

    VOID_PTR nullHandle = nullptr;
    M()->SaveBinaryHandle(nullHandle);

    M()->RemoveBinary(handle);
    M()->RemoveBinary(nullptr);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, KernelReplayMetricsBound)
{
    M()->SetKernelReplayMetrics(0);  // params_ is null

    auto params = std::make_shared<ProfileParams>();
    params->result_dir = "/tmp/acp_test";
    params->ai_core_metrics = "PipeUtilization";
    MOCKER_CPP(AcpPipeRead)
        .stubs()
        .will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));

    M()->SetKernelReplayMetrics(99);  // out of bounds
}

TEST_F(ACP_MANAGER_EXTRA_TEST, RegisterRtFuncs)
{
    M()->RegisterRtMallocFunc(FakeMalloc, FakeFree);
    EXPECT_NE(nullptr, M()->rtMallocFunc_);
    EXPECT_NE(nullptr, M()->rtFreeFunc_);

    // duplicate register no-op
    M()->RegisterRtMallocFunc(nullptr, nullptr);
    EXPECT_NE(nullptr, M()->rtMallocFunc_);

    M()->RegisterRtMemcpyFunc(FakeMemcpyAsync);
    EXPECT_NE(nullptr, M()->rtMemcpyAsyncFunc_);

    M()->RegisterRtMemcpyFunc(nullptr);
    EXPECT_NE(nullptr, M()->rtMemcpyAsyncFunc_);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, SaveRtMallocAttr)
{
    AcpBackupAttr attr{nullptr, 0, 0, 0};
    M()->SaveRtMallocAttr(attr);  // null addr ignored

    int dummy = 0;
    attr.addr = &dummy;
    attr.size = 100;
    attr.type = 0;
    attr.moduleId = 1;
    M()->SaveRtMallocAttr(attr);
    EXPECT_EQ(1U, M()->mallocVec_.size());
}

TEST_F(ACP_MANAGER_EXTRA_TEST, ReleaseRtMallocAddr)
{
    int dummy = 0;
    AcpBackupAttr attr{&dummy, 100, 0, 1};
    M()->SaveRtMallocAttr(attr);

    M()->ReleaseRtMallocAddr(&dummy);
    EXPECT_EQ(nullptr, M()->mallocVec_[0].addr);

    M()->ReleaseRtMallocAddr(nullptr);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, MallocMemoryWithoutRegisteredFuncs)
{
    int dummy = 0;
    M()->SaveMallocMemory(&dummy);  // funcs null, no-op
    M()->ResetMallocMemory(&dummy);  // no-op
    M()->ClearMallocMemory();         // no-op
}

TEST_F(ACP_MANAGER_EXTRA_TEST, MallocMemoryRegistered)
{
    M()->RegisterRtMallocFunc(FakeMalloc, FakeFree);
    M()->RegisterRtMemcpyFunc(FakeMemcpyAsync);

    int dummy = 0;
    AcpBackupAttr attr{&dummy, 64, 0, 1};
    M()->SaveRtMallocAttr(attr);

    AcpBackupAttr nullAttr{nullptr, 0, 0, 0};
    M()->mallocVec_.push_back(nullAttr);

    int stm = 0;
    M()->SaveMallocMemory(&stm);
    EXPECT_GE(M()->memoryVec_.size(), 1U);

    M()->ResetMallocMemory(&stm);

    M()->ClearMallocMemory();
}

TEST_F(ACP_MANAGER_EXTRA_TEST, ResetMallocMemory_SizeMismatch)
{
    M()->RegisterRtMallocFunc(FakeMalloc, FakeFree);
    M()->RegisterRtMemcpyFunc(FakeMemcpyAsync);

    int dummy = 0;
    AcpBackupAttr attr{&dummy, 64, 0, 1};
    M()->mallocVec_.push_back(attr);
    // mallocVec_ size != memoryVec_ size -> early return path

    int stm = 0;
    M()->ResetMallocMemory(&stm);
}

TEST_F(ACP_MANAGER_EXTRA_TEST, UnInitWithRegisteredFuncs)
{
    M()->RegisterRtMallocFunc(FakeMalloc, FakeFree);
    M()->RegisterRtMemcpyFunc(FakeMemcpyAsync);

    int dummy = 0;
    AcpBackupAttr attr{&dummy, 64, 0, 1};
    M()->SaveRtMallocAttr(attr);

    M()->UnInit();
    EXPECT_TRUE(M()->mallocVec_.empty());
}

TEST_F(ACP_MANAGER_EXTRA_TEST, TaskStopWithoutParams)
{
    EXPECT_EQ(PROFILING_FAILED, M()->TaskStop());
}

TEST_F(ACP_MANAGER_EXTRA_TEST, TaskStartWithoutParams)
{
    EXPECT_EQ(PROFILING_FAILED, M()->TaskStart());
}

TEST_F(ACP_MANAGER_EXTRA_TEST, BinaryObjectPath_Empty)
{
    M()->binaryObjectPath_ = "";
    EXPECT_EQ("", M()->GetBinaryObjectPath());
}
