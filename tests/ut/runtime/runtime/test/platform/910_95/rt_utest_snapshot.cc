/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "driver/ascend_hal.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#define private public
#define protected public
#include "runtime.hpp"
#include "raw_device.hpp"
#include "thread_local_container.hpp"
#include "rts_snapshot.h"
#include "global_state_manager.hpp"
#include "api_decorator.hpp"
#include "task_res_da.hpp"
#undef private
#undef protected

using namespace testing;
using namespace cce::runtime;

class SnapshotTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {}

    static void TearDownTestCase()
    {}

    virtual void SetUp()
    {
        rtError_t error = rtSetDevice(0);
        ASSERT_EQ(error, RT_ERROR_NONE);

        device_ = Runtime::Instance()->GetDevice(0, 0);
        ASSERT_NE(device_, nullptr);

        deviceSnapshot_ = new (std::nothrow) DeviceSnapshot(device_);
        ASSERT_NE(deviceSnapshot_, nullptr);

        eventPool_ = new (std::nothrow) EventExpandingPool(device_);
        ASSERT_NE(eventPool_, nullptr);
    }

    virtual void TearDown()
    {
        DELETE_O(deviceSnapshot_);
        DELETE_O(eventPool_);
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }

    Device* device_{nullptr};
    DeviceSnapshot* deviceSnapshot_{nullptr};
    EventExpandingPool* eventPool_{nullptr};
};

TEST_F(SnapshotTest, HandleModelTaskUpdate_V200Base)
{
    TaskInfo task;
    task.type = TS_TASK_TYPE_MODEL_TASK_UPDATE;
    task.u.mdlUpdateTask.tilingTabAddr = reinterpret_cast<void*>(0x1000);
    task.u.mdlUpdateTask.tilingTabLen = 2;
    task.u.mdlUpdateTask.tilingKeyOffset = 0x2000;
    task.u.mdlUpdateTask.blockDimOffset = 0x3000;

    TaskHandlers::HandleModelTaskUpdate(&task, deviceSnapshot_);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_EQ(addrs.size(), 3U);
    EXPECT_EQ(addrs[0].first, reinterpret_cast<void*>(0x1000));
    EXPECT_EQ(addrs[0].second, 2 * sizeof(TilingTablForDavid));
    EXPECT_EQ(addrs[1].first, reinterpret_cast<void*>(0x2000));
    EXPECT_EQ(addrs[1].second, sizeof(uint64_t));
    EXPECT_EQ(addrs[2].first, reinterpret_cast<void*>(0x3000));
    EXPECT_EQ(addrs[2].second, sizeof(uint64_t));
}

TEST_F(SnapshotTest, RecordArgsAddrAndSize_KernelAicore)
{
    TaskInfo task;
    task.type = TS_TASK_TYPE_KERNEL_AICORE;
    task.u.aicTaskInfo.comm.args = reinterpret_cast<void*>(0x1000);
    task.u.aicTaskInfo.comm.argsSize = 4096;

    deviceSnapshot_->RecordArgsAddrAndSize(&task);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_EQ(addrs.size(), 1U);
    EXPECT_EQ(addrs[0].first, reinterpret_cast<void*>(0x1000));
    EXPECT_EQ(addrs[0].second, 4096U);
}

TEST_F(SnapshotTest, RecordArgsAddrAndSize_KernelAicpu)
{
    TaskInfo task;
    task.type = TS_TASK_TYPE_KERNEL_AICPU;
    task.u.aicpuTaskInfo.comm.args = reinterpret_cast<void*>(0x2000);
    task.u.aicpuTaskInfo.comm.argsSize = 8192;

    deviceSnapshot_->RecordArgsAddrAndSize(&task);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_EQ(addrs.size(), 1U);
    EXPECT_EQ(addrs[0].first, reinterpret_cast<void*>(0x2000));
    EXPECT_EQ(addrs[0].second, 8192U);
}

TEST_F(SnapshotTest, RecordArgsAddrAndSize_FusionKernel)
{
    TaskInfo task;
    task.type = TS_TASK_TYPE_FUSION_KERNEL;
    task.u.fusionKernelTask.args = reinterpret_cast<void*>(0x3000);
    task.u.fusionKernelTask.argsSize = 16384;

    deviceSnapshot_->RecordArgsAddrAndSize(&task);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_EQ(addrs.size(), 1U);
    EXPECT_EQ(addrs[0].first, reinterpret_cast<void*>(0x3000));
    EXPECT_EQ(addrs[0].second, 16384U);
}

TEST_F(SnapshotTest, RecordOpAddrAndSize_Normal)
{
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreateWithFlags(&streamHandle, 0U, RT_STREAM_PERSISTENT);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);

    TaskResManageDavid* taskResMang = dynamic_cast<TaskResManageDavid*>(stream->taskResMang_);
    ASSERT_NE(taskResMang, nullptr);

    TaskInfo* task1 = nullptr;
    uint32_t pos1 = 0;
    error = taskResMang->AllocTaskInfoAndPos(1, pos1, &task1, false);
    ASSERT_EQ(error, RT_ERROR_NONE);
    ASSERT_NE(task1, nullptr);

    task1->type = TS_TASK_TYPE_KERNEL_AICORE;
    task1->u.aicTaskInfo.comm.args = reinterpret_cast<void*>(0x1000);
    task1->u.aicTaskInfo.comm.argsSize = 4096;
    task1->id = pos1;
    task1->sqeNum = 1;

    deviceSnapshot_->RecordOpAddrAndSize(stream);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_GT(addrs.size(), 0U);

    error = rtStreamDestroy(streamHandle);
    ASSERT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SnapshotTest, RecordOpAddrAndSize_TaskNullptr)
{
    rtStream_t streamHandle;
    rtError_t error = rtStreamCreateWithFlags(&streamHandle, 0U, RT_STREAM_PERSISTENT);
    ASSERT_EQ(error, RT_ERROR_NONE);

    Stream* stream = static_cast<Stream*>(streamHandle);

    TaskResManageDavid* taskResMang = dynamic_cast<TaskResManageDavid*>(stream->taskResMang_);
    ASSERT_NE(taskResMang, nullptr);

    uint16_t head, tail;
    taskResMang->GetHeadTail(head, tail);
    taskResMang->RollbackTail(head + 5);

    deviceSnapshot_->RecordOpAddrAndSize(stream);

    const auto& addrs = deviceSnapshot_->GetOpVirtualAddrs();
    EXPECT_EQ(addrs.size(), 0U);

    error = rtStreamDestroy(streamHandle);
    ASSERT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SnapshotTest, GetHandlerMap_V200Base)
{
    const auto& handlerMap = deviceSnapshot_->GetHandlerMap();

    EXPECT_EQ(handlerMap.size(), 6U);
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_STREAM_SWITCH), handlerMap.end());
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_STREAM_LABEL_SWITCH_BY_INDEX), handlerMap.end());
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_MEM_WAIT_VALUE), handlerMap.end());
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_CAPTURE_WAIT), handlerMap.end());
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_STREAM_ACTIVE), handlerMap.end());
    EXPECT_NE(handlerMap.find(TS_TASK_TYPE_MODEL_TASK_UPDATE), handlerMap.end());
    EXPECT_EQ(handlerMap.find(TS_TASK_TYPE_RDMA_PI_VALUE_MODIFY), handlerMap.end());
}
