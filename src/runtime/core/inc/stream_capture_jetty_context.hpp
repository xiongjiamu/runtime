/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_CAPTURE_JETTY_CONTEXT_HPP__
#define __CCE_RUNTIME_STREAM_CAPTURE_JETTY_CONTEXT_HPP__

#include <cstdint>
#include <vector>
#include <memory>
#include "jetty_pool.h"

namespace cce {
namespace runtime {

class Driver;

struct StreamCaptureJettyContext {
    static constexpr uint32_t WQE_BUFFER_DEPTH = 2048U;
    static constexpr uint32_t WQE_SIZE = 64U;  // sizeof(rtDavidSqe_t)

    // Host WQE buffers, each chunk is WQE_BUFFER_DEPTH * WQE_SIZE bytes
    std::vector<std::unique_ptr<uint8_t[]>> wqeBuffers;
    // For each buffer chunk, whether it was allocated via HostMemAlloc (needs HostMemFree)
    std::vector<bool> wqeBuffersIsHostMem;

    uint32_t validWqeCount = 0;
    uint32_t totalCapacity = 0;

    // Record of SQE positions that need jetty info patch: (streamSqPos, wqeCount)
    std::vector<std::pair<uint32_t, uint32_t>> sqePositions;

    JettyType jettyType = JettyType::JETTY_TYPE_MAX;
    bool isLargeDepth = false;
    uint32_t requiredDepth = 0;
    uint64_t reservedJettyHandle = 0;
    uint32_t modelId = INVALID_MODEL_ID;

    rtError_t AppendWqe(const uint8_t *wqeData, int32_t wqeLen, uint32_t &wqeIndex);
    rtError_t AppendNopWqe(const uint8_t *nopWqeData, int32_t wqeLen, uint32_t count);
    uint8_t *GetWqeBufferPtr(uint32_t wqeIndex);
    rtError_t GrowBuffer(Driver *driver);
    void ReleaseBuffers(Driver *driver);
    void Reset();
};

} // namespace runtime
} // namespace cce

#endif
