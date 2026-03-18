/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_event_decorator.hpp"

namespace cce {
namespace runtime {

ApiEventDecorator::ApiEventDecorator(ApiEvent * const inImpl) : impl_(inImpl)
{
}

rtError_t ApiDecorator::EventCreate(Event ** const evt, const uint64_t flag)
{
    return impl_->EventCreate(evt, flag);
}

rtError_t ApiDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
{
    return impl_->EventCreateEx(evt, flag);
}

rtError_t ApiDecorator::EventDestroy(Event *evt)
{
    return impl_->EventDestroy(evt);
}

rtError_t ApiDecorator::EventDestroySync(Event *evt)
{
    return impl_->EventDestroySync(evt);
}

rtError_t ApiDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    return impl_->EventRecord(evt, stm);
}

rtError_t ApiDecorator::EventReset(Event * const evt, Stream * const stm)
{
    return impl_->EventReset(evt, stm);
}

rtError_t ApiDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    return impl_->GetEventID(evt, evtId);
}

rtError_t ApiDecorator::EventSynchronize(Event * const evt, const int32_t timeout)
{
    return impl_->EventSynchronize(evt, timeout);
}

rtError_t ApiDecorator::EventQuery(Event * const evt)
{
    return impl_->EventQuery(evt);
}

rtError_t ApiDecorator::EventQueryStatus(Event * const evt, rtEventStatus_t * const status)
{
    return impl_->EventQueryStatus(evt, status);
}

rtError_t ApiDecorator::EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status)
{
    return impl_->EventQueryWaitStatus(evt, status);
}

rtError_t ApiDecorator::EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt)
{
    return impl_->EventElapsedTime(retTime, startEvt, endEvt);
}

rtError_t ApiDecorator::EventGetTimeStamp(uint64_t * const retTime, Event * const evt)
{
    return impl_->EventGetTimeStamp(retTime, evt);
}

rtError_t ApiDecorator::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    return impl_->IpcGetEventHandle(evt, handle);
}

rtError_t ApiDecorator::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    return impl_->IpcOpenEventHandle(handle, event);
}
}  // namespace runtime
}  // namespace cce