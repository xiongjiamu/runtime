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

rtError_t MemsetD32OnDevice(void* dst, uint64_t destMax, uint32_t value,
                            uint64_t count, Stream* stm, bool isAsync) {
    const uint64_t totalBytes = count * sizeof(uint32_t);
    // 定义单次处理的最大块大小（64KB 或从硬件获取，这里使用 64KB）
    const uint64_t kBlockBytes = 64 * 1024;                // 64KB
    const uint64_t kBlockCount = kBlockBytes / sizeof(uint32_t); // 每个块的元素个数

    Context* curCtx = Runtime::Instance()->CurrentContext();
    Device* device = curCtx->Device_();

    uint64_t remainingCount = count;   // 剩余未填充的元素个数
    uint64_t doneCount = 0;            // 已完成填充的元素个数
    uint64_t doneBytes = 0;            // 已完成拷贝的字节数（用于 destMax 校验）

    // 循环分块处理
    while (remainingCount > 0) {
        // 当前块的元素个数
        uint64_t curCount = (remainingCount >= kBlockCount) ? kBlockCount : remainingCount;
        uint64_t curBytes = curCount * sizeof(uint32_t);

        // 1. 分配当前块的临时 Host 锁页内存
        void* tempHostBuf = nullptr;
        rtError_t allocError = device->Driver_()->HostMemAlloc(
            &tempHostBuf, curBytes, device->Id_(), 0, 0);
        if (allocError != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "Failed to allocate temp host memory for block, size=%" PRIu64 ", error=%#x",
                   curBytes, allocError);
            return allocError;
        }

        // 2. SIMD 填充临时缓冲区
        uint32_t* tempPtr = static_cast<uint32_t*>(tempHostBuf);
        try {
            MemsetD32Optimized(tempPtr, value, curCount);
        } catch (...) {
            RT_LOG(RT_LOG_ERROR, "SIMD memset32 on temp buffer failed, count=%zu", curCount);
            device->Driver_()->HostMemFree(tempHostBuf);
            return RT_ERROR_OS_HANDLE;
        }

        // 3. 异步/同步 拷贝到目标设备
        rtError_t copyError = RT_ERROR_NONE;
        if (isAsync && stm != nullptr) {
            uint64_t realSize = 0;
            // 使用共享指针管理临时内存，确保异步完成前不被释放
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
            // 同步拷贝：直接使用驱动同步接口，不再需要 guard
            copyError = device->Driver_()->MemCopySync(
                static_cast<char*>(dst) + doneBytes,
                destMax - doneBytes,
                tempHostBuf,
                curBytes,
                RT_MEMCPY_HOST_TO_DEVICE);
            // 同步拷贝结束后可以立即释放临时内存
            device->Driver_()->HostMemFree(tempHostBuf);
        }

        if (copyError != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "Memory copy failed for block, error=%#x", copyError);
            // 如果是异步分支且拷贝失败，guard 会自动释放；同步分支需要手动释放（已在上面释放）
            return copyError;
        }

        // 更新偏移量
        remainingCount -= curCount;
        doneCount += curCount;
        doneBytes += curBytes;
    }

    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce
