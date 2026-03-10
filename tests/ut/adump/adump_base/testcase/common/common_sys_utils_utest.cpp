/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "common/sys_utils.h"
#include "securec.h"

using namespace Adx;

class CommonSysUtilsUtest : public testing::Test {
protected:
    virtual void SetUp()
    {}
    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(CommonSysUtilsUtest, Test_GetCurrentTimeWithMillisecond_NullLocalTime)
{
    struct tm* time = nullptr;
    MOCKER(localtime_r).stubs().will(returnValue(time));
    std::string timestamp = SysUtils::GetCurrentTimeWithMillisecond();
    EXPECT_EQ(DEFAULT_MILLISECOND_TIME, timestamp);
}

TEST_F(CommonSysUtilsUtest, Test_GetCurrentTimeWithMillisecond_Success)
{
    std::string timestamp = SysUtils::GetCurrentTimeWithMillisecond();
    EXPECT_FALSE(timestamp.empty());
    EXPECT_EQ(timestamp.length(), 17U);
}

TEST_F(CommonSysUtilsUtest, Test_GetCurrentWorkDir_Success)
{
    std::string workDir = SysUtils::GetCurrentWorkDir();
    EXPECT_FALSE(workDir.empty());
}

TEST_F(CommonSysUtilsUtest, Test_HandleEnv_NullPtr)
{
    std::string result = SysUtils::HandleEnv(nullptr);
    EXPECT_TRUE(result.empty());
}

TEST_F(CommonSysUtilsUtest, Test_HandleEnv_EmptyString)
{
    std::string result = SysUtils::HandleEnv("");
    EXPECT_TRUE(result.empty());
}

TEST_F(CommonSysUtilsUtest, Test_HandleEnv_ValidString)
{
    std::string result = SysUtils::HandleEnv("test_value");
    EXPECT_EQ(result, "test_value");
}

TEST_F(CommonSysUtilsUtest, Test_HandleEnv_LongString)
{
    std::string longStr(MMPA_MAX_PATH + 10, 'a');
    std::string result = SysUtils::HandleEnv(longStr.c_str());
    EXPECT_TRUE(result.empty());
}

TEST_F(CommonSysUtilsUtest, Test_GetTimestamp_Success)
{
    uint64_t timestamp1 = SysUtils::GetTimestamp();
    uint64_t timestamp2 = SysUtils::GetTimestamp();
    EXPECT_GT(timestamp1, 0UL);
    EXPECT_GE(timestamp2, timestamp1);
}

TEST_F(CommonSysUtilsUtest, Test_GetCurrentTime_Success)
{
    std::string time = SysUtils::GetCurrentTime();
    EXPECT_FALSE(time.empty());
    EXPECT_EQ(time.length(), 14U);
}

TEST_F(CommonSysUtilsUtest, Test_GetCurrentTime_NullLocalTime)
{
    std::tm* nullTime = nullptr;
    MOCKER(std::localtime).stubs().will(returnValue(nullTime));
    std::string time = SysUtils::GetCurrentTime();
    EXPECT_TRUE(time.empty());
}

TEST_F(CommonSysUtilsUtest, Test_GetPid_Success)
{
    std::string pid = SysUtils::GetPid();
    EXPECT_FALSE(pid.empty());
    EXPECT_EQ(pid, "12345");
}