/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "driver/ascend_hal.h"
#define private public
#define protected public
#include "runtime.hpp"
#include "raw_device.hpp"
#include "device_snapshot.hpp"
#include "event_expanding.hpp"
#include "buffer_allocator.hpp"
#include "api_impl.hpp"
#include "npu_driver.hpp"
#include "stream.hpp"
#include "model.hpp"
#include "task_info.hpp"
#include "uma_arg_loader.hpp"
#include "h2d_copy_mgr.hpp"
#include "stream_task.h"
#include "memory_task.h"
#include "ffts_task.h"
#undef private
#undef protected

using namespace testing;
using namespace cce::runtime;

class AclGraphSnapshotTest : public testing::Test {
protected:
    static void SetUpTestCase() {
        Runtime::Instance();
    }

    static void TearDownTestCase() {
        if (Runtime::runtime_ != nullptr) {
            delete Runtime::runtime_;
            Runtime::runtime_ = nullptr;
        }
    }

    virtual void SetUp() {
        rtError_t error = rtSetDevice(0);
        ASSERT_EQ(error, RT_ERROR_NONE);

        device_ = Runtime::Instance()->GetDevice(0, 0);
        ASSERT_NE(device_, nullptr);

        deviceSnapshot_ = new (std::nothrow) DeviceSnapshot(device_);
        ASSERT_NE(deviceSnapshot_, nullptr);

        eventPool_ = new (std::nothrow) EventExpandingPool(device_);
        ASSERT_NE(eventPool_, nullptr);
    }

    virtual void TearDown() {
        DELETE_O(deviceSnapshot_);
        DELETE_O(eventPool_);
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }

    RawDevice* device_{nullptr};
    DeviceSnapshot* deviceSnapshot_{nullptr};
    EventExpandingPool* eventPool_{nullptr};
};

// Test 1: AddArgPcieBar - 正常添加单个PCIe Bar信息
TEST_F(AclGraphSnapshotTest, AddArgPcieBar_Single) {
    void* testAddr = reinterpret_cast<void*>(0x1000);
    size_t testSize = 4096;

    deviceSnapshot_->AddArgPcieBar(testAddr, testSize);

    const auto& barInfos = deviceSnapshot_->GetArgPcieBarInfos();
    EXPECT_EQ(barInfos.size(), 1U);
    EXPECT_EQ(barInfos[0].first, testAddr);
    EXPECT_EQ(barInfos[0].second, testSize);
}

// Test 2: AddArgPcieBar - 添加多个PCIe Bar信息
TEST_F(AclGraphSnapshotTest, AddArgPcieBar_Multiple) {
    std::vector<std::pair<void*, size_t>> testData = {
        {reinterpret_cast<void*>(0x1000), 4096},
        {reinterpret_cast<void*>(0x2000), 8192},
        {reinterpret_cast<void*>(0x3000), 16384}
    };

    for (const auto& data : testData) {
        deviceSnapshot_->AddArgPcieBar(data.first, data.second);
    }

    const auto& barInfos = deviceSnapshot_->GetArgPcieBarInfos();
    EXPECT_EQ(barInfos.size(), testData.size());

    for (size_t i = 0; i < testData.size(); ++i) {
        EXPECT_EQ(barInfos[i].first, testData[i].first);
        EXPECT_EQ(barInfos[i].second, testData[i].second);
    }
}

// Test 3: GetArgPcieBarInfos - 空列表
TEST_F(AclGraphSnapshotTest, GetArgPcieBarInfos_Empty) {
    const auto& barInfos = deviceSnapshot_->GetArgPcieBarInfos();
    EXPECT_EQ(barInfos.size(), 0U);
}

// Test 4: EventExpandingPool::ResetBufferForEvent - 正常场景
TEST_F(AclGraphSnapshotTest, ResetBufferForEvent_Normal) {
    // 分配一些event
    void* eventAddr = nullptr;
    int32_t eventId = 0;
    rtError_t ret = eventPool_->AllocAndInsertEvent(&eventAddr, &eventId);
    ASSERT_EQ(ret, RT_ERROR_NONE);

    // Mock MemsetBuffers
    BufferAllocator** allocators = eventPool_->GetEventAllocatorArray();
    if (allocators[0] != nullptr) {
        MOCKER_CPP_VIRTUAL(allocators[0], &BufferAllocator::MemsetBuffers)
            .stubs().will(returnValue(RT_ERROR_NONE));
    }

    ret = eventPool_->ResetBufferForEvent();
    EXPECT_EQ(ret, RT_ERROR_NONE);
}

// Test 5: EventExpandingPool::ResetBufferForEvent - 多个池
TEST_F(AclGraphSnapshotTest, ResetBufferForEvent_MultiplePools) {
    // 分配多个event，触发多个池的创建
    void* eventAddr = nullptr;
    int32_t eventId = 0;

    for (int i = 0; i < 10; ++i) {
        rtError_t ret = eventPool_->AllocAndInsertEvent(&eventAddr, &eventId);
        ASSERT_EQ(ret, RT_ERROR_NONE);
    }

    // Mock MemsetBuffers for all pools
    BufferAllocator** allocators = eventPool_->GetEventAllocatorArray();
    uint16_t poolIndex = eventPool_->GetPoolIndex();
    for (uint16_t i = 0; i <= poolIndex; ++i) {
        if (allocators[i] != nullptr) {
            MOCKER_CPP_VIRTUAL(allocators[i], &BufferAllocator::MemsetBuffers)
                .stubs().will(returnValue(RT_ERROR_NONE));
        }
    }

    rtError_t ret = eventPool_->ResetBufferForEvent();
    EXPECT_EQ(ret, RT_ERROR_NONE);
}

