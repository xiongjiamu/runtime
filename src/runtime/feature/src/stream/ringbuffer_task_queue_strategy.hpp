/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_STREAM_RINGBUFFER_TASK_QUEUE_STRATEGY_HPP
#define CCE_RUNTIME_STREAM_RINGBUFFER_TASK_QUEUE_STRATEGY_HPP

#include "task_queue_strategy.hpp"
#include "base.hpp"
#include "task_info.hpp"

namespace cce {
namespace runtime {

// David/Xpu ring-buffer public queue strategy.
// Extracted from DavidStream::AddTaskToList and DavidStream::StarsGetPublicTaskHead.
// XpuStream has identical behavior.
//
// Behavioral contract (MUST match DavidStream/XpuStream exactly):
// - Enqueue: ONLY tasks with needPostProc == true (postproc-only filtering)
// - GetHead: three-way position comparison using taskResTail:
//     tailTaskId < taskResTail  (scenario 1): ready if tailTaskId >= relTaskPos || relTaskPos > taskResTail
//     tailTaskId > taskResTail  (scenario 2): ready if relTaskPos <= tailTaskId && relTaskPos > taskResTail
//     tailTaskId == taskResTail (scenario 3): returns RT_ERROR_INVALID_VALUE
// - Returns RT_ERROR_STREAM_EMPTY when queue is empty
// - Lock acquired INSIDE Enqueue and GetHead
class RingBufferTaskQueueStrategy : public ITaskQueueStrategy {
public:
    RingBufferTaskQueueStrategy() = default;
    ~RingBufferTaskQueueStrategy() override = default;

    void Initialize(uint32_t *buffer, uint16_t size, std::mutex &mutex,
                    uint32_t &head, uint32_t &tail) override
    {
        buffer_ = buffer;
        size_ = size;
        mutex_ = &mutex;
        head_ = &head;
        tail_ = &tail;
    }

    // Extracted from DavidStream::AddTaskToList (stream_david.cc:442-458)
    // Original:
    //   if (tsk->needPostProc == true) {
    //       const std::lock_guard<std::mutex> stmLock(publicTaskMutex_);
    //       const uint32_t tail = (publicQueueTail_ + 1U) % taskPublicBuffSize_;
    //       COND_RETURN_WARN(publicQueueHead_ == tail, RT_ERROR_STREAM_FULL, ...);
    //       taskPublicBuff_[publicQueueTail_ % taskPublicBuffSize_] = tsk->id;
    //       publicQueueTail_ = tail;
    //   }
    //   return RT_ERROR_NONE;
    int32_t Enqueue(const TaskInfo *task, int32_t streamId) override
    {
        if (task->needPostProc != 1U) {
            return RT_ERROR_NONE;
        }
        const std::lock_guard<std::mutex> lock(*mutex_);
        const uint32_t newTail = (*tail_ + 1U) % static_cast<uint32_t>(size_);
        if (*head_ == newTail) {
            RT_LOG(RT_LOG_WARNING, "task public buff full, stream_id=%d, task_id=%hu, head=%u, tail=%u",
                streamId, task->id, *head_, *tail_);
            return RT_ERROR_STREAM_FULL;
        }
        buffer_[*tail_ % static_cast<uint32_t>(size_)] = task->id;
        *tail_ = newTail;
        RT_LOG(RT_LOG_INFO, "public task, stream_id=%d, task_id=%hu, task_type=%d (%s), head=%u, "
            "tail=%u", streamId, task->id, static_cast<int32_t>(task->type), task->typeName,
            *head_, *tail_);
        return RT_ERROR_NONE;
    }

