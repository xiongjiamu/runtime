/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_API_EVENT_PROFILE_LOG_DECORATOR_HPP
#define CCE_RUNTIME_API_EVENT_PROFILE_LOG_DECORATOR_HPP

#include "api_event_decorator.hpp"

namespace cce {
namespace runtime {
class Profiler;

class ApiEventProfileLogDecorator : public ApiEventDecorator {
public:
    ApiEventProfileLogDecorator(ApiEvent * const impl, Profiler * const prof);
    ~ApiEventProfileLogDecorator() override
    {
        profiler_ = nullptr;
    }

    // event API
    // rtError_t EventCreate(Event ** const evt, const uint64_t flag) override;
    // rtError_t EventCreateEx(Event ** const evt, const uint64_t flag) override;
    // rtError_t EventDestroy(Event *evt) override;
    rtError_t EventRecord(Event * const evt, Stream * const stm) override;
    rtError_t EventSynchronize(Event * const evt, const int32_t timeout) override;
    rtError_t GetEventID(Event * const evt, uint32_t * const evtId) override;

private:
    Profiler *profiler_;
};
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_EVENT_PROFILE_LOG_DECORATOR_HPP
