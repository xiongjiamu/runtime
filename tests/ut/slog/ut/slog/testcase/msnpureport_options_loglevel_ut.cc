/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * @file msnpureport_options_loglevel_ut.cc
 * @brief Unit tests for msnpureport log level options (-g/-m/-e) root permission check.
 *
 * Compile requirements:
 *   - Define _LOG_UT_ to expose STATIC functions (HandleLogLevelCmd, MsnSetLogLevel, etc.)
 *   - OS_TYPE=LINUX to enable the permission guard
 *   - Link: gtest, mockcpp, c_sec
 *
 * Source to compile together (in addition to this file):
 *   src/dfx/log/syslog/msnpureport/options/msnpureport_options.c
 *   src/dfx/log/syslog/msnpureport/options/msnpureport_level.c
 *   src/dfx/log/syslog/msnpureport/utils/msnpureport_utils.c
 *   src/dfx/log/syslog/msnpureport/utils/msnpureport_print.c
 *   (plus stubs for mmpa, adcore, msnpureport_config, msnpureport_report)
 */

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"

#include <unistd.h>

extern "C" {
#include "msnpureport_common.h"
#include "msnpureport_options_stub.h"

/* Expose internal functions (available when compiled with _LOG_UT_) */
int32_t HandleLogLevelCmd(int32_t opt, ArgInfo *argInfo);
int32_t MsnSetLogLevel(ArgInfo *argInfo, const char *arg, LogLevelType levelType);

/* Enum values mirrored from msnpureport_options.c (cannot include directly because it has no header) */
enum ConfigArgType_UT {
    CONFIG_ARGS_GLOBAL_LEVEL_UT = 'g',
    CONFIG_ARGS_MODULE_LEVEL_UT = 'm',
    CONFIG_ARGS_EVENT_LEVEL_UT  = 'e',
    CONFIG_ARGS_LOG_LEVEL_UT    = 9,
};
}  /* extern "C" */

/* Helper: build a minimal ArgInfo with CONFIG_SET + LOG_LEVEL sub-command ready */
static ArgInfo MakeLogLevelArgInfo()
{
    ArgInfo argInfo;
    (void)memset(&argInfo, 0, sizeof(argInfo));
    argInfo.cmdType  = CONFIG_SET;
    argInfo.subCmd   = static_cast<uint32_t>(LOG_LEVEL);
    argInfo.deviceId = 0;
    argInfo.valueLen = 0;
    argInfo.coreSwitch = -1;
    return argInfo;
}

/* ============================================================
 * Test fixture
 * ============================================================ */
class MsnpureportLogLevelPermTest : public testing::Test {
public:
    void SetUp() override {}
    void TearDown() override { GlobalMockObject::reset(); }
};

/* ============================================================
 * -g (--global) permission tests
 * ============================================================ */

/**
 * @tc.name:   GlobalLogLevel_NonRootUser_ReturnsError
 * @tc.desc:   When geteuid() != 0, setting global log level must be rejected.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd returns EN_ERROR for non-root user.
 */
TEST_F(MsnpureportLogLevelPermTest, GlobalLogLevel_NonRootUser_ReturnsError)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(1000)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_GLOBAL_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}

/**
 * @tc.name:   GlobalLogLevel_RootUser_PassesPermissionCheck
 * @tc.desc:   When geteuid() == 0, the root-permission guard is passed and the function
 *             proceeds to MsnSetLogLevel.  We stub MsnSetLogLevel to confirm it is reached.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd does NOT return EN_ERROR due to permission check.
 */
TEST_F(MsnpureportLogLevelPermTest, GlobalLogLevel_RootUser_PassesPermissionCheck)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(0)));
    /* Stub MsnSetLogLevel so we don't need real device/slog infra */
    MOCKER(MsnSetLogLevel).stubs().will(returnValue(static_cast<int32_t>(EN_OK)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_GLOBAL_LEVEL_UT), &argInfo);

    /* Permission check passed; return value comes from (stubbed) MsnSetLogLevel */
    EXPECT_EQ(EN_OK, ret);
}