    // Extracted from DavidStream::StarsGetPublicTaskHead (stream_david.cc:540-583)
    // Three-way comparison: tailTaskId vs taskResTail (set via SetTaskResTail before call)
    //
    // Scenario 1 (tailTaskId < taskResTail):
    //   Ready if tailTaskId >= relTaskPos || relTaskPos > taskResTail
    // Scenario 2 (tailTaskId > taskResTail):
    //   Ready if relTaskPos <= tailTaskId && relTaskPos > taskResTail
    // Scenario 3 (tailTaskId == taskResTail):
    //   Returns RT_ERROR_INVALID_VALUE (active control flow — recyclers set earlyBreakFlag)
    int32_t GetHead(uint16_t tailTaskId, uint16_t *delTaskId, int32_t streamId) override
    {
        const std::lock_guard<std::mutex> lock(*mutex_);
        if (*head_ != *tail_) {
            const uint32_t fixTaskPos = buffer_[*head_];
            const uint16_t relTaskPos = static_cast<uint16_t>(fixTaskPos & 0xFFFFU);
            if (tailTaskId < taskResTail_) {
                if (tailTaskId >= relTaskPos || relTaskPos > taskResTail_) {
                    *delTaskId = relTaskPos;
                    return RT_ERROR_NONE;
                }
                RT_LOG(RT_LOG_DEBUG, "relTask is not executed in scenario 1, stream_id=%d, tailTaskId=%u, "
                    "relTaskPos=%u, publicHead=%u, publicTail=%u, taskResTail=%u.",
                    streamId, tailTaskId, relTaskPos, *head_, *tail_, taskResTail_);
                return RT_ERROR_STREAM_INVALID;
            } else if (tailTaskId > taskResTail_) {
                if (relTaskPos <= tailTaskId && relTaskPos > taskResTail_) {
                    *delTaskId = relTaskPos;
                    return RT_ERROR_NONE;
                }
                RT_LOG(RT_LOG_DEBUG, "relTask is not executed in scenario 2, stream_id=%d, tailTaskId=%u, "
                    "relTaskPos=%u, publicHead=%u, publicTail=%u, taskResTail=%u.",
                    streamId, tailTaskId, relTaskPos, *head_, *tail_, taskResTail_);
                return RT_ERROR_STREAM_INVALID;
            } else {
                // no operation
            }

            RT_LOG(RT_LOG_ERROR, "tailTaskId[%u] == taskResTail[%u] is invalid, stream_id=%d, "
                "publicHead=%u, publicTail=%u, taskResTail=%u.",
                tailTaskId, taskResTail_, streamId, *head_, *tail_, taskResTail_);
            return RT_ERROR_INVALID_VALUE;
        } else {
            // no operation
        }
        RT_LOG(RT_LOG_DEBUG, "public task list null, stream_id=%d, tailTaskId=%u, publicHead=%u, "
            "publicTail=%u, taskResTail=%u",
            streamId, static_cast<uint32_t>(tailTaskId), *head_, *tail_, taskResTail_);
        return RT_ERROR_STREAM_EMPTY;
    }

    // Advance head after successful dequeue.
    // Caller MUST hold mutex_ (called within locked section).
    void PopHead(int32_t streamId) override
    {
        static_cast<void>(streamId);
        *head_ = (*head_ + 1U) % static_cast<uint32_t>(size_);
    }

    bool IsEmpty() const override
    {
        return *head_ == *tail_;
    }

    void DumpState(int32_t streamId) const override
    {
        RT_LOG(RT_LOG_INFO, "RingBufferTaskQueueStrategy: stream_id=%d, head=%u, tail=%u, size=%hu, "
            "taskResTail=%u", streamId, *head_, *tail_, size_, taskResTail_);
    }

    // Extracted from DavidStream::DavidUpdatePublicQueue (stream_david.cc:589-605)
    // Original:
    //   const std::lock_guard<std::mutex> stmLock(publicTaskMutex_);
    //   if (publicQueueHead_ != publicQueueTail_) {
    //       const uint32_t fixTaskPos = taskPublicBuff_[publicQueueHead_];
    //       const uint16_t relTaskPos = static_cast<uint16_t>(fixTaskPos & 0xFFFFU);
    //       publicQueueHead_ = ((publicQueueHead_ + 1U) % taskPublicBuffSize_);
    //       finishTaskId_ = relTaskPos;  // caller sets finishTaskId_, not strategy
    //   }
    int32_t PopFront(uint16_t *taskId, int32_t streamId) override
    {
        const std::lock_guard<std::mutex> lock(*mutex_);
        if (*head_ != *tail_) {
            const uint32_t fixTaskPos = buffer_[*head_];
            const uint16_t relTaskPos = static_cast<uint16_t>(fixTaskPos & 0xFFFFU);
            *head_ = (*head_ + 1U) % static_cast<uint32_t>(size_);
            *taskId = relTaskPos;
            RT_LOG(RT_LOG_DEBUG, "public task list update, stream_id=%d, taskId=%u, head=%u, tail=%u",
                streamId, relTaskPos, *head_, *tail_);
            return RT_ERROR_NONE;
        }
        RT_LOG(RT_LOG_DEBUG, "public task list null, stream_id=%d, head=%u, tail=%u",
            streamId, *head_, *tail_);
        return RT_ERROR_STREAM_EMPTY;
    }

    // David/Xpu-specific: set taskResTail for three-way comparison.
    // Called by recycler before GetHead, sourced from TaskResManageDavid::GetTaskPosTail().
    void SetTaskResTail(uint32_t taskResTail) override
    {
        taskResTail_ = taskResTail;
    }

private:
    uint32_t *buffer_{nullptr};
    uint16_t size_{0};
    std::mutex *mutex_{nullptr};
    uint32_t *head_{nullptr};
    uint32_t *tail_{nullptr};
    uint32_t taskResTail_{0U};
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_STREAM_RINGBUFFER_TASK_QUEUE_STRATEGY_HPP
