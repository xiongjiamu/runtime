/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, either express or implied,
 * including BUT not limited to non-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include <vector>
#include "common/adump_dsmi.h"

using namespace Adx;

class CommonAdumpDsmiUtest : public testing::Test {
protected:
    virtual void SetUp()
    {}
    virtual void TearDown()
    {}
};

TEST_F(CommonAdumpDsmiUtest, Test_DrvGetDevNum_Success)
{
    std::vector<uint32_t> devList = AdumpDsmi::DrvGetDeviceList();
    EXPECT_FALSE(devList.empty());
}
