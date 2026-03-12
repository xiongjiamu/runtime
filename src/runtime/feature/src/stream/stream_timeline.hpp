/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_TIMELINE_HPP__
#define __CCE_RUNTIME_STREAM_TIMELINE_HPP__

#include <mutex>
#include <set>
#include "base.hpp"

namespace cce {
namespace runtime {

class Driver;

class StreamTimeline {
public:
    StreamTimeline() = default;
    ~StreamTimeline() = default;

    rtError_t AcquireTimeline(Driver *drv, uint32_t deviceId, int32_t streamId,
                              uint64_t &base, uint32_t &offset);
    rtError_t ReleaseTimeline(int32_t streamId, uint64_t base, uint32_t offset);
    uint64_t GetTimelineValue(Driver *drv, int32_t streamId, uint64_t base, uint32_t offset);
    void Destroy(Driver *drv, uint32_t deviceId);

private:
    std::mutex timelineMutex_;
    std::set<uint32_t> timelineOffset_;
    uint64_t *timelineAddr_{nullptr};
    uint64_t timelineBase_{0};

    friend class Stream;  // For UT backward compatibility (-fno-access-control accesses)
};

}  // namespace runtime
}  // namespace cce

#endif  // __CCE_RUNTIME_STREAM_TIMELINE_HPP__
