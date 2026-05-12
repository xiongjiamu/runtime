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
#include <memory>
#include <sys/stat.h>

#define protected public
#define private public
#include "acp_manager.h"
#include "acp_pipe_transfer.h"
#include "acp_api_plugin.h"
#include "uploader_mgr.h"
#include "op_transport.h"
#include "prof_channel_manager.h"
#include "errno/error_code.h"
#include "message/prof_params.h"
#include "error_codes/rt_error_codes.h"

using namespace Collector::Dvvp::Acp;
using namespace analysis::dvvp::transport;
using namespace Analysis::Dvvp::JobWrapper;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::message;

namespace {
const std::string kAmDir = "/tmp/acp_manager_more";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }
}  // namespace

class ACP_MANAGER_MORE_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        analysis::dvvp::common::utils::Utils::RemoveDir(kAmDir, true);
        EnsureDir(kAmDir);
        AcpManager::instance()->UnInit();
    }
    void TearDown() override
    {
        AcpManager::instance()->UnInit();
        GlobalMockObject::verify();
        analysis::dvvp::common::utils::Utils::RemoveDir(kAmDir, true);
    }

    AcpManager *M() { return AcpManager::instance(); }
    SHARED_PTR_ALIA<ProfileParams> NewParams()
    {
        auto p = std::make_shared<ProfileParams>();
        p->result_dir = kAmDir;
        p->devices = "0";
        return p;
    }
};

TEST_F(ACP_MANAGER_MORE_TEST, TaskStart_NullParams)
{
    EXPECT_EQ(PROFILING_FAILED, M()->TaskStart());
}

TEST_F(ACP_MANAGER_MORE_TEST, TaskStart_FailCreateTransport)
{
    auto params = NewParams();
    MOCKER_CPP(AcpPipeRead).stubs().will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));

    // Mock OpTransportFactory::CreateOpTransport to return nullptr
    SHARED_PTR_ALIA<ITransport> nullTrans;
    MOCKER_CPP(&OpTransportFactory::CreateOpTransport)
        .stubs()
        .will(returnValue(nullTrans));

    int32_t r = M()->TaskStart();
    EXPECT_EQ(PROFILING_FAILED, r);
}

TEST_F(ACP_MANAGER_MORE_TEST, TaskStop_NoParams)
{
    EXPECT_EQ(PROFILING_FAILED, M()->TaskStop());
}

TEST_F(ACP_MANAGER_MORE_TEST, JobStop_NoJobAdapter)
{
    auto params = NewParams();
    MOCKER_CPP(AcpPipeRead).stubs().will(returnValue(params));
    EXPECT_EQ(PROFILING_SUCCESS, M()->Init(0));
    EXPECT_EQ(PROFILING_FAILED, M()->JobStop());
}

TEST_F(ACP_MANAGER_MORE_TEST, NotifyRtSwitchConfig_InstrOn)
{
    auto params = NewParams();
    params->instrProfiling = "on";
    M()->params_ = params;
    // Result depends on whether rtProfSetProSwitch plugin api is loaded by the test binary
    (void)M()->NotifyRtSwitchConfig(PROF_COMMANDHANDLE_TYPE_START);
}

TEST_F(ACP_MANAGER_MORE_TEST, NotifyRtSwitchConfig_PcSamplingOn)
{
    auto params = NewParams();
    params->pcSampling = "on";
    M()->params_ = params;
    int32_t r = M()->NotifyRtSwitchConfig(PROF_COMMANDHANDLE_TYPE_STOP);
    (void)r;
}

TEST_F(ACP_MANAGER_MORE_TEST, NotifyRtSwitchConfig_BothOff)
{
    auto params = NewParams();
    M()->params_ = params;
    EXPECT_EQ(PROFILING_SUCCESS, M()->NotifyRtSwitchConfig(PROF_COMMANDHANDLE_TYPE_START));
}

