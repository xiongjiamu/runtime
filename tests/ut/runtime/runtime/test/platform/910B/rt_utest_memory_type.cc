/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#define private public
#include "kernel.hpp"
#include "program.hpp"
#include "uma_arg_loader.hpp"
#include "raw_device.hpp"
#include "memory_pool.hpp"
#include "memory_pool_manager.hpp"
#undef private
#include "runtime.hpp"
#include "event.hpp"
#include "npu_driver.hpp"
#include "api.hpp"
#include "cmodel_driver.h"
#include "thread_local_container.hpp"
#include "mem_type.hpp"
using namespace testing;
using namespace cce::runtime;

extern "C"
{
#include "runtime/stars_interface.h"
}

class MemoryTypeManagerTest : public testing::Test
{
public:
    static rtError_t rtDeviceResetStub(int32_t device)
    {
        return RT_ERROR_NONE;
    }

protected:
    static void SetUpTestCase()
    {
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        std::cout << "======== init ========" << std::endl;
        MOCKER(rtSetDevice).stubs().will(returnValue(0));
        MOCKER(rtDeviceReset).stubs().will(invoke(rtDeviceResetStub));
        rtError_t rtErr;
    }

    static void TearDownTestCase()
    {

    }

    virtual void SetUp()
    {
        GlobalMockObject::verify();
        rtSetDevice(0);
    }

    virtual void TearDown()
    {
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }
private:
    rtChipType_t originType;
};

rtError_t DevMemTypeAllocStubxx(void ** const dptr, const uint64_t size, const rtMemType_t type,
    const uint32_t deviceId, const uint16_t moduleId, const bool isLogError, const bool readOnlyFlag,
    const bool starsTillingFlag)
{
    void *ptr = malloc(size);
    *dptr = ptr;
    return RT_ERROR_NONE;
}

TEST_F(MemoryTypeManagerTest, memory_type_test)
{
    rtMemLocationType type = RT_MEMORY_LOC_HOST;
    char_t type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_HOST");
    type = RT_MEMORY_LOC_DEVICE;
    char_t type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_DEVICE");
    type = RT_MEMORY_LOC_UNREGISTERED;
    char_t type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_UNREGISTERED");
    type = RT_MEMORY_LOC_MANAGED;
    char_t type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_MANAGED");
    type = RT_MEMORY_LOC_MAX;
    char_t type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_MAX");
}