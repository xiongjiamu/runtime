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
#include "rt_simd_utils.h"
#include "api_impl_david.hpp"
#include "api_impl.hpp"
#include "api.hpp"
#include "memcpy_c.hpp"
namespace cce {
namespace runtime {

rtError_t MemsetD32OnHost(void* dst, uint64_t destMax, uint32_t value, uint64_t count) {
    (void)destMax;  // 边界检查已在调用方完成
    uint32_t* dstPtr = static_cast<uint32_t*>(dst);
    try {
        MemsetD32Optimized(dstPtr, value, count);
    } catch (...) {
        RT_LOG(RT_LOG_ERROR, "SIMD memset32 failed, dst=%p, count=%zu", dst, count);
        return RT_ERROR_OS_HANDLE;
    }
    return RT_ERROR_NONE;
}

static rtError_t ProcessSingleBlock(void* dst, uint64_t destMax,
                                    uint32_t value, uint64_t curCount,
                                    uint64_t doneBytes,
                                    Stream* stm, bool isAsync,
                                    Device* device) {
    uint64_t curBytes = curCount * sizeof(uint32_t);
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
    try {
        MemsetD32Optimized(tempPtr, value, curCount);     // SIMD 填充
    } catch (...) {
        RT_LOG(RT_LOG_ERROR, "SIMD memset32 on temp buffer failed, count=%zu", curCount);
        device->Driver_()->HostMemFree(tempHostBuf);
        return RT_ERROR_OS_HANDLE;
    }

    // 拷贝到目标设备,guard 会在异步完成或函数退出时自动释放
    rtError_t copyError = RT_ERROR_NONE;
    if (isAsync && stm != nullptr) {
        uint64_t realSize = 0;
        std::shared_ptr<void> tempHostBufGuard(tempHostBuf,
            [device](void* ptr) { device->Driver_()->HostMemFree(ptr); });
        copyError = MemcopyAsync(
            static_cast<char*>(dst) + doneBytes,
            destMax - doneBytes,
            tempHostBuf,
            curBytes,
            RT_MEMCPY_HOST_TO_DEVICE,
            stm,
            &realSize,
            tempHostBufGuard);
    } else {
        copyError = device->Driver_()->MemCopySync(
            static_cast<char*>(dst) + doneBytes,
            destMax - doneBytes,
            tempHostBuf,
            curBytes,
            RT_MEMCPY_HOST_TO_DEVICE);
        device->Driver_()->HostMemFree(tempHostBuf);
    }
    if (copyError != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Memory copy failed for block, error=%#x", copyError);
        return copyError;
    }
    return RT_ERROR_NONE;
}

rtError_t MemsetD32OnDevice(void* dst, uint64_t destMax, uint32_t value,
                            uint64_t count, Stream* stm, bool isAsync) {
    const uint64_t kBlockBytes = 64 * 1024;                // 64KB
    const uint64_t kBlockCount = kBlockBytes / sizeof(uint32_t);

    Context* curCtx = Runtime::Instance()->CurrentContext();
    Device* device = curCtx->Device_();

    uint64_t remainingCount = count;
    uint64_t doneBytes = 0;

    while (remainingCount > 0) {
        uint64_t curCount = (remainingCount >= kBlockCount) ? kBlockCount : remainingCount;
        rtError_t err = ProcessSingleBlock(dst, destMax, value, curCount,
                                           doneBytes, stm, isAsync, device);
        if (err != RT_ERROR_NONE) {
            return err;
        }
        remainingCount -= curCount;
        doneBytes += curCount * sizeof(uint32_t);
    }
    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce
