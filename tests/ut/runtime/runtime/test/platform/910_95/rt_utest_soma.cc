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
    }

    virtual void TearDown()
    {
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }
};

TEST_F(SomaTest, streamMemSegmentManagerNullptr)
{
    SegmentManager segManeger(nullptr, 0U, true);
}

TEST_F(SomaTest, MemPoolTest)
{
    SegmentManager *memPool = nullptr;
    rtError_t error = PoolRegistry::Instance().CreateMemPool(64U, 0U, true, memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    ReuseFlag flag = ReuseFlag::REUSE_FLAG_NONE;
    uint64_t size = 8U;
    Segment *ptr = nullptr;
    const int streamId = 0;
    error = memPool->SegmentAlloc(ptr, size, streamId, flag);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(flag, ReuseFlag::REUSE_FLAG_NONE);
    error = memPool->SegmentFree(ptr->basePtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
    PoolRegistry::Instance().RemoveMemPool(memPool);
}

TEST_F(SomaTest, PoolAllocatorSetAttributeTest)
{
    SegmentManager *memPool = nullptr;
    rtError_t error = PoolRegistry::Instance().CreateMemPool(64U, 0U, true, memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    memPool->isIPCPool_ = true;
    rtMemPoolAttr attr = rtMemPoolAttr::rtMemPoolReuseFollowEventDependencies;
    size_t zero = 0;
    size_t one = 1;
    void* value = &zero;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_POOL_UNSUPPORTED);
    memPool->isIPCPool_ = false;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolReuseAllowOpportunistic;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolReuseAllowInternalDependencies;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrUsedMemCurrent;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_POOL_PROP_INVALID);
    attr = rtMemPoolAttr::rtMemPoolAttrUsedMemHigh;
    value = &one;
    error = memPool->SetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_POOL_PROP_INVALID);
    PoolRegistry::Instance().RemoveMemPool(memPool);
}

TEST_F(SomaTest, PoolAllocatorGetAttributeTest)
{
    SegmentManager *memPool = nullptr;
    rtError_t error = PoolRegistry::Instance().CreateMemPool(64U, 0U, true, memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    size_t local = 0;
    void* value = &local;
    rtMemPoolAttr attr = rtMemPoolAttr::rtMemPoolReuseFollowEventDependencies;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolReuseAllowOpportunistic;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolReuseAllowInternalDependencies;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrReleaseThreshold;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrReservedMemCurrent;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrReservedMemHigh;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrUsedMemCurrent;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    attr = rtMemPoolAttr::rtMemPoolAttrUsedMemHigh;
    error = memPool->GetAttribute(attr, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    PoolRegistry::Instance().RemoveMemPool(memPool);
}

TEST_F(SomaTest, FindMemPoolByPtrTest)
{
    rtError_t error = RT_ERROR_NONE;
    SegmentManager *ret = nullptr;
    uint64_t size = DEVICE_POOL_ALIGN_SIZE;
    uint64_t ptr = 0;

    SegmentManager *memPool1 = nullptr;
    error = PoolRegistry::Instance().CreateMemPool(size, 0U, true, memPool1);
    ASSERT_EQ(error, RT_ERROR_NONE);
    ASSERT_NE(memPool1, nullptr);
    ptr = memPool1->PoolSegAddr();
    ret = PoolRegistry::Instance().FindMemPoolByPtr(ptr - 1);
    EXPECT_NE(ret, memPool1);
    ret = PoolRegistry::Instance().FindMemPoolByPtr(ptr);
    EXPECT_EQ(ret, memPool1);
    EXPECT_EQ(ret->PoolSize(), size);
    ret = PoolRegistry::Instance().FindMemPoolByPtr(ptr + ret->PoolSize() - 1);
    EXPECT_EQ(ret, memPool1);
    ret = PoolRegistry::Instance().FindMemPoolByPtr(ptr + ret->PoolSize());
    EXPECT_NE(ret, memPool1);

    SegmentManager *memPool2 = nullptr;
    error = PoolRegistry::Instance().CreateMemPool(size, 0U, true, memPool2);
    ASSERT_EQ(error, RT_ERROR_NONE);
    ASSERT_NE(memPool2, nullptr);
    ptr = memPool2->PoolSegAddr() + memPool2->PoolSize() / 2;
    ret = PoolRegistry::Instance().FindMemPoolByPtr(ptr);
    EXPECT_EQ(ret, memPool2);

    PoolRegistry::Instance().RemoveMemPool(memPool1);
    PoolRegistry::Instance().RemoveMemPool(memPool2);
}

TEST_F(SomaTest, SomaApiTest_Create_Destory)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t totalSize = DEVICE_POOL_ALIGN_SIZE * 2;

    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = 0,
        .reserve = 0
    };
    SegmentManager *memPool1 = nullptr;
    error = SomaApi::CreateMemPool(poolProps, totalSize, memPool1);
    ASSERT_EQ(error, RT_ERROR_NONE);
    ASSERT_NE(memPool1, nullptr);

    error = SomaApi::CheckMemPool(memPool1);
    ASSERT_EQ(error, RT_ERROR_NONE);
    error = SomaApi::DestroyMemPool(memPool1);
    ASSERT_EQ(error, RT_ERROR_NONE);

    rtMemPoolProps poolProps1 = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = DEVICE_POOL_ALIGN_SIZE * 3,
        .reserve = 0
    };
    error = SomaApi::CreateMemPool(poolProps1, totalSize, memPool1);
    ASSERT_EQ(error, RT_ERROR_MEMORY_ALLOCATION);
}

