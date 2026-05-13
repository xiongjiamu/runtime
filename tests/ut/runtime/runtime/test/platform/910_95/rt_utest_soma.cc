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
#include "program.hpp"
#include "uma_arg_loader.hpp"
#include "raw_device.hpp"
#include "stream_mem_pool.hpp"
#include "soma.hpp"
#undef private
#include "runtime.hpp"
#include "api.hpp"
#include "event.hpp"
#include "npu_driver.hpp"
#include "cmodel_driver.h"
#include "event_state_callback_manager.hpp"
#include "runtime/stars_interface.h"

using namespace testing;
using namespace cce::runtime;

class SomaTest : public testing::Test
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
        std::cout << "======== SomaTest Start SetUpTestCase ========" << std::endl;
        MOCKER(rtDeviceReset).stubs().will(invoke(rtDeviceResetStub));
        MOCKER(rtSetDevice).stubs().will(returnValue(0));
    }

    static void TearDownTestCase()
    {
        std::cout << "======== SomaTest Start TearDownTestCase ========" << std::endl;
    }

    virtual void SetUp()
    {
        GlobalMockObject::verify();
        rtSetDevice(0);
        uint64_t totalSize = DEVICE_POOL_ALIGN_SIZE * 2;
        rtMemPoolProps poolProps = {
            .side = 1,
            .devId = 0,
            .handleType = RT_MEM_HANDLE_TYPE_POSIX,
            .maxSize = 0,
            .reserve = 0
        };
        SomaApi::CreateMemPool(poolProps, totalSize, defaultMemPool);
    }

    virtual void TearDown()
    {
        SomaApi::DestroyMemPool(defaultMemPool);
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }

private:
    SegmentManager *defaultMemPool = nullptr;
};

TEST_F(SomaTest, SomaApiSetAttrInvalidPool)
{
    rtMemPool_t invalidPool = reinterpret_cast<rtMemPool_t>(0xDEADBEEF);
    uint64_t value = 100;
    rtError_t error = SomaApi::StreamMemPoolSetAttr(invalidPool, rtMemPoolAttrReleaseThreshold, &value);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiGetAttrInvalidPool)
{
    rtMemPool_t invalidPool = reinterpret_cast<rtMemPool_t>(0xDEADBEEF);
    uint64_t value = 0;
    rtError_t error = SomaApi::StreamMemPoolSetAttr(invalidPool, rtMemPoolAttrReleaseThreshold, &value);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrReusePolicy)
{
    rtError_t error = RT_ERROR_NONE;
    uint32_t reuseValue = 1;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolReuseFollowEventDependencies, &reuseValue);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolReuseAllowOpportunistic, &reuseValue);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolReuseAllowInternalDependencies, &reuseValue);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiGetAttrReusePolicy)
{
    rtError_t error = RT_ERROR_NONE;
    uint32_t reuseValue = 1;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolReuseFollowEventDependencies, &reuseValue);
    EXPECT_EQ(error, RT_ERROR_NONE);

    uint32_t getValue = 0;
    error = SomaApi::StreamMemPoolGetAttr(defaultMemPool, rtMemPoolReuseFollowEventDependencies, &getValue);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(getValue, 1);

    error = SomaApi::StreamMemPoolGetAttr(defaultMemPool, rtMemPoolReuseAllowOpportunistic, &getValue);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = SomaApi::StreamMemPoolGetAttr(defaultMemPool, rtMemPoolReuseAllowInternalDependencies, &getValue);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrReservedMemHigh)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t resetValue = 0;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrReservedMemHigh, &resetValue);
    EXPECT_EQ(error, RT_ERROR_NONE);

    uint64_t invalidValue = 100;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrReservedMemHigh, &invalidValue);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrUsedMemHighSuccess)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t resetValue = 0;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrUsedMemHigh, &resetValue);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiGetAttrInvalidAttr)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t value = 0;
    rtMemPoolAttr invalidAttr = static_cast<rtMemPoolAttr>(0xFF);

    MOCKER_CPP(&halMemPoolGetAttr).expects(mockcpp::once()).will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = SomaApi::StreamMemPoolGetAttr(defaultMemPool, invalidAttr, &value);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrInvalidAttr)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t value = 100;
    rtMemPoolAttr invalidAttr = static_cast<rtMemPoolAttr>(0xFF);
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, invalidAttr, &value);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrReadOnlyAttr)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t value = 100;
    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrReservedMemCurrent, &value);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrUsedMemCurrent, &value);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(SomaTest, SomaApiSetAttrDriverSuccess)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t releaseThreshold = DEVICE_POOL_ALIGN_SIZE;
    MOCKER_CPP(&halMemPoolSetAttr)
        .expects(mockcpp::once())
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(DRV_ERROR_NONE));

    error = SomaApi::StreamMemPoolSetAttr(defaultMemPool, rtMemPoolAttrReleaseThreshold, &releaseThreshold);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

static uint64_t g_halMemPoolGetAttr_value = 0;
drvError_t halMemPoolGetAttrSuccessStub(soma_mem_pool_t pool, soma_mem_pool_attr attr, void* value)
{
    uint64_t* val = static_cast<uint64_t*>(value);
    *val = g_halMemPoolGetAttr_value;
    return DRV_ERROR_NONE;
}

TEST_F(SomaTest, SomaApiGetAttrDriverSuccess)
{
    rtError_t error = RT_ERROR_NONE;
    g_halMemPoolGetAttr_value = DEVICE_POOL_ALIGN_SIZE;
    MOCKER_CPP(&halMemPoolGetAttr).expects(mockcpp::once()).will(invoke(halMemPoolGetAttrSuccessStub));

    uint64_t getValue = 0;
    error = SomaApi::StreamMemPoolGetAttr(defaultMemPool, rtMemPoolAttrReleaseThreshold, &getValue);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(getValue, g_halMemPoolGetAttr_value);
}