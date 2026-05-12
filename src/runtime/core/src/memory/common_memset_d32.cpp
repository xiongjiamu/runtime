/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "common_memset_d32.h"
#include "rt_simd_memsetd32.h"
#include "api_impl_david.hpp"
#include "api_impl.hpp"
#include "api.hpp"
#include "memcpy_c.hpp"

namespace cce {
namespace runtime {

rtError_t MemsetD32OnHost(void* dst, uint64_t destMax, uint32_t value, uint64_t count) {
    (void)destMax; // 边界检查已在调用方完成
    uint32_t* dstPtr = static_cast<uint32_t*>(dst);
    RT_LOG(RT_LOG_DEBUG, "MemsetD32OnHost: dst=%p, count=%zu, value=0x%x", dst, count, value);
    MemsetD32Optimized(dstPtr, value, count);
    return RT_ERROR_NONE;
}

static rtError_t MemsetD32OnDeviceSingleBlock(void* dst, uint64_t destMax, uint32_t value, uint64_t curCount,
                                    uint64_t doneBytes, Stream* stm, bool isAsync, Device* device)
{
    uint64_t curBytes = curCount * sizeof(uint32_t);
    
    // 检查剩余空间
    if (doneBytes + curBytes > destMax) {
        RT_LOG(RT_LOG_ERROR, "Buffer overflow: doneBytes=%" PRIu64 ", curBytes=%" PRIu64 ", destMax=%" PRIu64,
               doneBytes, curBytes, destMax);
        return RT_ERROR_INVALID_VALUE;
    }
    
    // 分配临时内存
    void* tempHostBuf = nullptr;
    rtError_t allocError = device->Driver_()->HostMemAlloc(
        &tempHostBuf, curBytes, device->Id_(), 0, 0);
    if (allocError != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to allocate temp host memory for block, size=%" PRIu64 ", error=%#x",
               curBytes, allocError);
        return allocError;
    }

    uint32_t* tempPtr = static_cast<uint32_t*>(tempHostBuf);
    MemsetD32Optimized(tempPtr, value, curCount);

    // 拷贝到目标设备
    rtError_t copyError = RT_ERROR_NONE;
    if (isAsync) {
        uint64_t realSize = 0;
        std::shared_ptr<void> tempHostBufGuard(tempHostBuf,
            [device](void* ptr) { device->Driver_()->HostMemFree(ptr); });
        copyError = MemcopyAsync(static_cast<char*>(dst) + doneBytes, destMax - doneBytes, tempHostBuf,
            curBytes, RT_MEMCPY_HOST_TO_DEVICE, stm, &realSize, tempHostBufGuard);
    } else {
        copyError = device->Driver_()->MemCopySync(static_cast<char*>(dst) + doneBytes, destMax - doneBytes,
            tempHostBuf, curBytes, RT_MEMCPY_HOST_TO_DEVICE);
        device->Driver_()->HostMemFree(tempHostBuf);
    }
    
    if (copyError != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Memory copy failed for block, error=%#x", copyError);
        return copyError;
    }
    return RT_ERROR_NONE;
}

rtError_t MemsetD32OnDevice(void* dst, uint64_t destMax, uint32_t value,
                            uint64_t count, Stream* stm, bool isAsync)
{
    // 动态获取块大小（与 MemcpyAsync 保持一致）
    uint64_t blockBytes = CalculateMemcpyAsyncSingleMaxSize(RT_MEMCPY_HOST_TO_DEVICE);
    const uint64_t blockCount = blockBytes / sizeof(uint32_t);

    Context* curCtx = Runtime::Instance()->CurrentContext();
    Device* device = curCtx->Device_();

    RT_LOG(RT_LOG_DEBUG, "MemsetD32OnDevice: using block size=%" PRIu64 " bytes (%" PRIu64 " elements), total count=%" PRIu64,
           blockBytes, blockCount, count);

    uint64_t remainingCount = count;
    uint64_t doneBytes = 0;
    uint64_t totalBytes = count * sizeof(uint32_t);
    
    // 校验总大小是否超过 destMax
    if (totalBytes > destMax) {
        RT_LOG(RT_LOG_ERROR, "Total size exceeds destMax: totalBytes=%" PRIu64 ", destMax=%" PRIu64,
               totalBytes, destMax);
        return RT_ERROR_INVALID_VALUE;
    }

    while (remainingCount > 0) {
        uint64_t curCount = (remainingCount >= blockCount) ? blockCount : remainingCount;
        rtError_t err = MemsetD32OnDeviceSingleBlock(dst, destMax, value, curCount,
                                           doneBytes, stm, isAsync, device);
        if (err != RT_ERROR_NONE) {
            return err;
        }
        remainingCount -= curCount;
        doneBytes += curCount * sizeof(uint32_t);
    }
    
    RT_LOG(RT_LOG_DEBUG, "MemsetD32OnDevice completed: total bytes=%" PRIu64, totalBytes);
    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce