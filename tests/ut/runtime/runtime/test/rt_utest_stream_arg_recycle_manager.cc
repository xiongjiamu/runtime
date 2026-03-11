/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <cstdio>
#include <stdlib.h>

#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "engine.hpp"
#include "stream_arg_recycle_manager.hpp"
#include "scheduler.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#undef private
#undef protected
#include "api.hpp"
#include "npu_driver.hpp"

using namespace testing;
using namespace cce::runtime;

class StreamArgRecycleManagerTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "StreamArgRecycleManagerTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "StreamArgRecycleManagerTest end" << std::endl;
    }

    virtual void SetUp()
    {
        (void)rtSetDevice(0);
        std::cout << "ut test start." << std::endl;
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
        std::cout << "ut test end." << std::endl;
    }
};

// --- Constructor defaults ---

TEST_F(StreamArgRecycleManagerTest, ConstructorDefaults)
{
    StreamArgRecycleManager mgr;

    EXPECT_FALSE(mgr.IsInitialized());
    EXPECT_FALSE(mgr.HasPending());
    EXPECT_EQ(mgr.Head(), 0U);
    EXPECT_EQ(mgr.Tail(), 0U);
}

// --- Create and Destroy ---

TEST_F(StreamArgRecycleManagerTest, CreateSuccess)
{
    StreamArgRecycleManager mgr;

    rtError_t ret = mgr.Create(4);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_TRUE(mgr.IsInitialized());
    EXPECT_EQ(mgr.size_, 4U);
    EXPECT_NE(mgr.list_, nullptr);

    // Each entry should be allocated
    for (uint32_t i = 0; i < 4; i++) {
        EXPECT_NE(mgr.list_[i], nullptr);
        EXPECT_EQ(mgr.list_[i]->argHandle, nullptr);
        EXPECT_EQ(mgr.list_[i]->mixDescBuf, nullptr);
    }

    mgr.Destroy();
}

TEST_F(StreamArgRecycleManagerTest, DestroyUninitializedIsNoop)
{
    StreamArgRecycleManager mgr;

    // Destroy on uninitialized should not crash
    mgr.Destroy();
    EXPECT_FALSE(mgr.IsInitialized());
}

TEST_F(StreamArgRecycleManagerTest, DestroyReleasesMemory)
{
    StreamArgRecycleManager mgr;
    mgr.Create(4);
    EXPECT_TRUE(mgr.IsInitialized());

    mgr.Destroy();
    EXPECT_EQ(mgr.list_, nullptr);
}

// --- Queue operations ---

TEST_F(StreamArgRecycleManagerTest, EmptyQueueDequeueReturnsNull)
{
    StreamArgRecycleManager mgr;
    mgr.Create(4);

    // Empty queue: head == tail
    RecycleArgs *result = mgr.Dequeue();
    EXPECT_EQ(result, nullptr);
    EXPECT_FALSE(mgr.HasPending());

    mgr.Destroy();
}

TEST_F(StreamArgRecycleManagerTest, DequeueUninitializedReturnsNull)
{
    StreamArgRecycleManager mgr;

    RecycleArgs *result = mgr.Dequeue();
    EXPECT_EQ(result, nullptr);
}

TEST_F(StreamArgRecycleManagerTest, EnqueueAndDequeue)
{
    StreamArgRecycleManager mgr;
    mgr.Create(4);

    // Simulate enqueue: fill tail entry, advance tail
    {
        auto lock = mgr.AcquireLock();
        EXPECT_FALSE(mgr.IsFull());
        RecycleArgs *entry = mgr.TailEntry();
        EXPECT_NE(entry, nullptr);
        int dummyArg = 42;
        entry->argHandle = &dummyArg;
        mgr.AdvanceTail();
    }

    EXPECT_TRUE(mgr.HasPending());
    EXPECT_EQ(mgr.Head(), 0U);
    EXPECT_EQ(mgr.Tail(), 1U);

    // Dequeue
    RecycleArgs *dequeued = mgr.Dequeue();
    EXPECT_NE(dequeued, nullptr);
    EXPECT_NE(dequeued->argHandle, nullptr);
    EXPECT_FALSE(mgr.HasPending());
    EXPECT_EQ(mgr.Head(), 1U);

    mgr.Destroy();
}

TEST_F(StreamArgRecycleManagerTest, WrapAround)
{
    StreamArgRecycleManager mgr;
    mgr.Create(4);  // capacity 4, usable 3 (ring buffer: one slot always empty)

    // Enqueue 3 items (max before full)
    for (int i = 0; i < 3; i++) {
        auto lock = mgr.AcquireLock();
        EXPECT_FALSE(mgr.IsFull());
        mgr.AdvanceTail();
    }

    // Now should be full: (tail+1)%size == head
    {
        auto lock = mgr.AcquireLock();
        EXPECT_TRUE(mgr.IsFull());
    }

    // Dequeue 2
    for (int i = 0; i < 2; i++) {
        RecycleArgs *d = mgr.Dequeue();
        EXPECT_NE(d, nullptr);
    }

    // Now room for 2 more — verify wrap-around
    for (int i = 0; i < 2; i++) {
        auto lock = mgr.AcquireLock();
        EXPECT_FALSE(mgr.IsFull());
        mgr.AdvanceTail();
    }

    // Verify tail has wrapped around
    EXPECT_EQ(mgr.Tail(), 1U);  // 3 + 2 = 5, 5 % 4 = 1

    mgr.Destroy();
}

TEST_F(StreamArgRecycleManagerTest, FullQueueIsFull)
{
    StreamArgRecycleManager mgr;
    mgr.Create(3);  // capacity 3, usable 2

    {
        auto lock = mgr.AcquireLock();
        mgr.AdvanceTail();
        mgr.AdvanceTail();
        EXPECT_TRUE(mgr.IsFull());
    }

    mgr.Destroy();
}

// --- Stream forwarding ---

TEST_F(StreamArgRecycleManagerTest, StreamCreateArgRecycleList)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    rtError_t ret = stream->CreateArgRecycleList(8);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_TRUE(stream->argRecycleManager_.IsInitialized());
    EXPECT_EQ(stream->argRecycleManager_.size_, 8U);

    stream->DestroyArgRecycleList();
    EXPECT_EQ(stream->argRecycleManager_.list_, nullptr);

    delete stream;
    delete device;
}