/* ============================================================
 * -m (--module) permission tests
 * ============================================================ */

/**
 * @tc.name:   ModuleLogLevel_NonRootUser_ReturnsError
 * @tc.desc:   Non-root user must not be able to set module log level.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd returns EN_ERROR.
 */
TEST_F(MsnpureportLogLevelPermTest, ModuleLogLevel_NonRootUser_ReturnsError)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(500)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_MODULE_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}

/**
 * @tc.name:   ModuleLogLevel_RootUser_PassesPermissionCheck
 * @tc.desc:   Root user must pass the permission guard for module log level.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd does not fail due to permission check.
 */
TEST_F(MsnpureportLogLevelPermTest, ModuleLogLevel_RootUser_PassesPermissionCheck)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(0)));
    MOCKER(MsnSetLogLevel).stubs().will(returnValue(static_cast<int32_t>(EN_OK)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_MODULE_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_OK, ret);
}

/* ============================================================
 * -e (--event) permission tests
 * ============================================================ */

/**
 * @tc.name:   EventLogLevel_NonRootUser_ReturnsError
 * @tc.desc:   Non-root user must not be able to set event log level.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd returns EN_ERROR.
 */
TEST_F(MsnpureportLogLevelPermTest, EventLogLevel_NonRootUser_ReturnsError)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(999)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_EVENT_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}

/**
 * @tc.name:   EventLogLevel_RootUser_PassesPermissionCheck
 * @tc.desc:   Root user must pass the permission guard for event log level.
 * @tc.type:   FUNC
 * @tc.expect: HandleLogLevelCmd does not fail due to permission check.
 */
TEST_F(MsnpureportLogLevelPermTest, EventLogLevel_RootUser_PassesPermissionCheck)
{
    MOCKER(geteuid).stubs().will(returnValue(static_cast<uid_t>(0)));
    MOCKER(MsnSetLogLevel).stubs().will(returnValue(static_cast<int32_t>(EN_OK)));

    ArgInfo argInfo = MakeLogLevelArgInfo();
    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_EVENT_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_OK, ret);
}

/* ============================================================
 * Edge: calling -g/-m/-e without --set should still reject (existing behaviour)
 * ============================================================ */

/**
 * @tc.name:   GlobalLogLevel_WithoutSet_ReturnsError
 * @tc.desc:   Calling -g without a preceding --set must be rejected regardless of uid.
 * @tc.type:   FUNC
 * @tc.expect: EN_ERROR because cmdType != CONFIG_SET.
 */
TEST_F(MsnpureportLogLevelPermTest, GlobalLogLevel_WithoutSet_ReturnsError)
{
    ArgInfo argInfo = MakeLogLevelArgInfo();
    argInfo.cmdType = CONFIG_GET;   /* not CONFIG_SET */

    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_GLOBAL_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}

/**
 * @tc.name:   ModuleLogLevel_WithoutSet_ReturnsError
 * @tc.desc:   Calling -m without --set must be rejected regardless of uid.
 * @tc.type:   FUNC
 */
TEST_F(MsnpureportLogLevelPermTest, ModuleLogLevel_WithoutSet_ReturnsError)
{
    ArgInfo argInfo = MakeLogLevelArgInfo();
    argInfo.cmdType = INVALID_CMD;

    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_MODULE_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}

/**
 * @tc.name:   EventLogLevel_WithoutSet_ReturnsError
 * @tc.desc:   Calling -e without --set must be rejected regardless of uid.
 * @tc.type:   FUNC
 */
TEST_F(MsnpureportLogLevelPermTest, EventLogLevel_WithoutSet_ReturnsError)
{
    ArgInfo argInfo = MakeLogLevelArgInfo();
    argInfo.cmdType = INVALID_CMD;

    int32_t ret = HandleLogLevelCmd(static_cast<int32_t>(CONFIG_ARGS_EVENT_LEVEL_UT), &argInfo);

    EXPECT_EQ(EN_ERROR, ret);
}
