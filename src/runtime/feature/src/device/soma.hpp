/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 * Description: Stream Ordered Memory Allocator
 */
 
#ifndef SOMA_HPP
#define SOMA_HPP
 
#include "stream_mem_pool.hpp"
 
namespace cce {
namespace runtime {
 
class SomaApi {
public:
    static rtError_t CreateMemPool(rtMemPoolProps &poolProps, size_t totalSize, SegmentManager *&retMemPool);
    static rtError_t CheckMemPool(SegmentManager *memPool);
    static rtError_t DestroyMemPool(SegmentManager *memPool);
 
    static rtError_t AllocFromMemPool(void **ptr, uint64_t size, rtMemPool_t memPool, int32_t streamId, ReuseFlag &flag);
    static rtError_t FreeToMemPool(void *ptr);
    static rtError_t MemPoolTrimTo(rtMemPool_t memPool, uint64_t minBytesToKeep);
    static rtError_t MemPoolTrimImplicit(bool includeGraphPool);

    static rtError_t StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps);
    static rtError_t StreamMemPoolDestroy(const rtMemPool_t memPool);
    static rtError_t StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);
    static rtError_t StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);
 
    static SegmentManager* FindMemPoolByPtr(void *ptr);
private:
    // static std::unique_ptr<Driver> drv_;
};
 
}  // namespace runtime
}  // namespace cce
#endif  // SOMA_HPP