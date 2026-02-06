/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_STREAM_STANDARD_TASK_QUEUE_STRATEGY_HPP
#define CCE_RUNTIME_STREAM_STANDARD_TASK_QUEUE_STRATEGY_HPP

#include "task_queue_strategy.hpp"
#include "base.hpp"
#include "task_info.hpp"
#include "pool.hpp"

namespace cce {
namespace runtime {

// Standard (Stars) public queue strategy.
// Extracted from Stream::AddTaskToList and Stream::StarsGetPublicTaskHead.
//
// Behavioral contract (MUST match Stream base class exactly):
// - Enqueue: all tasks (no filtering), stores task->id
// - GetHead: uses TASK_ID_GT (int16 wrap-around) comparison
// - Returns RT_ERROR_STREAM_INVALID when head task is beyond tailTaskId
// - Returns RT_ERROR_STREAM_EMPTY when queue is empty
// - Lock acquired INSIDE Enqueue and GetHead
class StandardTaskQueueStrategy : public ITaskQueueStrategy {
public:
    StandardTaskQueueStrategy() = default;
    ~StandardTaskQueueStrategy() override = default;

    void Initialize(uint32_t *buffer, uint16_t size, std::mutex &mutex,
                    uint32_t &head, uint32_t &tail) override
    {
        buffer_ = buffer;
        size_ = size;
        mutex_ = &mutex;
        head_ = &head;
        tail_ = &tail;
    }

    // Extracted from Stream::AddTaskToList (public queue path, stream.cc:1926-1932)
    // Original:
    //   const std::lock_guard<std::mutex> stmLock(publicTaskMutex_);
    //   COND_RETURN_WARN(taskHead_ == ((taskTail_ + 1U) % taskPublicBuffSize_), RT_ERROR_STREAM_FULL, ...);
    //   taskPublicBuff_[taskTail_ % taskPublicBuffSize_] = tsk->id;
    //   taskTail_ = ((taskTail_ + 1U) % taskPublicBuffSize_);
    int32_t Enqueue(const TaskInfo *task, int32_t streamId) override
    {
        const std::lock_guard<std::mutex> lock(*mutex_);
        if (*head_ == ((*tail_ + 1U) % static_cast<uint32_t>(size_))) {
            RT_LOG(RT_LOG_WARNING, "task public buff full, stream_id=%d, task_id=%hu, tail=%u",
                streamId, task->id, *tail_);
            return RT_ERROR_STREAM_FULL;
        }
        buffer_[*tail_ % static_cast<uint32_t>(size_)] = task->id;
        *tail_ = (*tail_ + 1U) % static_cast<uint32_t>(size_);
        return RT_ERROR_NONE;
    }

    // Extracted from Stream::StarsGetPublicTaskHead (non-bind path, stream.cc:3199-3217)
    // Original:
    //   const std::lock_guard<std::mutex> stmLock(publicTaskMutex_);
    //   if (taskHead_ != taskTail_) {
    //       const uint32_t fixTaskId = taskPublicBuff_[taskHead_ % taskPublicBuffSize_];
    //       const uint16_t relTaskId = static_cast<uint16_t>(fixTaskId & 0xFFFFU);
    //       if (TASK_ID_GT(relTaskId, tailTaskId)) { return RT_ERROR_STREAM_INVALID; }
    //       *delTaskId = relTaskId;
    //       return RT_ERROR_NONE;
    //   } else { return RT_ERROR_STREAM_EMPTY; }
    int32_t GetHead(uint16_t tailTaskId, uint16_t *delTaskId, int32_t streamId) override
    {
        const std::lock_guard<std::mutex> lock(*mutex_);
        if (*head_ != *tail_) {
            const uint32_t fixTaskId = buffer_[*head_ % static_cast<uint32_t>(size_)];
            const uint16_t relTaskId = static_cast<uint16_t>(fixTaskId & 0xFFFFU);
            if (TASK_ID_GT(relTaskId, tailTaskId)) {
                RT_LOG(RT_LOG_DEBUG, "delTaskId is larger than tailTaskId, stream_id=%d, tailTaskId=%u, "
                    "relTaskId=%u, head=%u, tail=%u",
                    streamId, static_cast<uint32_t>(tailTaskId), static_cast<uint32_t>(relTaskId), *head_, *tail_);
                return RT_ERROR_STREAM_INVALID;
            }
            *delTaskId = relTaskId;
            return RT_ERROR_NONE;
        }
        RT_LOG(RT_LOG_DEBUG, "public task list null, stream_id=%d, task_id=%u, head=%u, tail=%u",
            streamId, static_cast<uint32_t>(tailTaskId), *head_, *tail_);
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
        RT_LOG(RT_LOG_INFO, "StandardTaskQueueStrategy: stream_id=%d, head=%u, tail=%u, size=%hu",
            streamId, *head_, *tail_, size_);
    }

private:
    uint32_t *buffer_{nullptr};
    uint16_t size_{0};
    std::mutex *mutex_{nullptr};
    uint32_t *head_{nullptr};
    uint32_t *tail_{nullptr};
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_STREAM_STANDARD_TASK_QUEUE_STRATEGY_HPP
