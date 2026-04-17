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
#include <fstream>
#include <functional>
#include <thread>
#include "mockcpp/mockcpp.hpp"
#include "operator_preliminary.h"
#include "dump_setting.h"

using namespace Adx;

class OperatorPreliminaryPlatformUtest : public testing::Test {
protected:
    virtual void SetUp() {}
    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSize)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    EXPECT_EQ(opIniter.CalcStackSize(), 0);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_DC_TYPE);
    EXPECT_EQ(opIniter.CalcStackSize(), 2 * 32 * 1024);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V2);
    EXPECT_EQ(opIniter.CalcStackSize(), 75 * 32 * 1024);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V4);
    EXPECT_EQ(opIniter.CalcStackSize(), 108 * 32 * 1024);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V3);
    EXPECT_EQ(opIniter.CalcStackSize(), 0);
}

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSizeCloudV4)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V4);
    uint64_t expectedSize = 108 * 32 * 1024;
    EXPECT_EQ(opIniter.CalcStackSize(), expectedSize);
}

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSizeDCType)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_DC_TYPE);
    uint64_t expectedSize = 2 * 32 * 1024;
    EXPECT_EQ(opIniter.CalcStackSize(), expectedSize);
}

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSizeCloudV2)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V2);
    uint64_t expectedSize = 75 * 32 * 1024;
    EXPECT_EQ(opIniter.CalcStackSize(), expectedSize);
}

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSizeInvalidPlatform)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    opIniter.setting_.platformType_ = static_cast<uint32_t>(255);
    EXPECT_EQ(opIniter.CalcStackSize(), 0);
}

TEST_F(OperatorPreliminaryPlatformUtest, Test_CalcStackSizeAllPlatforms)
{
    DumpSetting dumpSetting = DumpSetting();
    OperatorPreliminary opIniter = OperatorPreliminary(dumpSetting, 0);
    
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_DC_TYPE);
    EXPECT_EQ(opIniter.CalcStackSize(), 2 * 32 * 1024);
    
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V2);
    EXPECT_EQ(opIniter.CalcStackSize(), 75 * 32 * 1024);
    
    opIniter.setting_.platformType_ = static_cast<uint32_t>(PlatformType::CHIP_CLOUD_V4);
    EXPECT_EQ(opIniter.CalcStackSize(), 108 * 32 * 1024);
}