TEST_F(SomaTest, SomaApiMemoryAlignmentTest)
{
    rtError_t error = RT_ERROR_NONE;
    uint64_t totalSize = DEVICE_POOL_VADDR_SIZE;

    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = DEVICE_POOL_ALIGN_SIZE - 1,
        .reserve = 0
    };
    SegmentManager *memPool = nullptr;
    error = SomaApi::CreateMemPool(poolProps, totalSize, memPool);
    ASSERT_EQ(error, RT_ERROR_NONE);
    ASSERT_NE(memPool, nullptr);
    ASSERT_EQ(memPool->PoolSize(), DEVICE_POOL_ALIGN_SIZE);

    ASSERT_EQ(error, RT_ERROR_NONE);
    error = SomaApi::DestroyMemPool(memPool);
    ASSERT_EQ(error, RT_ERROR_NONE);
}

void EventStateStubCallback(Stream* stream, Event* event, EventStatePeriod period, void *args)
{
    UNUSED(stream);
    UNUSED(event);
    UNUSED(period);
    UNUSED(args);
}

TEST_F(SomaTest, SomaApiEventStateCallbackRegTest)
{
    rtError_t ret = EventStateCallbackManager::Instance().RegEventStateCallback("Stub#NullptrCallback",
        nullptr, nullptr, EventStateCallbackType::RT_EVENT_STATE_CALLBACK);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    ret = EventStateCallbackManager::Instance().RegEventStateCallback("Stub#WrongTypeCallback",
        RtPtrToPtr<void *>(EventStateStubCallback), nullptr,
        EventStateCallbackType::RT_EVENT_STATE_CALLBACK_TYPE_MAX);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(SomaTest, GenerationalIsolation)
{
    SegmentManager *memPool = nullptr;
    rtError_t error = PoolRegistry::Instance().CreateMemPool(64U, 0U, true, memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);

    Segment *ptr = nullptr;
    ReuseFlag flag = ReuseFlag::REUSE_FLAG_NONE;
    const int streamId = 0;
    error = memPool->SegmentAlloc(ptr, 8U, streamId, flag);
    EXPECT_EQ(error, RT_ERROR_NONE);

    size_t cachedBefore = memPool->cachedSegs_.size();
    error = memPool->SegmentFree(ptr->basePtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(memPool->cachedSegs_.size(), cachedBefore);

    PoolRegistry::Instance().RemoveMemPool(memPool);
}
