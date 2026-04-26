/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream_capture_jetty_context.hpp"
#include "drv/driver.hpp"
#include "error_code.h"
#include "securec.h"

namespace cce {
namespace runtime {

rtError_t StreamCaptureJettyContext::AppendWqe(const uint8_t *wqeData, int32_t wqeLen, uint32_t &wqeIndex)
{
    if (wqeData == nullptr || wqeLen <= 0 || wqeLen > static_cast<int32_t>(WQE_SIZE)) {
        return RT_ERROR_INVALID_VALUE;
    }

    if (validWqeCount >= totalCapacity) {
        return RT_ERROR_INVALID_VALUE;  // caller should GrowBuffer first
    }

    wqeIndex = validWqeCount;
    uint8_t *dest = GetWqeBufferPtr(wqeIndex);
    if (dest == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    errno_t rc = memset_s(dest, WQE_SIZE, 0, WQE_SIZE);
    if (rc != EOK) {
        return RT_ERROR_SEC_HANDLE;
    }

    rc = memcpy_s(dest, WQE_SIZE, wqeData, static_cast<size_t>(wqeLen));
    if (rc != EOK) {
        return RT_ERROR_SEC_HANDLE;
    }

    validWqeCount++;
    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyContext::AppendNopWqe(const uint8_t *nopWqeData, int32_t wqeLen, uint32_t count)
{
    if (nopWqeData == nullptr || wqeLen <= 0 || count == 0) {
        return RT_ERROR_INVALID_VALUE;
    }

    for (uint32_t i = 0; i < count; ++i) {
        uint32_t wqeIndex = 0;
        rtError_t error = AppendWqe(nopWqeData, wqeLen, wqeIndex);
        if (error != RT_ERROR_NONE) {
            return error;
        }
    }
    return RT_ERROR_NONE;
}

uint8_t *StreamCaptureJettyContext::GetWqeBufferPtr(uint32_t wqeIndex)
{
    if (wqeIndex >= totalCapacity) {
        return nullptr;
    }

    uint32_t bufferIdx = wqeIndex / WQE_BUFFER_DEPTH;
    uint32_t offsetInBuffer = (wqeIndex % WQE_BUFFER_DEPTH) * WQE_SIZE;

    if (bufferIdx >= wqeBuffers.size() || wqeBuffers[bufferIdx] == nullptr) {
        return nullptr;
    }

    return wqeBuffers[bufferIdx].get() + offsetInBuffer;
}

rtError_t StreamCaptureJettyContext::GrowBuffer(Driver *driver)
{
    if (driver == nullptr) {
        return RT_ERROR_DRV_NULL;
    }

    const uint64_t allocSize = static_cast<uint64_t>(WQE_BUFFER_DEPTH) * WQE_SIZE;
    void *hostPtr = nullptr;
    rtError_t error = driver->HostMemAlloc(&hostPtr, allocSize, 0);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    if (hostPtr == nullptr) {
        return RT_ERROR_MEMORY_ALLOCATION;
    }

    auto buffer = std::unique_ptr<uint8_t[]>(reinterpret_cast<uint8_t *>(hostPtr));
    errno_t rc = memset_s(buffer.get(), allocSize, 0, allocSize);
    if (rc != EOK) {
        (void)driver->HostMemFree(buffer.get());
        return RT_ERROR_SEC_HANDLE;
    }

    wqeBuffers.push_back(std::move(buffer));
    wqeBuffersIsHostMem.push_back(true);
    totalCapacity += WQE_BUFFER_DEPTH;
    return RT_ERROR_NONE;
}

void StreamCaptureJettyContext::ReleaseBuffers(Driver *driver)
{
    if (driver == nullptr) {
        return;
    }

    for (size_t i = 0; i < wqeBuffers.size(); ++i) {
        if (wqeBuffers[i] != nullptr && wqeBuffersIsHostMem[i]) {
            (void)driver->HostMemFree(wqeBuffers[i].get());
        }
    }
    wqeBuffers.clear();
    wqeBuffersIsHostMem.clear();
    validWqeCount = 0;
    totalCapacity = 0;
}

void StreamCaptureJettyContext::Reset()
{
    wqeBuffers.clear();
    wqeBuffersIsHostMem.clear();
    validWqeCount = 0;
    totalCapacity = 0;
    sqePositions.clear();
    jettyType = JettyType::JETTY_TYPE_MAX;
    isLargeDepth = false;
    requiredDepth = 0;
    reservedJettyHandle = 0;
    modelId = INVALID_MODEL_ID;
}

} // namespace runtime
} // namespace cce
