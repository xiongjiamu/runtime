/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_STREAM_TASK_QUEUE_STRATEGY_HPP
#define CCE_RUNTIME_STREAM_TASK_QUEUE_STRATEGY_HPP

#include <cstdint>
#include <mutex>

namespace cce {
namespace runtime {

struct tagTaskInfoStru;
typedef struct tagTaskInfoStru TaskInfo;

// Interface for public queue management strategies.
// Encapsulates the enqueue/dequeue algorithms that differ between Stars (Standard)
// and David/Xpu (RingBuffer) platforms.
//
// Design principles:
// - NO Stream* back-pointer — strategy is decoupled from Stream
// - Buffer + size + mutex + head/tail passed at Initialize — strategy uses caller's indices
// - Head/tail are external references — no index divergence with non-strategy code paths
// - Mutex passed by reference — lock acquired INSIDE Enqueue/GetHead (preserves current behavior)
// - streamId passed per-call for logging — no stored context
class ITaskQueueStrategy {
public:
    virtual ~ITaskQueueStrategy() = default;

    // Initialize with external buffer, size, mutex, and head/tail index references.
    // Strategy does NOT own indices — it operates on the caller's head/tail fields
    // so that all code (strategy and non-strategy paths) sees consistent state.
    virtual void Initialize(uint32_t *buffer, uint16_t size, std::mutex &mutex,
                            uint32_t &head, uint32_t &tail) = 0;

    // Enqueue a task into the public queue.
    // Lock is acquired INSIDE this method.
    // Returns RT_ERROR_STREAM_FULL if queue is full, RT_ERROR_NONE on success.
    virtual int32_t Enqueue(const TaskInfo *task, int32_t streamId) = 0;

    // Get next task ID to dequeue (does NOT pop — caller must call PopHead after processing).
    // Lock is acquired INSIDE this method.
    // tailTaskId: completion marker for comparison
    // delTaskId: output — the task ID at queue head
    // Returns RT_ERROR_NONE if a task is available,
    //         RT_ERROR_STREAM_EMPTY if queue is empty,
    //         RT_ERROR_STREAM_INVALID if head task is beyond tailTaskId,
    //         RT_ERROR_INVALID_VALUE for David/Xpu equality guard.
    virtual int32_t GetHead(uint16_t tailTaskId, uint16_t *delTaskId, int32_t streamId) = 0;

    // Advance head pointer after successful dequeue.
    // Caller MUST hold the mutex when calling this.
    virtual void PopHead(int32_t streamId) = 0;

    // Check if queue is empty (head == tail).
    virtual bool IsEmpty() const = 0;

    // DFX: dump queue state for diagnostics.
    virtual void DumpState(int32_t streamId) const = 0;

    // Unconditional peek-and-pop: returns head task ID and advances head.
    // Lock is acquired INSIDE this method.
    // Used by DavidUpdatePublicQueue (David/Xpu recycler path).
    // Returns RT_ERROR_NONE with task ID in *taskId, or RT_ERROR_STREAM_EMPTY if queue is empty.
    // Default returns RT_ERROR_STREAM_EMPTY (Stars never calls DavidUpdatePublicQueue).
    virtual int32_t PopFront(uint16_t *taskId, int32_t streamId)
    {
        static_cast<void>(taskId);
        static_cast<void>(streamId);
        return 0x07030008;  // RT_ERROR_STREAM_EMPTY
    }

    // David/Xpu-specific: set taskResTail for three-way comparison.
    // Default is no-op for Standard strategy.
    virtual void SetTaskResTail(uint32_t taskResTail) { static_cast<void>(taskResTail); }
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_STREAM_TASK_QUEUE_STRATEGY_HPP
