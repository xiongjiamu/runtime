/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to to License for details. You may not use this file except in compliance with License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_event_error.hpp"
#include "error_message_manage.hpp"

namespace cce {
namespace runtime {

ApiEventErrorDecorator::ApiEventErrorDecorator(ApiEvent * const impl) : ApiEventDecorator(impl)
{
}

rtError_t ApiEventErrorDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");
    const rtError_t error = impl_->EventRecord(evt, stm);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Record event failed.");
    return error;
}

rtError_t ApiEventErrorDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(evtId, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtGetEventID api");
    return impl_->GetEventID(evt, evtId);
}

rtError_t ApiEventErrorDecorator::EventReset(Event * const evt, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventReset api");
    COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "flag=%" PRIu64 " does not support, not need reset for event.", evt->GetEventFlag());
    const rtError_t error = impl_->EventReset(evt, stm);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Reset event failed.");
    return error;
}

rtError_t ApiEventErrorDecorator::EventSynchronize(Event * const evt, const int32_t timeout)
{
    // timeout >=-1, -1:no limited
    COND_RETURN_AND_MSG_OUTER((timeout < -1) || (timeout == 0), RT_ERROR_INVALID_VALUE, 
        ErrorCode::EE1006, __func__, "timeout=" + std::to_string(timeout));
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == RT_EVENT_EXTERNAL, RT_ERROR_FEATURE_NOT_SUPPORT,
        "The external event does not support synchronization.");
    COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to synchronize captured-event.");
    return impl_->EventSynchronize(evt, timeout);
}

rtError_t ApiEventErrorDecorator::EventQuery(Event * const evt)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->IsNewMode(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support current mode, mode=%d", static_cast<int32_t>(evt->IsNewMode()));
    COND_RETURN_WARN(evt->GetEventFlag() == RT_EVENT_EXTERNAL, RT_ERROR_FEATURE_NOT_SUPPORT,
        "The external event does not support to query status.");
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventQuery api");
    COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");
    return impl_->EventQuery(evt);
}

rtError_t ApiEventErrorDecorator::EventQueryStatus(Event * const evt, rtEventStatus_t * const status)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(status, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == RT_EVENT_EXTERNAL, RT_ERROR_FEATURE_NOT_SUPPORT,
        "The external event does not support to query status.");
    COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");
    return impl_->EventQueryStatus(evt, status);
}

rtError_t ApiEventErrorDecorator::EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(status, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->IsNewMode(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support current mode, mode=%d", static_cast<int32_t>(evt->IsNewMode()));
    COND_RETURN_WARN(evt->GetEventFlag() == RT_EVENT_EXTERNAL, RT_ERROR_FEATURE_NOT_SUPPORT,
        "The external event does not support to query status.");
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventQueryWaitStatus api");
    COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");
    return impl_->EventQueryWaitStatus(evt, status);
}

rtError_t ApiEventErrorDecorator::EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt)
{
    NULL_PTR_RETURN_MSG_OUTER(retTime, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(startEvt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(endEvt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_ERROR_MSG_INNER((startEvt->IsCapturing() || endEvt->IsCapturing()),
                                RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");
    COND_RETURN_WARN((startEvt->GetEventFlag() == RT_EVENT_EXTERNAL || endEvt->GetEventFlag() == RT_EVENT_EXTERNAL),
        RT_ERROR_FEATURE_NOT_SUPPORT, "The external event does not support to get elapsed time.");
    COND_RETURN_WARN((startEvt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC) ||
        endEvt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventElapsedTime api");
    return impl_->EventElapsedTime(retTime, startEvt, endEvt);
}

rtError_t ApiEventErrorDecorator::EventGetTimeStamp(uint64_t * const retTime, Event * const evt)
{
    NULL_PTR_RETURN_MSG_OUTER(retTime, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_WARN(evt->GetEventFlag() == RT_EVENT_EXTERNAL, RT_ERROR_FEATURE_NOT_SUPPORT,
        "The external event does not support to get timestamp.");
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventGetTimeStamp api");
    COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");
    return impl_->EventGetTimeStamp(retTime, evt);
}

rtError_t ApiEventErrorDecorator::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_OUT_ERROR_MSG_CALL(evt->GetEventFlag() != RT_EVENT_IPC, RT_ERROR_INVALID_VALUE,
        "only support RT_EVENT_IPC call rtIpcGetEventHandle, current flag %" PRIu64 ".", evt->GetEventFlag());
    return impl_->IpcGetEventHandle(evt, handle);
}

rtError_t ApiEventErrorDecorator::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    RT_LOG(RT_LOG_INFO, "IpcOpenEventHandle start");
    return impl_->IpcOpenEventHandle(handle, event);
}

}  // namespace runtime
}  // namespace cce