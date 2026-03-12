/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_ARG_RECYCLE_MANAGER_HPP__
#define __CCE_RUNTIME_STREAM_ARG_RECYCLE_MANAGER_HPP__

#include <mutex>
#include "base.hpp"
#include "task_info_base.hpp"

namespace cce {
namespace runtime {

class StreamArgRecycleManager {
public:
    StreamArgRecycleManager() = default;
    ~StreamArgRecycleManager() = default;

    rtError_t Create(uint32_t size);
    void Destroy();

    bool IsInitialized() const { return list_ != nullptr; }
    bool HasPending() const { return head_ != tail_; }

    // Enqueue path — caller acquires lock, checks IsFull, fills TailEntry, then AdvanceTail
    std::unique_lock<std::mutex> AcquireLock() { return std::unique_lock<std::mutex>(mutex_); }
    bool IsFull() const { return ((tail_ + 1U) % size_) == head_; }
    uint16_t Head() const { return head_; }
    uint16_t Tail() const { return tail_; }
    RecycleArgs* TailEntry() { return list_[tail_]; }
    void AdvanceTail() { tail_ = (tail_ + 1U) % size_; }

    // Dequeue — self-locking, returns nullptr if empty
    RecycleArgs* Dequeue();

private:
    RecycleArgs **list_{nullptr};
    uint16_t size_{0U};
    uint16_t head_{0U};
    uint16_t tail_{0U};
    std::mutex mutex_;

    friend class Stream;  // For UT backward compatibility (-fno-access-control accesses)
};

}  // namespace runtime
}  // namespace cce

#endif  // __CCE_RUNTIME_STREAM_ARG_RECYCLE_MANAGER_HPP__
