/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_API_UVM_HPP
#define CCE_RUNTIME_API_UVM_HPP

#include "runtime/rt.h"
#include "base.hpp"
#include "runtime.hpp"
#include "event.hpp"
#include "model.hpp"
#include "label.hpp"
#include "api.hpp"

namespace cce {
namespace runtime {

// Runtime interface
class ApiUvm {
public:
    ApiUvm() = default;
    virtual ~ApiUvm() = default;

    ApiUvm(const ApiUvm &) = delete;
    ApiUvm &operator=(const ApiUvm &) = delete;
    ApiUvm(ApiUvm &&) = delete;
    ApiUvm &operator=(ApiUvm &&) = delete;

    // Get ApiUvm instance.
    static ApiSoma *Instance();

    // UVM API
    virtual rtError_t MemManagedPrefetchAsync(const void* ptr, size_t size, rtMemManagedLocation location,
        uint32_t flags, Stream* const stream) = 0;
    virtual rtError_t MemManagedPrefetchBatchAsync(const void** ptrs, size_t* sizes, size_t count,
        rtMemManagedLocation* prefetchLocs, size_t* prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags,
        Stream* const stream) = 0;

};
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_UVM_HPP