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
#include "context.h"
#include "device.h"
#include "npu_driver.hpp"
#include "runtime.hpp"
#include "securec.h"
#include <memory>
#include "api_impl_david.hpp"
#include "api_impl.hpp"

namespace cce {
namespace runtime {

rtError_t MemsetD32OnHost(void* dst, uint64_t destMax, uint32_t value, uint64_t count) {
    (void)destMax;  // 边界检查已在调用方完成
    uint32_t* dstPtr = static_cast<uint32_t*>(dst);
    try {
        MemsetD32Optimized(dstPtr, value, count);
    } catch (...) {
        RT_LOG(RT_LOG_ERROR, "SIMD memset32 failed, dst=%p, count=%zu", dst, count);
        return RT_ERROR_INTERNAL;
    }
    return RT_ERROR_NONE;
}

rtError_t MemsetD32OnDevice(void* dst, uint64_t destMax, uint32_t value,
                            uint64_t count, Stream* stm, bool isAsync) {
    const uint64_t totalBytes = count * sizeof(uint32_t);

    // 1. 分配临时Host锁页内存
    void* tempHostBuf = nullptr;
    Context* curCtx = Runtime::Instance()->CurrentContext();
    Device* device = curCtx->Device_();

    const rtError_t allocError = device->Driver_()->HostMemAlloc(
        &tempHostBuf, totalBytes, device->Id_(), 0, 0);
    if (allocError != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to allocate temp host memory, size=%" PRIu64 ", error=%#x",
               totalBytes, allocError);
        return allocError;
    }

    std::shared_ptr<void> tempHostBufGuard(tempHostBuf,
        [device](void* ptr) { device->Driver_()->HostMemFree(ptr); });

    // 2. 在临时Host内存上执行SIMD填充
    uint32_t* tempPtr = static_cast<uint32_t*>(tempHostBuf);
    try {
        MemsetD32Optimized(tempPtr, value, count);
    } catch (...) {
        RT_LOG(RT_LOG_ERROR, "SIMD memset32 on temp buffer failed, count=%zu", count);
        return RT_ERROR_INTERNAL;
    }

    // 3. 执行拷贝（同步或异步）ApiImpl::MemcpyAsync里面会判断stm是否为空
    rtError_t copyError = RT_ERROR_NONE;
    if (isAsync && stm != nullptr) 
    {
        uint64_t realSize = 0;
        copyError = MemcopyAsync(dst, destMax, tempHostBuf, totalBytes,
                                 RT_MEMCPY_HOST_TO_DEVICE, stm, &realSize,
                                 tempHostBufGuard);
    } else {
        copyError = device->Driver_()->MemCopySync(dst, destMax, tempHostBuf,
                                                   totalBytes, RT_MEMCPY_HOST_TO_DEVICE);
    }

    if (copyError != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Memory copy failed, error=%#x", copyError);
        return copyError;
    }

    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce
