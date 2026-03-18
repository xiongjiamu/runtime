/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_API_EVENT_HPP
#define CCE_RUNTIME_API_EVENT_HPP

#include "runtime/rt.h"
#include "base.hpp"
#include "runtime.hpp"
#include "event.hpp"
#include "stream.hpp"
#include "api.hpp"

namespace cce {
namespace runtime {

class ApiEvent {
public:
    ApiEvent() = default;
    virtual ~ApiEvent() = default;

    ApiEvent(const ApiEvent &) = delete;
    ApiEvent &operator=(const ApiEvent &) = delete;
    ApiEvent(ApiEvent &&) = delete;
    ApiEvent &operator=(ApiEvent &&) = delete;

    // Get ApiEvent instance.
    static ApiEvent *Instance();

    // 核心 Event API (只包含15个核心接口)
    // virtual rtError_t EventCreate(Event ** const evt, const uint64_t flag) = 0;
    // virtual rtError_t EventCreateEx(Event ** const evt, const uint64_t flag) = 0;
    // virtual rtError_t EventDestroy(Event *evt) = 0;
    // virtual rtError_t EventDestroySync(Event *evt) = 0;
    virtual rtError_t EventRecord(Event * const evt, Stream * const stm) = 0;
    virtual rtError_t EventReset(Event * const evt, Stream * const stm) = 0;
    virtual rtError_t EventSynchronize(Event * const evt, const int32_t timeout = -1) = 0;
    virtual rtError_t EventQuery(Event * const evt) = 0;
    virtual rtError_t EventQueryStatus(Event * const evt, rtEventStatus_t * const status) = 0;
    virtual rtError_t EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status) = 0;
    virtual rtError_t EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt) = 0;
    virtual rtError_t EventGetTimeStamp(uint64_t * const retTime, Event * const evt) = 0;
    virtual rtError_t GetEventID(Event * const evt, uint32_t * const evtId) = 0;
    virtual rtError_t IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle) = 0;
    virtual rtError_t IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event) = 0;
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_EVENT_HPP