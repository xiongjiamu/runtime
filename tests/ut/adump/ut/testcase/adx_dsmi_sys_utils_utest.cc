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

#include "adump_dsmi.h"
#include "sys_utils.h"
#include "mmpa_api.h"
#include "runtime/dev.h"
#include "runtime/base.h"

using namespace Adx;

class ADX_DSMI_UTEST : public testing::Test {
protected:
    virtual void SetUp()
    {}
    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

class ADX_SYS_UTILS_UTEST : public testing::Test {
protected:
    virtual void SetUp()
    {}
    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(ADX_DSMI_UTEST, DrvGetDevNum_Success)
{
    MOCKER(rtGetDeviceCount)
        .stubs()
        .will(returnValue((int32_t)RT_ERROR_NONE))
        .then(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceCount).stubs().with(any(), any()).will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = 2;
        return RT_ERROR_NONE;
    }));

    uint32_t devNum = AdumpDsmi::DrvGetDevNum();
    EXPECT_GT(devNum, 0u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDevNum_FeatureNotSupport)
{
    MOCKER(rtGetDeviceCount).stubs().will(returnValue((int32_t)ACL_ERROR_RT_FEATURE_NOT_SUPPORT));

    uint32_t devNum = AdumpDsmi::DrvGetDevNum();
    EXPECT_EQ(devNum, 1u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDevNum_Error)
{
    MOCKER(rtGetDeviceCount)
        .stubs()
        .will(returnValue((int32_t)RT_ERROR_INVALID_VALUE))
        .then(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    uint32_t devNum = AdumpDsmi::DrvGetDevNum();
    EXPECT_EQ(devNum, 0u);

    MOCKER(rtGetDeviceCount).stubs().will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = -1;
        return RT_ERROR_NONE;
    }));
    devNum = AdumpDsmi::DrvGetDevNum();
    EXPECT_EQ(devNum, 0u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDevIds_Success)
{
    std::vector<uint32_t> devIds;

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceIDs)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t* devices, uint32_t len) {
            devices[0] = 0;
            devices[1] = 1;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_READY;
            return RT_ERROR_NONE;
        }));

    bool ret = AdumpDsmi::DrvGetDevIds(2, devIds);
    EXPECT_TRUE(ret);
    EXPECT_EQ(devIds.size(), 2u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDevIds_InvalidNum)
{
    std::vector<uint32_t> devIds;
    bool ret = AdumpDsmi::DrvGetDevIds(1000, devIds);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDevIds_GetIDsFailed)
{
    std::vector<uint32_t> devIds;

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    bool ret = AdumpDsmi::DrvGetDevIds(2, devIds);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceStatus_Success)
{
    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_READY;
            return RT_ERROR_NONE;
        }));

    bool ret = AdumpDsmi::DrvGetDeviceStatus(0);
    EXPECT_TRUE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceStatus_FeatureNotSupport)
{
    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)ACL_ERROR_RT_FEATURE_NOT_SUPPORT));

    bool ret = AdumpDsmi::DrvGetDeviceStatus(0);
    EXPECT_TRUE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceStatus_Error)
{
    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    bool ret = AdumpDsmi::DrvGetDeviceStatus(0);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceStatus_CommLost)
{
    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_COMMUNICATION_LOST;
            return RT_ERROR_NONE;
        }));

    bool ret = AdumpDsmi::DrvGetDeviceStatus(0);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceList_Success)
{
    MOCKER(rtGetDeviceCount).stubs().will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = 2;
        return RT_ERROR_NONE;
    }));

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceIDs)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t* devices, uint32_t len) {
            devices[0] = 0;
            devices[1] = 1;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_READY;
            return RT_ERROR_NONE;
        }));

    std::vector<uint32_t> devList = AdumpDsmi::DrvGetDeviceList();
    EXPECT_EQ(devList.size(), 2u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetDeviceList_Empty)
{
    MOCKER(rtGetDeviceCount).stubs().will(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    std::vector<uint32_t> devList = AdumpDsmi::DrvGetDeviceList();
    EXPECT_EQ(devList.size(), 1u);
    EXPECT_EQ(devList[0], 0u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformType_Success)
{
    uint32_t platformType = 0;

    MOCKER(rtGetDeviceCount).stubs().will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = 1;
        return RT_ERROR_NONE;
    }));

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceIDs)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t* devices, uint32_t len) {
            devices[0] = 0;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_READY;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceInfo).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceInfo)
        .stubs()
        .with(any(), any(), any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, int32_t moduleType, int32_t infoType, int64_t* info) {
            *info = 0x100;
            return RT_ERROR_NONE;
        }));

    bool ret = AdumpDsmi::DrvGetPlatformType(platformType);
    EXPECT_TRUE(ret);
    EXPECT_GT(platformType, 0u);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformType_FeatureNotSupport)
{
    uint32_t platformType = 0;

    MOCKER(rtGetDeviceCount).stubs().will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = 1;
        return RT_ERROR_NONE;
    }));

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceIDs)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t* devices, uint32_t len) {
            devices[0] = 0;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus)
        .stubs()
        .with(any(), any())
        .will(ignoreReturnValue().invoke([](uint32_t deviceId, rtDevStatus_t* status) {
            *status = RT_DEV_STATUS_READY;
            return RT_ERROR_NONE;
        }));

    MOCKER(rtGetDeviceInfo).stubs().will(returnValue((int32_t)ACL_ERROR_RT_FEATURE_NOT_SUPPORT));

    bool ret = AdumpDsmi::DrvGetPlatformType(platformType);
    EXPECT_TRUE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformType_Error)
{
    uint32_t platformType = 0;

    MOCKER(rtGetDeviceCount).stubs().will(ignoreReturnValue().invoke([](int32_t* count) {
        *count = 1;
        return RT_ERROR_NONE;
    }));

    MOCKER(rtGetDeviceIDs).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceStatus).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetDeviceInfo).stubs().will(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    bool ret = AdumpDsmi::DrvGetPlatformType(platformType);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformInfo_Success)
{
    uint32_t platformInfo = 0;

    MOCKER(rtGetRunMode).stubs().will(returnValue((int32_t)RT_ERROR_NONE));

    MOCKER(rtGetRunMode).stubs().with(any()).will(ignoreReturnValue().invoke([](rtRunMode* mode) {
        *mode = RT_RUN_MODE_SOC;
        return RT_ERROR_NONE;
    }));

    bool ret = AdumpDsmi::DrvGetPlatformInfo(platformInfo);
    EXPECT_TRUE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformInfo_FeatureNotSupport)
{
    uint32_t platformInfo = 0;

    MOCKER(rtGetRunMode).stubs().will(returnValue((int32_t)ACL_ERROR_RT_FEATURE_NOT_SUPPORT));

    bool ret = AdumpDsmi::DrvGetPlatformInfo(platformInfo);
    EXPECT_TRUE(ret);
}

