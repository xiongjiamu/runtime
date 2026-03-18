/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_API_EVENT_ERROR_HPP
#define CCE_RUNTIME_API_EVENT_ERROR_HPP

#include "api_event_decorator.hpp"
#include "task.hpp"
#include "thread_local_container.hpp"
#include "api.hpp"

namespace cce {
namespace runtime {

class ApiEventErrorDecorator : public ApiEventDecorator {
public:
    explicit ApiEventErrorDecorator(ApiEvent * const impl);
    ~ApiEventErrorDecorator() override = default;

    // 核心 Event API - 所有方法都添加错误处理 (只包含15个核心接口)
    // rtError_t EventCreate(Event ** const evt, const uint64_t flag) override;
    // rtError_t EventCreateEx(Event ** const evt, const uint64_t flag) override;
    // rtError_t EventDestroy(Event *evt) override;
    // rtError_t EventDestroySync(Event *evt) override;
    rtError_t EventRecord(Event * const evt, Stream * const stm) override;
    rtError_t EventReset(Event * const evt, Stream * const stm) override;
    rtError_t EventSynchronize(Event * const evt, const int32_t timeout = -1) override;
    rtError_t EventQuery(Event * const evt) override;
    rtError_t EventQueryStatus(Event * const evt, rtEventStatus_t * const status) override;
    rtError_t EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status) override;
    rtError_t EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt) override;
    rtError_t EventGetTimeStamp(uint64_t * const retTime, Event * const evt) override;
    rtError_t GetEventID(Event * const evt, uint32_t * const evtId) override;
    rtError_t IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle) override;
    rtError_t IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event) override;

    void SetImpl(ApiEvent * const impl)
    {
        ApiEventDecorator::impl_ = impl;
    }
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_EVENT_ERROR_HPP