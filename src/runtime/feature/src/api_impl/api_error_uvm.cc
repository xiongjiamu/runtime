/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_error.hpp"
#include "osal.hpp"
#include "global_state_manager.hpp"

namespace cce {
namespace runtime {

rtError_t ApiErrorDecorator::MemManagedPrefetchAsync(const void* ptr, size_t size, rtMemManagedLocation location,
    uint32_t flags, Stream* const stream)
{
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(stream, RT_ERROR_STREAM_NULL);
    ZERO_RETURN_AND_MSG_OUTER(size);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((flags != 0), RT_ERROR_INVALID_VALUE, flags, "equal to 0");

    const rtError_t error = impl_->MemManagedPrefetchAsync(ptr, size, location, flags, stream);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_DRV_NOT_SUPPORT), error,
        "Memory prefetch async failed, ret=%d, size=%u, loc_type=%u, loc_id=%d.",
        static_cast<int32_t>(error), size, static_cast<uint32_t>(location.type), location.id);
    return error;
}

rtError_t ApiErrorDecorator::MemManagedPrefetchBatchAsync(const void** ptrs, size_t* sizes, size_t count,
    rtMemManagedLocation* prefetchLocs, size_t* prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags,
    Stream* const stream)
{
    NULL_PTR_RETURN_MSG_OUTER(ptrs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(sizes, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(prefetchLocs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(prefetchLocIdxs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(stream, RT_ERROR_STREAM_NULL);
    ZERO_RETURN_AND_MSG_OUTER(count);
    ZERO_RETURN_AND_MSG_OUTER(numPrefetchLocs);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((flags != 0), RT_ERROR_INVALID_VALUE, flags, "equal to 0");
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((numPrefetchLocs > count), RT_ERROR_INVALID_VALUE,
        numPrefetchLocs, "less than or equal to count");
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((prefetchLocIdxs[0] != 0), RT_ERROR_INVALID_VALUE,
        prefetchLocIdxs[0], "equal to 0");
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((prefetchLocIdxs[0] >= count), RT_ERROR_INVALID_VALUE,
        prefetchLocIdxs[0], "less than count");
    for (size_t idx = 0; idx < numPrefetchLocs; idx++) {
        COND_RETURN_OUT_ERROR_MSG_CALL((prefetchLocIdxs[idx] >= count), RT_ERROR_INVALID_VALUE,
            "elements in array prefetchLocIdxs should be less than count.");
        if (idx >= 1) {
            COND_RETURN_OUT_ERROR_MSG_CALL((prefetchLocIdxs[idx] <= prefetchLocIdxs[idx - 1]), RT_ERROR_INVALID_VALUE,
                "array prefetchLocIdxs should be sorted in ascending status.");
        }
    }

    const rtError_t error = impl_->MemManagedPrefetchBatchAsync(ptrs, sizes, count, prefetchLocs, prefetchLocIdxs,
        numPrefetchLocs, flags, stream);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_DRV_NOT_SUPPORT), error,
        "Memory prefetch batch async failed, ret=%d, sizes[0]=%u, loc[0].type=%u, loc[0].id=%d.",
        static_cast<int32_t>(error), sizes[0], static_cast<uint32_t>(prefetchLocs[0].type), prefetchLocs[0].id);
    return error;
}

}  // namespace runtime
}  // namespace cce
