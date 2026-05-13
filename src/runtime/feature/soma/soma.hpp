/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_SOMA_HPP
#define CCE_RUNTIME_SOMA_HPP
#include "stream_mem_pool.hpp"

namespace cce {
namespace runtime {

class SomaApi {
public:
    static rtError_t CreateMemPool(rtMemPoolProps &poolProps, size_t totalSize, SegmentManager *&retMemPool);
    static rtError_t CheckMemPool(SegmentManager *memPool);
    static rtError_t DestroyMemPool(SegmentManager *memPool);
    static rtError_t DestroyMemPoolDriverResource(SegmentManager *memPool);
    static void FinalizeMemPoolDestroy(SegmentManager *memPool);
    static rtError_t QueryMemPoolTrimUsage(SegmentManager *memPool, uint64_t &poolBusySize, uint64_t &poolReservedSize);
    static rtError_t TrimMemPoolDriverResource(SegmentManager *memPool, uint64_t minBytesToKeep,
        uint64_t poolBusySize, uint64_t poolFreeSize, uint64_t &trimmedSize);
    static rtError_t FinalizeMemPoolTrim(SegmentManager *memPool, uint64_t trimmedSize);
    static rtError_t AllocateSegmentFromMemPool(SegmentManager *memPool, uint64_t size, int32_t streamId,
        ReuseFlag &flag, Segment *&seg);
    static void FinalizeMemPoolAlloc(void **ptr, Segment *seg);
    static rtError_t LookupMemPoolByPtr(void *ptr, SegmentManager *&memPool, uint64_t &rawPtr);
    static rtError_t ReleaseSegmentToMemPool(SegmentManager *memPool, uint64_t rawPtr, bool forceFree);
    static rtError_t AllocFromMemPool(void **ptr, uint64_t size, rtMemPool_t memPool, int32_t streamId, ReuseFlag &flag);
 	static rtError_t FreeToMemPool(void *ptr, bool forceFree = false);
    static rtError_t MemPoolTrimTo(rtMemPool_t memPool, uint64_t minBytesToKeep);
    static rtError_t MemPoolTrimImplicit(bool includeGraphPool);
    static rtError_t StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps);
    static rtError_t StreamMemPoolDestroy(const rtMemPool_t memPool);
    static rtError_t StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);
    static rtError_t StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);
    static bool InMemPoolRegion(void * const ptr);
    static SegmentManager* FindMemPoolByPtr(void * const ptr);
    static rtError_t MemPoolFreeSync(void* const ptr);
};


}  // namespace runtime
}  // namespace cce
#endif  // CCE_RUNTIME_SOMA_HPP
