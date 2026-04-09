/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_STREAM_ARG_RECYCLE_QUEUE_HPP
#define CCE_RUNTIME_STREAM_ARG_RECYCLE_QUEUE_HPP

#include <mutex>
#include "base.hpp"
#include "task_info.hpp"

namespace cce {
namespace runtime {
class StreamArgRecycleQueue : public NoCopy {
public:
    StreamArgRecycleQueue() = default;
    ~StreamArgRecycleQueue() = default;

    rtError_t Create(uint32_t size)
    {
        list_ = new (std::nothrow) RecycleArgs *[size]{};
        if (list_ == nullptr) {
            RT_LOG(RT_LOG_ERROR, "new arg handle list failed");
            return RT_ERROR_MEMORY_ALLOCATION;
        }
        size_ = static_cast<uint16_t>(size);
        for (uint32_t i = 0U; i < size; i++) {
            list_[i] = new (std::nothrow) RecycleArgs();
            if (list_[i] == nullptr) {
                size_ = static_cast<uint16_t>(i);
                RT_LOG(RT_LOG_ERROR, "new recycle args failed");
                return RT_ERROR_MEMORY_ALLOCATION;
            }
            list_[i]->argHandle = nullptr;
            list_[i]->mixDescBuf = nullptr;
        }
        return RT_ERROR_NONE;
    }

    void Destroy(uint32_t size)
    {
        if (list_ == nullptr) {
            return;
        }
        const uint32_t actualSize = (size_ < size) ? size_ : static_cast<uint16_t>(size);
        for (uint32_t i = 0U; i < actualSize; i++) {
            DELETE_O(list_[i]);
        }
        DELETE_A(list_);
        size_ = 0U;
        head_ = 0U;
        tail_ = 0U;
    }

    template <typename FillFn>
    bool Push(FillFn fill)
    {
        if (list_ == nullptr) {
            return false;
        }

        const std::unique_lock<std::mutex> lk(lock_);
        if (((tail_ + 1U) % size_) == head_) {
            RT_LOG(RT_LOG_DEBUG, "arg handle list is full, head=%hu, tail=%hu", head_, tail_);
            return false;
        }

        RecycleArgs *recycleArgs = *(list_ + tail_);
        fill(*recycleArgs);
        tail_ = (tail_ + 1U) % size_;
        return true;
    }

    RecycleArgs *Pop()
    {
        if (list_ == nullptr) {
            return nullptr;
        }

        const std::unique_lock<std::mutex> lk(lock_);
        if (head_ == tail_) {
            return nullptr;
        }

        RecycleArgs *recycleArgs = *(list_ + head_);
        head_ = (head_ + 1U) % size_;
        return recycleArgs;
    }

    bool HasPending() const
    {
        if (list_ == nullptr) {
            return false;
        }
        const std::unique_lock<std::mutex> lk(lock_);
        return head_ != tail_;
    }

private:
    RecycleArgs **list_{nullptr};
    uint16_t size_{0U};
    uint16_t head_{0U};
    uint16_t tail_{0U};
    mutable std::mutex lock_;
};
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_STREAM_ARG_RECYCLE_QUEUE_HPP
