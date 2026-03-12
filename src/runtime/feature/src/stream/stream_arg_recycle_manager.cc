/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream_arg_recycle_manager.hpp"

namespace cce {
namespace runtime {

rtError_t StreamArgRecycleManager::Create(uint32_t size)
{
    list_ = new (std::nothrow) RecycleArgs *[size]{};
    if (list_ == nullptr) {
        RT_LOG(RT_LOG_ERROR, "new arg handle list failed");
        return RT_ERROR_MEMORY_ALLOCATION;
    }
    size_ = size;
    for (uint32_t i = 0U; i < size; i++) {
        list_[i] = new (std::nothrow) RecycleArgs();
        if (list_[i] == nullptr) {
            size_ = i;
            RT_LOG(RT_LOG_ERROR, "new recycle args failed");
            return RT_ERROR_MEMORY_ALLOCATION;
        }
        list_[i]->argHandle = nullptr;
        list_[i]->mixDescBuf = nullptr;
    }

    return RT_ERROR_NONE;
}

void StreamArgRecycleManager::Destroy()
{
    if (list_ == nullptr) {
        return;
    }

    for (uint32_t i = 0U; i < static_cast<uint32_t>(size_); i++) {
        DELETE_O(list_[i]);
    }

    DELETE_A(list_);
}

RecycleArgs* StreamArgRecycleManager::Dequeue()
{
    if (list_ == nullptr) {
        return nullptr;
    }

    const std::unique_lock<std::mutex> lk(mutex_);
    if (head_ == tail_) {
        return nullptr;
    }

    /* update the queue head */
    RecycleArgs *recycleArgs = *(list_ + head_);
    head_ = (head_ + 1U) % size_;

    return recycleArgs;
}

}  // namespace runtime
}  // namespace cce
