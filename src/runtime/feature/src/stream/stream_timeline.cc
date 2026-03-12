/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream_timeline.hpp"
#include "runtime.hpp"
#include "npu_driver.hpp"
#include "error_message_manage.hpp"

namespace cce {
namespace runtime {

rtError_t StreamTimeline::AcquireTimeline(Driver * const drv, const uint32_t deviceId, const int32_t streamId,
                                          uint64_t &base, uint32_t &offset)
{
    constexpr uint32_t maxTimelineNum = 512U;   // 4K.

    const std::lock_guard<std::mutex> timelineLock(timelineMutex_);
    if (timelineAddr_ == nullptr) {
        constexpr uint32_t maxTimelineSize = maxTimelineNum * sizeof(uint64_t);
        Runtime * const rtInstance = Runtime::Instance();
        const rtMemType_t memType = rtInstance->GetTsMemType(MEM_REQUEST_FEATURE_DEFAULT, maxTimelineSize);
        rtError_t error = drv->DevMemAlloc(RtPtrToPtr<void **>(&timelineAddr_),
            maxTimelineSize, memType, deviceId);
        ERROR_RETURN(error, "Malloc timeline buffer failed, type=%u, error=%#x",
            static_cast<uint32_t>(memType), static_cast<uint32_t>(error));

        error = drv->MemSetSync(timelineAddr_, maxTimelineSize, 0xFFU, maxTimelineSize);
        ERROR_RETURN_MSG_INNER(error, "Memset timeline buffer failed, type=%u, error=%#x",
            static_cast<uint32_t>(memType), static_cast<uint32_t>(error));

        error = drv->MemAddressTranslate(static_cast<int32_t>(deviceId),
            RtPtrToValue(timelineAddr_), &timelineBase_);
        ERROR_RETURN_MSG_INNER(error, "Convert address to physical failed! error=%#x", static_cast<uint32_t>(error));
        RT_LOG(RT_LOG_DEBUG, "stream_id=%d, base=%#" PRIx64 "", streamId, timelineBase_);
    }

    for (uint32_t i = 0U; i < maxTimelineNum; ++i) {
        if (timelineOffset_.count(i) == 0U) {
            base = timelineBase_;
            offset = i;
            (void)timelineOffset_.insert(i);
            RT_LOG(RT_LOG_DEBUG, "Acquire Timeline, stream_id=%d, base=%#" PRIx64 ", offset=%u",
                streamId, base, offset);
            return RT_ERROR_NONE;
        }
    }

    RT_LOG(RT_LOG_INFO, "Too much timeline in use, max count=%u", maxTimelineNum);
    return RT_ERROR_DEVICE_LIMIT;
}

rtError_t StreamTimeline::ReleaseTimeline(const int32_t streamId, const uint64_t base, const uint32_t offset)
{
    RT_LOG(RT_LOG_DEBUG, "Release Timeline, stream_id=%d, base=%#" PRIx64 ", offset=%u.", streamId, base, offset);
    const std::lock_guard<std::mutex> timelineLock(timelineMutex_);
    if (base != timelineBase_) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Release timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64,
            base, timelineBase_);
        return RT_ERROR_INVALID_VALUE;
    }

    const auto it = timelineOffset_.find(offset);
    if (it == timelineOffset_.end()) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u is invalid", offset);
        return RT_ERROR_INVALID_VALUE;
    }

    (void)timelineOffset_.erase(it);
    return RT_ERROR_NONE;
}

uint64_t StreamTimeline::GetTimelineValue(Driver * const drv, const int32_t streamId,
                                          const uint64_t base, const uint32_t offset)
{
    uint64_t val = 0U;
    if (base != timelineBase_) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64,
            base, timelineBase_);
        return val;
    }

    const std::lock_guard<std::mutex> timelineLock(timelineMutex_);
    const auto it = timelineOffset_.find(offset);
    if (it == timelineOffset_.end()) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u invalid", offset);
        return val;
    }

    const rtError_t error = drv->MemCopySync(&val, sizeof(uint64_t), timelineAddr_ + offset, sizeof(uint64_t),
                                             RT_MEMCPY_DEVICE_TO_HOST);
    if (error != RT_ERROR_NONE) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Copy Timeline failed, error=%#x", static_cast<uint32_t>(error));
        return val;
    }

    RT_LOG(RT_LOG_DEBUG, "Timeline stream_id=%u, base=%#" PRIx64 ", offset=%u, value=%#" PRIx64,
        streamId, base, offset, val);
    return val;
}

void StreamTimeline::Destroy(Driver * const drv, const uint32_t deviceId)
{
    if (timelineAddr_ != nullptr) {
        (void)drv->DevMemFree(timelineAddr_, deviceId);
        timelineAddr_ = nullptr;
    }
}

}  // namespace runtime
}  // namespace cce
