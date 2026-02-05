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
#include <cstring>

#define private public
#define protected public
#include "standard_task_queue_strategy.hpp"
#undef private
#undef protected

using namespace cce::runtime;

namespace {

// Helper: create a minimal TaskInfo with only 'id' set.
TaskInfo MakeTask(uint16_t id)
{
    TaskInfo task;
    (void)memset(&task, 0, sizeof(task));
    task.id = id;
    return task;
}

constexpr uint16_t kQueueSize = 8U;  // buffer holds size-1 = 7 tasks before full
constexpr int32_t kStreamId = 42;

}  // namespace

class StandardTaskQueueStrategyTest : public testing::Test {
protected:
    void SetUp() override
    {
        (void)memset(buffer_, 0, sizeof(buffer_));
        strategy_.Initialize(buffer_, kQueueSize, mutex_);
    }

    uint32_t buffer_[kQueueSize]{};
    std::mutex mutex_;
    StandardTaskQueueStrategy strategy_;
};

// --- Enqueue / GetHead basic ---

TEST_F(StandardTaskQueueStrategyTest, EmptyQueueReturnsEmpty)
{
    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(0, &delTaskId, kStreamId), RT_ERROR_STREAM_EMPTY);
    EXPECT_TRUE(strategy_.IsEmpty());
}

TEST_F(StandardTaskQueueStrategyTest, EnqueueAndGetHead)
{
    TaskInfo task = MakeTask(100U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
    EXPECT_FALSE(strategy_.IsEmpty());

    uint16_t delTaskId = 0xFFFFU;
    // tailTaskId >= relTaskId means task is ready
    EXPECT_EQ(strategy_.GetHead(100U, &delTaskId, kStreamId), RT_ERROR_NONE);
    EXPECT_EQ(delTaskId, 100U);
}

TEST_F(StandardTaskQueueStrategyTest, EnqueueMultipleAndDequeueInOrder)
{
    for (uint16_t i = 1U; i <= 5U; ++i) {
        TaskInfo task = MakeTask(i);
        EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
    }

    for (uint16_t i = 1U; i <= 5U; ++i) {
        uint16_t delTaskId = 0xFFFFU;
        EXPECT_EQ(strategy_.GetHead(5U, &delTaskId, kStreamId), RT_ERROR_NONE);
        EXPECT_EQ(delTaskId, i);
        // PopHead must be called under lock
        const std::lock_guard<std::mutex> lock(mutex_);
        strategy_.PopHead(kStreamId);
    }

    EXPECT_TRUE(strategy_.IsEmpty());
}

// --- Full queue ---

TEST_F(StandardTaskQueueStrategyTest, FullQueueReturnsStreamFull)
{
    // Queue capacity = size - 1 = 7
    for (uint16_t i = 0U; i < kQueueSize - 1U; ++i) {
        TaskInfo task = MakeTask(i);
        EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
    }

    // 8th enqueue should fail
    TaskInfo task = MakeTask(99U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_STREAM_FULL);
}

TEST_F(StandardTaskQueueStrategyTest, DequeueFreesSpaceForNewEnqueue)
{
    // Fill to capacity (7 items)
    for (uint16_t i = 0U; i < kQueueSize - 1U; ++i) {
        TaskInfo task = MakeTask(i);
        EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
    }

    // Dequeue one
    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(static_cast<uint16_t>(kQueueSize), &delTaskId, kStreamId), RT_ERROR_NONE);
    EXPECT_EQ(delTaskId, 0U);
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        strategy_.PopHead(kStreamId);
    }

    // Now one more enqueue should succeed
    TaskInfo task = MakeTask(99U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
}

// --- TASK_ID_GT boundary ---

TEST_F(StandardTaskQueueStrategyTest, GetHeadReturnsInvalidWhenTaskIdGtTailTaskId)
{
    // Enqueue task with id=200
    TaskInfo task = MakeTask(200U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);

    // tailTaskId=100 is behind relTaskId=200, so TASK_ID_GT(200,100) is true
    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(100U, &delTaskId, kStreamId), RT_ERROR_STREAM_INVALID);
}

