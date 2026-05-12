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
#include <string>
#include <vector>

#define protected public
#define private public
#include "ai_drv_dev_api.h"
#include "errno/error_code.h"

using namespace analysis::dvvp::driver;
using namespace analysis::dvvp::common::error;

class AI_DRV_DEV_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetDevNum)
{
    int32_t r = DrvGetDevNum();
    (void)r;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetDevIds)
{
    std::vector<int32_t> ids;
    EXPECT_EQ(PROFILING_FAILED, DrvGetDevIds(0, ids));
    EXPECT_EQ(PROFILING_FAILED, DrvGetDevIds(-1, ids));
    EXPECT_EQ(PROFILING_FAILED, DrvGetDevIds(99999, ids));

    int32_t r = DrvGetDevIds(1, ids);
    (void)r;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetPlatformInfo)
{
    uint32_t info = 0;
    int32_t r = DrvGetPlatformInfo(info);
    (void)r;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetEnvType)
{
    int64_t env = 0;
    int32_t r = DrvGetEnvType(0, env);
    (void)r;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetCpuFamilyInfo)
{
    int64_t v = 0;
    (void)DrvGetCtrlCpuId(0, v);
    (void)DrvGetCtrlCpuCoreNum(0, v);
    (void)DrvGetCtrlCpuEndianLittle(0, v);
    (void)DrvGetAiCpuCoreNum(0, v);
    (void)DrvGetAiCpuCoreId(0, v);
    (void)DrvGetAiCpuOccupyBitmap(0, v);
    (void)DrvGetTsCpuCoreNum(0, v);
    (void)DrvGetAiCoreId(0, v);
    (void)DrvGetAiCoreNum(0, v);
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetDeviceTime)
{
    uint64_t startMono = 0;
    uint64_t cntvct = 0;
    int32_t r = DrvGetDeviceTime(0, startMono, cntvct);
    (void)r;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetDevIdsStr)
{
    std::string s = DrvGetDevIdsStr();
    (void)s;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvCheckIfHelperHost)
{
    bool b = DrvCheckIfHelperHost();
    (void)b;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetHostAndDeviceFreq)
{
    std::string freq;
    bool b = DrvGetHostFreq(freq);
    (void)b;

    std::string df;
    b = DrvGetDeviceFreq(0, df);
    (void)b;
}

TEST_F(AI_DRV_DEV_EXTRA_TEST, DrvGetDeviceStatus)
{
    bool b = DrvGetDeviceStatus(0);
    (void)b;
}
