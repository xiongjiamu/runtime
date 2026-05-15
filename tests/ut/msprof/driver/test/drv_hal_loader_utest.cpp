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
#include "drv_hal_loader.h"
#include "ai_drv_dev_api.h"
#include "errno/error_code.h"

using namespace analysis::dvvp::driver;
using namespace analysis::dvvp::common::error;

class DRV_HAL_LOADER_TEST : public testing::Test {
protected:
    virtual void SetUp() {}
    virtual void TearDown() { GlobalMockObject::verify(); }
};

// Verify HAL is loaded (mmDlopen returns non-null for libascend_hal.so in drv_stub.cpp)
TEST_F(DRV_HAL_LOADER_TEST, IsLoadedAfterInit)
{
    EXPECT_TRUE(DrvHalLoader::instance()->IsLoaded());
}

// Verify function pointers are non-null after successful load
TEST_F(DRV_HAL_LOADER_TEST, FunctionPointersLoadedWhenHalAvailable)
{
    ASSERT_TRUE(DrvHalLoader::instance()->IsLoaded());
    // When HAL is available, DrvGetDevNum should call through to the stub
    uint32_t numDev = 0;
    MOCKER(drvGetDevNum)
        .stubs()
        .with(outBoundP(&numDev))
        .will(returnValue(DRV_ERROR_NONE));
    drvError_t ret = DrvHalLoader::instance()->DrvGetDevNum(&numDev);
    EXPECT_EQ(DRV_ERROR_NONE, ret);
}

// Verify HalGetDeviceInfo routes through loader and MOCKER intercepts it
TEST_F(DRV_HAL_LOADER_TEST, HalGetDeviceInfoRoutedThroughLoader)
{
    int64_t value = 0;
    int64_t expected = 0x12;
    MOCKER(halGetDeviceInfo)
        .stubs()
        .with(any(), any(), any(), outBoundP(&expected))
        .will(returnValue(DRV_ERROR_NONE));
    drvError_t ret = DrvHalLoader::instance()->HalGetDeviceInfo(0,
        static_cast<int32_t>(MODULE_TYPE_SYSTEM), static_cast<int32_t>(INFO_TYPE_VERSION), &value);
    EXPECT_EQ(DRV_ERROR_NONE, ret);
    EXPECT_EQ(expected, value);
}

// Verify DrvCheckIfHelperHost returns false when HAL returns MSPROF_HELPER_HOST
TEST_F(DRV_HAL_LOADER_TEST, DrvCheckIfHelperHostReturnsTrueOnHelperHost)
{
    uint32_t numDev = 0;
    MOCKER(drvGetDevNum)
        .stubs()
        .with(outBoundP(&numDev))
        .will(returnValue(static_cast<drvError_t>(MSPROF_HELPER_HOST)));
    EXPECT_TRUE(analysis::dvvp::driver::DrvCheckIfHelperHost());
}