// Test 6: EventExpandingPool::ResetBufferForEvent - MemsetBuffers失败
TEST_F(AclGraphSnapshotTest, ResetBufferForEvent_MemsetBuffersFailed) {
    void* eventAddr = nullptr;
    int32_t eventId = 0;
    rtError_t ret = eventPool_->AllocAndInsertEvent(&eventAddr, &eventId);
    ASSERT_EQ(ret, RT_ERROR_NONE);

    // Mock MemsetBuffers返回失败
    BufferAllocator** allocators = eventPool_->GetEventAllocatorArray();
    if (allocators[0] != nullptr) {
        MOCKER_CPP_VIRTUAL(allocators[0], &BufferAllocator::MemsetBuffers)
            .stubs().will(returnValue(RT_ERROR_DRV_MEMSET_FAILED));
    }

    ret = eventPool_->ResetBufferForEvent();
    EXPECT_NE(ret, RT_ERROR_NONE);
}

// Test 7: EventExpandingPool::GetPoolIndex - 初始值
TEST_F(AclGraphSnapshotTest, GetPoolIndex_Initial) {
    uint16_t poolIndex = eventPool_->GetPoolIndex();
    EXPECT_EQ(poolIndex, 0U);
}

// Test 8: EventExpandingPool::GetPoolIndex - 分配后
TEST_F(AclGraphSnapshotTest, GetPoolIndex_AfterAlloc) {
    void* eventAddr = nullptr;
    int32_t eventId = 0;

    rtError_t ret = eventPool_->AllocAndInsertEvent(&eventAddr, &eventId);
    ASSERT_EQ(ret, RT_ERROR_NONE);

    uint16_t poolIndex = eventPool_->GetPoolIndex();
    EXPECT_GE(poolIndex, 0U);
}

// Test 9: RecordFuncCallAddrAndSize - StreamSwitch任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_StreamSwitch) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_STREAM_SWITCH;
    StreamSwitchTaskInit(&task, reinterpret_cast<void*>(0x1000), 512);

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_FALSE(opVirtualAddrs.empty());
    EXPECT_EQ(opVirtualAddrs[0].first, task.u.streamswitchTask.funcCallSvmMem);
    EXPECT_EQ(opVirtualAddrs[0].second, static_cast<size_t>(task.u.streamswitchTask.funCallMemSize));

    rtStreamDestroy(streamHandle);
}

// Test 10: RecordFuncCallAddrAndSize - StreamLabelSwitchByIndex任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_StreamLabelSwitchByIndex) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_STREAM_LABEL_SWITCH_BY_INDEX;
    StreamLabelSwitchByIndexTaskInit(&task, reinterpret_cast<void*>(0x2000), 1024, 10);

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_GE(opVirtualAddrs.size(), 3U);

    rtStreamDestroy(streamHandle);
}

// Test 11: RecordFuncCallAddrAndSize - MemWaitValue任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_MemWaitValue) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_MEM_WAIT_VALUE;
    MemWaitValueTaskInit(&task, reinterpret_cast<void*>(0x4000), 256, 0x5000);

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_GE(opVirtualAddrs.size(), 2U);

    rtStreamDestroy(streamHandle);
}

// Test 12: RecordFuncCallAddrAndSize - RdmaPiValueModify任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_RdmaPiValueModify) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_RDMA_PI_VALUE_MODIFY;
    RdmaPiValueModifyTaskInit(&task, reinterpret_cast<void*>(0x6000), 128);

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_FALSE(opVirtualAddrs.empty());
    EXPECT_EQ(opVirtualAddrs[0].first, task.u.rdmaPiValueModifyInfo.funCallMemAddr);
    EXPECT_EQ(opVirtualAddrs[0].second, static_cast<size_t>(task.u.rdmaPiValueModifyInfo.funCallMemSize));

    rtStreamDestroy(streamHandle);
}

// Test 13: RecordFuncCallAddrAndSize - StreamActive任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_StreamActive) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_STREAM_ACTIVE;
    StreamActiveTaskInit(&task, reinterpret_cast<void*>(0x7000), 64);

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_FALSE(opVirtualAddrs.empty());
    EXPECT_EQ(opVirtualAddrs[0].first, task.u.streamactiveTask.funcCallSvmMem);
    EXPECT_EQ(opVirtualAddrs[0].second, static_cast<size_t>(task.u.streamactiveTask.funCallMemSize));

    rtStreamDestroy(streamHandle);
}

// Test 14: RecordFuncCallAddrAndSize - ModelTaskUpdate任务
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_ModelTaskUpdate) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = TS_TASK_TYPE_MODEL_TASK_UPDATE;
    TilingTabl* tilingTbl = new TilingTabl;
    ModelTaskUpdateTaskInit(&task, tilingTbl, 1, reinterpret_cast<void*>(0x9000), reinterpret_cast<void*>(0xA000));

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_GE(opVirtualAddrs.size(), 3U);

    delete tilingTbl;
    rtStreamDestroy(streamHandle);
}

// Test 15: RecordFuncCallAddrAndSize - 未知任务类型
TEST_F(AclGraphSnapshotTest, RecordFuncCallAddrAndSize_UnknownTaskType) {
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreate(&streamHandle, 0);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);
    TaskInfo task = {};
    InitByStream(&task, stream);
    task.type = 9999; // 未知任务类型

    deviceSnapshot_->RecordFuncCallAddrAndSize(&task);

    auto opVirtualAddrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_TRUE(opVirtualAddrs.empty());

    rtStreamDestroy(streamHandle);
}
