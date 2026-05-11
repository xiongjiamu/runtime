/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "memory_pool_manager.hpp"

#include "device.hpp"
#include "driver.hpp"
#include "memory_pool.hpp"
#include "error_message_manage.hpp"

namespace cce {
namespace runtime {

MemoryPoolManager::MemoryPoolManager(Device *dev, int32_t initialPoolsNum) : NoCopy(), device_(dev),
    driver_(dev->Driver_()), numPools_(initialPoolsNum)
{
}

TIMESTAMP_EXTERN(ReleaseMemoryPoolManager);
MemoryPoolManager::~MemoryPoolManager() noexcept
{
    TearDown();
    driver_ = nullptr;
    device_ = nullptr;
}

void MemoryPoolManager::TearDown() noexcept
{
    RT_LOG(RT_LOG_DEBUG, "~MemoryPoolManager release device memory, size=%u.", pools_.size());
    TIMESTAMP_BEGIN(ReleaseMemoryPoolManager);
    ReleaseOwnedPools();
    TIMESTAMP_END(ReleaseMemoryPoolManager);
}
rtError_t MemoryPoolManager::Init()
{
    rtError_t error = RT_ERROR_NONE;
    MemoryPool *mPool = nullptr;
    for (int32_t i = 0; i < numPools_; ++i) {
        error = CreateInitialMemoryPool(mPool);
        COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM, error != RT_ERROR_NONE, MEMORY_POOL_FREE,
            error, RT_ERROR_MEMORY_ALLOCATION, "allocate device memory failed.");
        pools_.push_back(mPool);
        mPool = nullptr;
    }
    return error;
MEMORY_POOL_FREE:
    RollbackInitializedPools(mPool);
    return error;
}

void* MemoryPoolManager::Allocate(const size_t size, const bool readOnly)
{
    // 超出2M
    if (size == 0 || (size > POOL_SIZE_2M)) {
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    void *block = AllocateFromExistingPool(size, readOnly);
    if (block != nullptr) {
        return block;
    }

    return AllocateFromNewlyAddedPool(size, readOnly);
}

TIMESTAMP_EXTERN(MemoryPoolManagerRelease);
void MemoryPoolManager::Release(void* ptr, size_t size)
{
    TIMESTAMP_BEGIN(MemoryPoolManagerRelease);
    std::lock_guard<std::mutex> lock(mutex_);
    MemoryPool *pool = FindContainingPool(ptr);
    if (pool != nullptr) {
        ReleaseToContainingPool(pool, ptr, size);
        FinalizePoolRelease(ptr, size);
        TIMESTAMP_END(MemoryPoolManagerRelease);
        return;
    }
}

rtError_t MemoryPoolManager::AddMemoryPool(const bool readOnly)
{
    rtError_t error = RT_ERROR_NONE;
    MemoryPool *pool = nullptr;
    error = CreateAdditionalMemoryPool(readOnly, pool);
    COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM, error != RT_ERROR_NONE, MEMORY_POOL_FREE,
            error, RT_ERROR_MEMORY_ALLOCATION, "allocate device memory failed.");
    pools_.push_back(pool);
    ++numPools_;
    return RT_ERROR_NONE;
MEMORY_POOL_FREE:
    RollbackAdditionalMemoryPool(pool);
    return error;
}

rtError_t MemoryPoolManager::CreateInitialMemoryPool(MemoryPool *&pool)
{
    pool = new (std::nothrow) MemoryPool(device_, true);
    NULL_PTR_RETURN(pool, RT_ERROR_MEMORY_ALLOCATION);
    return pool->Init();
}

rtError_t MemoryPoolManager::CreateAdditionalMemoryPool(const bool readOnly, MemoryPool *&pool)
{
    pool = new (std::nothrow) MemoryPool(device_, readOnly);
    NULL_PTR_RETURN(pool, RT_ERROR_MEMORY_ALLOCATION);
    return pool->Init();
}

void MemoryPoolManager::RollbackInitializedPools(MemoryPool *pool) noexcept
{
    DELETE_O(pool);
    for (auto &createdPool : pools_) {
        DELETE_O(createdPool);
    }
    pools_.clear();
    numPools_ = 0;
}

void MemoryPoolManager::RollbackAdditionalMemoryPool(MemoryPool *pool) noexcept
{
    DELETE_O(pool);
}

void *MemoryPoolManager::AllocateFromExistingPool(size_t size, bool readOnly)
{
    for (auto pool : pools_) {
        if (readOnly == pool->GetReadOnlyFlag()) {
            void* block = pool->Allocate(size);
            if (block != nullptr) {
                LogSuccessfulPoolAllocation(pool, size, readOnly);
                return block;
            }
        }
    }
    return nullptr;
}

void MemoryPoolManager::LogSuccessfulPoolAllocation(MemoryPool *pool, size_t size, bool readOnly) const
{
    RT_LOG(RT_LOG_DEBUG,
        "drv devId=%u, alloc size=%u, pool=%#" PRIx64 ", addr=%#" PRIx64 ", readOnly=%d.",
        device_->Id_(), size, pool, pool->GetAddr(), readOnly);
}

void *MemoryPoolManager::AllocateFromNewlyAddedPool(size_t size, bool readOnly)
{
    // 没有可用的内存池，创建一个新的内存池
    const rtError_t error = AddMemoryPool(readOnly);
    if (error != RT_ERROR_NONE) {
        return nullptr;
    }
    return pools_.back()->Allocate(size);  // 使用刚刚添加的池
}

bool MemoryPoolManager::Contains(void* ptr)
{
    return FindContainingPool(ptr) != nullptr;
}

void MemoryPoolManager::CheckAndReleasePools()
{
    int32_t freePoolCount = CountFreePools();
    // 如果空闲池数量超过阈值，则释放多余的池
    if (freePoolCount > maxFreePools_) {
        ReleaseExtraFreePools(freePoolCount);
    }
}

int32_t MemoryPoolManager::CountFreePools() const
{
    int32_t freePoolCount = 0;
    for (auto &pool : pools_) {
        if (pool->GetUsedSize() == 0) {
            ++freePoolCount;
        }
    }
    return freePoolCount;
}

void MemoryPoolManager::ReleaseExtraFreePools(int32_t &freePoolCount)
{
    auto it = pools_.cbegin();
    while ((it != pools_.cend()) && (freePoolCount > maxFreePools_)) {
        if ((*it)->GetUsedSize() == 0) {
            delete *it;
            it = pools_.erase(it);  // 从向量中移除并释放内存池
            --freePoolCount;
            --numPools_;
        } else {
            ++it;
        }
    }
}

void MemoryPoolManager::ReleaseOwnedPools() noexcept
{
    for (auto &pool : pools_) {
        DELETE_O(pool);
    }
    pools_.clear();
    numPools_ = 0;
}

void MemoryPoolManager::ReleaseToContainingPool(MemoryPool *pool, void *ptr, size_t size)
{
    pool->Release(ptr, size);
}

void MemoryPoolManager::FinalizePoolRelease(void *ptr, size_t size)
{
    RT_LOG(RT_LOG_DEBUG, "release device memory, ptr=%#" PRIx64 ", size=%u.", ptr, size);
    CheckAndReleasePools();
}

MemoryPool *MemoryPoolManager::FindContainingPool(void *ptr)
{
    for (auto pool : pools_) {
        if (pool->Contains(ptr)) {
            return pool;
        }
    }
    return nullptr;
}

const MemoryPool *MemoryPoolManager::FindContainingPool(void *ptr) const
{
    for (auto pool : pools_) {
        if (pool->Contains(ptr)) {
            return pool;
        }
    }
    return nullptr;
}

std::mutex *MemoryPoolManager::GetMemoryPoolAdviseMutex(void *ptr)
{
    MemoryPool *pool = FindContainingPool(ptr);
    if (pool != nullptr) {
        RT_LOG(RT_LOG_DEBUG, "drv device_id=%u, pool=%#" PRIx64 ", addr=%#" PRIx64 ", ptr=%#" PRIx64 "",
            device_->Id_(), pool, pool->GetAddr(), ptr);
        return pool->GetMemoryPoolAdviseMutex();
    }

    RT_LOG(RT_LOG_DEBUG, "drv device_id=%u, ptr=%#" PRIx64 "", device_->Id_(), ptr);
    return nullptr;
}

const void *MemoryPoolManager::GetMemoryPoolBaseAddr(void *ptr)
{
    const MemoryPool *pool = FindContainingPool(ptr);
    if (pool != nullptr) {
        RT_LOG(RT_LOG_DEBUG, "drv device_id=%u, pool=%#" PRIx64 ", addr=%#" PRIx64 ", ptr=%#" PRIx64 "",
            device_->Id_(), pool, pool->GetAddr(), ptr);
        return pool->GetAddr();
    }

    RT_LOG(RT_LOG_DEBUG, "drv device_id=%u, ptr=%#" PRIx64 "", device_->Id_(), ptr);
    return nullptr;
}

}  // namespace runtime
}  // namespace cce