TEST_F(ADX_DSMI_UTEST, DrvGetPlatformInfo_Error)
{
    uint32_t platformInfo = 0;

    MOCKER(rtGetRunMode).stubs().will(returnValue((int32_t)RT_ERROR_INVALID_VALUE));

    bool ret = AdumpDsmi::DrvGetPlatformInfo(platformInfo);
    EXPECT_FALSE(ret);
}

TEST_F(ADX_SYS_UTILS_UTEST, GetCurrentWorkDir_Success)
{
    MOCKER(mmGetCwd).stubs().will(returnValue(EN_OK));

    std::string cwd = SysUtils::GetCurrentWorkDir();
    EXPECT_FALSE(cwd.empty());
}

TEST_F(ADX_SYS_UTILS_UTEST, GetCurrentWorkDir_Failed)
{
    MOCKER(mmGetCwd).stubs().will(returnValue(EN_ERROR));

    std::string cwd = SysUtils::GetCurrentWorkDir();
    EXPECT_TRUE(cwd.empty());
}

TEST_F(ADX_SYS_UTILS_UTEST, HandleEnv_NullPtr)
{
    std::string result = SysUtils::HandleEnv(nullptr);
    EXPECT_TRUE(result.empty());
}

TEST_F(ADX_SYS_UTILS_UTEST, HandleEnv_Success)
{
    const char* testEnv = "test_value";
    std::string result = SysUtils::HandleEnv(testEnv);
    EXPECT_EQ(result, "test_value");
}

TEST_F(ADX_SYS_UTILS_UTEST, GetTimestamp_Success)
{
    MOCKER(mmGetTimeOfDay).stubs().will(returnValue(0));

    MOCKER(mmGetTimeOfDay).stubs().with(any(), any()).will(ignoreReturnValue().invoke([](mmTimeval* tv, void*) {
        tv->tv_sec = 1000;
        tv->tv_usec = 500000;
        return 0;
    }));

    uint64_t timestamp = SysUtils::GetTimestamp();
    EXPECT_GT(timestamp, 0u);
}

TEST_F(ADX_SYS_UTILS_UTEST, GetTimestamp_Failed)
{
    MOCKER(mmGetTimeOfDay).stubs().will(returnValue(-1));

    uint64_t timestamp = SysUtils::GetTimestamp();
    EXPECT_EQ(timestamp, 0u);
}

TEST_F(ADX_SYS_UTILS_UTEST, GetCurrentTime_Success)
{
    std::string time = SysUtils::GetCurrentTime();
    EXPECT_FALSE(time.empty());
}

TEST_F(ADX_SYS_UTILS_UTEST, GetCurrentTimeWithMillisecond_Success)
{
    std::string time = SysUtils::GetCurrentTimeWithMillisecond();
    EXPECT_FALSE(time.empty());
    EXPECT_EQ(time.length(), 17u);
}

TEST_F(ADX_SYS_UTILS_UTEST, GetPid_Success)
{
    MOCKER(mmGetPid).stubs().will(returnValue(12345));

    std::string pid = SysUtils::GetPid();
    EXPECT_EQ(pid, "12345");
}

TEST_F(ADX_SYS_UTILS_UTEST, GetPid_Failed)
{
    MOCKER(mmGetPid).stubs().will(returnValue(EN_ERROR));

    std::string pid = SysUtils::GetPid();
    EXPECT_TRUE(pid.empty());
}