TEST_F(StandardTaskQueueStrategyTest, GetHeadSucceedsWhenTaskIdEqualsTailTaskId)
{
    TaskInfo task = MakeTask(50U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);

    uint16_t delTaskId = 0xFFFFU;
    // When equal: TASK_ID_GT(50,50) = TASK_ID_LT(50,50) = (int16_t)(0) < 0 = false
    // So should return RT_ERROR_NONE
    EXPECT_EQ(strategy_.GetHead(50U, &delTaskId, kStreamId), RT_ERROR_NONE);
    EXPECT_EQ(delTaskId, 50U);
}

// --- uint16 wrap-around ---

TEST_F(StandardTaskQueueStrategyTest, WrapAroundTaskIdGtCheck)
{
    // Test the int16 wrap-around: id=5 should be "greater than" tailTaskId=65530
    // because in wrap-around arithmetic, 5 is "ahead" of 65530 (just wrapped past 65535)
    //
    // TASK_ID_GT(5, 65530) = TASK_ID_LT(65530, 5)
    //   = (int16_t)((uint16_t)65530 - (uint16_t)5) < 0
    //   = (int16_t)(65525) < 0
    //   = (int16_t)(0xFFF5) < 0
    //   = -11 < 0 = true
    // So GetHead should return RT_ERROR_STREAM_INVALID
    TaskInfo task = MakeTask(5U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);

    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(65530U, &delTaskId, kStreamId), RT_ERROR_STREAM_INVALID);
}

TEST_F(StandardTaskQueueStrategyTest, WrapAroundTaskIdReady)
{
    // id=65530, tailTaskId=5 — in wrap-around, 65530 is "behind" 5
    // TASK_ID_GT(65530, 5) = TASK_ID_LT(5, 65530)
    //   = (int16_t)((uint16_t)5 - (uint16_t)65530) < 0
    //   = (int16_t)(5 - 65530) = (int16_t)(65536 + 5 - 65530) = (int16_t)(11) < 0
    //   = 11 < 0 = false
    // So GetHead should succeed
    TaskInfo task = MakeTask(65530U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);

    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(5U, &delTaskId, kStreamId), RT_ERROR_NONE);
    EXPECT_EQ(delTaskId, 65530U);
}

// --- Circular buffer wrap-around (head/tail indices) ---

TEST_F(StandardTaskQueueStrategyTest, CircularBufferWrapsAround)
{
    // Fill and drain repeatedly to force head/tail past buffer boundary
    for (int round = 0; round < 3; ++round) {
        for (uint16_t i = 0U; i < kQueueSize - 1U; ++i) {
            TaskInfo task = MakeTask(static_cast<uint16_t>(round * 10U + i));
            EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);
        }
        for (uint16_t i = 0U; i < kQueueSize - 1U; ++i) {
            uint16_t delTaskId = 0xFFFFU;
            EXPECT_EQ(strategy_.GetHead(100U, &delTaskId, kStreamId), RT_ERROR_NONE);
            EXPECT_EQ(delTaskId, static_cast<uint16_t>(round * 10U + i));
            const std::lock_guard<std::mutex> lock(mutex_);
            strategy_.PopHead(kStreamId);
        }
        EXPECT_TRUE(strategy_.IsEmpty());
    }
}

// --- Buffer stores task->id correctly (low 16 bits) ---

TEST_F(StandardTaskQueueStrategyTest, StoresTaskIdInBuffer)
{
    TaskInfo task = MakeTask(0x1234U);
    EXPECT_EQ(strategy_.Enqueue(&task, kStreamId), RT_ERROR_NONE);

    // Verify buffer contents directly (accessing private via #define private public)
    EXPECT_EQ(buffer_[0], static_cast<uint32_t>(0x1234U));

    // GetHead extracts low 16 bits via & 0xFFFF
    uint16_t delTaskId = 0xFFFFU;
    EXPECT_EQ(strategy_.GetHead(0x1234U, &delTaskId, kStreamId), RT_ERROR_NONE);
    EXPECT_EQ(delTaskId, 0x1234U);
}

// --- DumpState (just verify no crash) ---

TEST_F(StandardTaskQueueStrategyTest, DumpStateDoesNotCrash)
{
    strategy_.DumpState(kStreamId);

    TaskInfo task = MakeTask(1U);
    strategy_.Enqueue(&task, kStreamId);
    strategy_.DumpState(kStreamId);
}
