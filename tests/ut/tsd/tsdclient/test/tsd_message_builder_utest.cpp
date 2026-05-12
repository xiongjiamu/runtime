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

#define private public
#define protected public
#include "inc/process_mode_manager.h"
#undef private
#undef protected

using namespace tsd;

namespace {
constexpr uint32_t TEST_DEVICE_ID = 0U;
constexpr uint64_t TEST_PROCESS_OPEN_MAX_ENV_CNT = 128UL;
}

class TsdMessageBuilderTest : public testing::Test {};

TEST_F(TsdMessageBuilderTest, BuildOpenMsgSuccess)
{
    ProcessModeManager processModeManager(TEST_DEVICE_ID, 0U);
    processModeManager.rankSize_ = 2U;
    processModeManager.isStartedHccp_ = false;
    processModeManager.logLevel_ = "101";
    processModeManager.ccecpuLogLevel_ = "1";
    processModeManager.aicpuLogLevel_ = "2";
    processModeManager.procSign_.tgid = 1234U;
    processModeManager.packageHostCheckCode_[static_cast<uint32_t>(TsdLoadPackageType::TSD_PKG_TYPE_AICPU_KERNEL)] = 1U;
    processModeManager.packageHostCheckCode_[static_cast<uint32_t>(TsdLoadPackageType::TSD_PKG_TYPE_AICPU_EXTEND_KERNEL)] = 2U;
    processModeManager.packageHostCheckCode_[static_cast<uint32_t>(TsdLoadPackageType::TSD_PKG_TYPE_ASCENDCPP)] = 3U;

    TsdStartStatusInfo startInfo {true, true, false};
    HDCMessage msg;
    const auto ret = TsdMessageBuilder::BuildOpenMsg(msg, processModeManager.BuildMessageContext(), startInfo);

    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(msg.type(), HDCMessage::TSD_START_PROC_MSG);
    EXPECT_EQ(msg.device_id(), TEST_DEVICE_ID);
    EXPECT_EQ(msg.real_device_id(), TEST_DEVICE_ID);
    EXPECT_EQ(msg.rank_size(), 2U);
    EXPECT_EQ(msg.start_hccp(), true);
    EXPECT_EQ(msg.start_cp(), true);
    EXPECT_EQ(msg.proc_sign_pid().proc_pid(), 1234U);
    EXPECT_EQ(msg.check_code(), 1U);
    EXPECT_EQ(msg.extendpkg_check_code(), 2U);
    EXPECT_EQ(msg.ascendcpppkg_check_code(), 3U);
}

TEST_F(TsdMessageBuilderTest, BuildQsOpenMsgSuccess)
{
    ProcessModeManager processModeManager(TEST_DEVICE_ID, 0U);
    processModeManager.rankSize_ = 1U;
    processModeManager.qsInitGrpName_ = "group0";
    processModeManager.schedPolicy_ = 9U;
    processModeManager.procSign_.tgid = 1234U;

    TsdStartStatusInfo startInfo {false, false, true};
    HDCMessage msg;
    auto ctx = processModeManager.BuildMessageContext();
    ctx.ascendInstallPath = "/usr/local/Ascend/latest";
    const auto ret = TsdMessageBuilder::BuildQsOpenMsg(msg, ctx, startInfo);

    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(msg.type(), HDCMessage::TSD_START_QS_MSG);
    EXPECT_EQ(msg.qs_init_group_name().qs_init_group_name(), "group0");
    EXPECT_EQ(msg.sched_policy(), 9U);
    EXPECT_EQ(msg.ascend_install_path(), "/usr/local/Ascend/latest");
}

TEST_F(TsdMessageBuilderTest, BuildSubProcOpenMsgRejectInvalidEnvCount)
{
    ProcessModeManager processModeManager(TEST_DEVICE_ID, 0U);
    HDCMessage msg;
    ProcOpenArgs procArgs {};
    procArgs.envCnt = TEST_PROCESS_OPEN_MAX_ENV_CNT + 1UL;

    const auto ret = TsdMessageBuilder::BuildSubProcOpenMsg(msg, processModeManager.BuildMessageContext(), &procArgs);

    EXPECT_EQ(ret, TSD_INTERNAL_ERROR);
}