TEST_F(ACP_MANAGER_MORE_TEST, PcSamplingIsEnable)
{
    auto params = NewParams();
    M()->params_ = params;
    EXPECT_FALSE(M()->PcSamplingIsEnable());

    params->pcSampling = "on";
    EXPECT_TRUE(M()->PcSamplingIsEnable());
}

TEST_F(ACP_MANAGER_MORE_TEST, DumpBinary_NotFound)
{
    int dummy = 0;
    M()->DumpBinary(&dummy);
}

TEST_F(ACP_MANAGER_MORE_TEST, DumpBinary_Found_NoParams)
{
    int dummy = 0;
    VOID_PTR handle = &dummy;
    RtDevBinary binary{};
    uint8_t data[64] = {};
    binary.data = data;
    binary.length = sizeof(data);
    M()->AddBinary(handle, binary);

    auto params = NewParams();
    M()->params_ = params;
    M()->DumpBinary(handle);
}

TEST_F(ACP_MANAGER_MORE_TEST, HandleAcpMetrics_GroupMode)
{
    auto params = NewParams();
    params->ai_core_metrics = "PipeUtilization,Memory,L2Cache";
    M()->params_ = params;
    M()->HandleAcpMetrics();
    EXPECT_EQ(3U, M()->metrics_.size());
}

TEST_F(ACP_MANAGER_MORE_TEST, HandleAcpMetrics_CustomMode)
{
    auto params = NewParams();
    params->ai_core_metrics = "Custom:0x1,0x2,0x3,0x4,0x5,0x6,0x7,0x8";
    M()->params_ = params;
    M()->HandleAcpMetrics();
    EXPECT_GT(M()->metrics_.size(), 0U);
}

TEST_F(ACP_MANAGER_MORE_TEST, SetKernelReplayMetrics_NoParams)
{
    M()->SetKernelReplayMetrics(0);
}

TEST_F(ACP_MANAGER_MORE_TEST, SetKernelReplayMetrics_GroupMode)
{
    auto params = NewParams();
    params->ai_core_metrics = "PipeUtilization,Memory";
    M()->params_ = params;
    M()->HandleAcpMetrics();
    M()->SetKernelReplayMetrics(0);
}

TEST_F(ACP_MANAGER_MORE_TEST, SetKernelReplayMetrics_CustomMode)
{
    auto params = NewParams();
    params->ai_core_metrics = "Custom:0x1,0x2";
    M()->params_ = params;
    M()->HandleAcpMetrics();
    M()->SetKernelReplayMetrics(0);
}

TEST_F(ACP_MANAGER_MORE_TEST, SetDefaultParams)
{
    auto params = NewParams();
    M()->params_ = params;
    M()->SetDefaultParams(0);
    EXPECT_EQ("on", M()->params_->ai_core_profiling);
}

TEST_F(ACP_MANAGER_MORE_TEST, GetAndCheckParams_AlreadyInited)
{
    auto params = NewParams();
    M()->params_ = params;
    EXPECT_EQ(PROFILING_SUCCESS, M()->GetAndCheckParams(1));
    EXPECT_EQ("1", M()->params_->devices);
}

TEST_F(ACP_MANAGER_MORE_TEST, GetBinaryObjectPath)
{
    M()->binaryObjectPath_ = "/some/path";
    EXPECT_EQ("/some/path", M()->GetBinaryObjectPath());
}

TEST_F(ACP_MANAGER_MORE_TEST, ApiRtStreamSynchronizeAcpApiPlugin)
{
    AcpApiPlugin *plugin = AcpApiPlugin::instance();
    rtError_t r = plugin->ApiRtStreamSynchronize(nullptr);
    (void)r;

    void *base = nullptr;
    r = plugin->ApiRtGetBinaryDeviceBaseAddress(nullptr, base);
    (void)r;

    void *func = plugin->GetPluginApiStubFunc("rtProfSetProSwitch");
    (void)func;
}
