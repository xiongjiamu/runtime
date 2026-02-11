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
#define private public
#include "runtime.hpp"
#include "runtime_keeper.h"
#include "npu_driver.hpp"
#include "api_impl.hpp"
#include "program.hpp"
#include "profiler.hpp"
#include "api_profile_decorator.hpp"
#include "api_profile_log_decorator.hpp"
#include "raw_device.hpp"
#include "platform/platform_info.h"
#include "soc_info.h"
#include "thread_local_container.hpp"
#include "mem_base.h"
#include "mem_type.hpp"

#undef private

using namespace testing;
using namespace cce::runtime;

class MemoryTypeManagerTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {}

    static void TearDownTestCase()
    {}

    virtual void SetUp()
    {

    }

    virtual void TearDown()
    {
    }
};

TEST_F(MemoryTypeManagerTest, memory_type_test)
{
    rtMemLocationType type = RT_MEMORY_LOC_HOST;
    char_t* type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_HOST");
    type = RT_MEMORY_LOC_DEVICE;
    type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_DEVICE");
    type = RT_MEMORY_LOC_UNREGISTERED;
    type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_UNREGISTERED");
    type = RT_MEMORY_LOC_MANAGED;
    type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_MANAGED");
    type = RT_MEMORY_LOC_MAX;
    type = MemLocationTypeToStr(srcLocationType);
    EXPECT_EQ(type, "RT_MEMORY_LOCATION_MAX");
}