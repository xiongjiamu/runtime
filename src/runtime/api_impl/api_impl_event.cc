/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl_event.hpp"
#include "npu_driver.hpp"
#include "runtime/rt_mem_queue.h"

namespace cce {
namespace runtime {

rtError_t ApiImplEvent::EventCreate(Event ** const evt, const uint64_t flag)
{
    RT_LOG(RT_LOG_DEBUG, "flag=%" PRIu64 ".", flag);
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    COND_RETURN_ERROR(dev == nullptr, RT_ERROR_INVALID_VALUE, "device is NULL.");
    if (flag == RT_EVENT_MC2) {
        const bool isMc2SupportHccl = CheckSupportMC2Feature(dev);
        if (!isMc2SupportHccl) {
            RT_LOG(RT_LOG_WARNING, "Current ts version[%u] does not support create coprocessor event.",
                dev->GetTschVersion());
            return RT_ERROR_FEATURE_NOT_SUPPORT;
        }
    }
    *evt = new (std::nothrow) Event(dev, flag, curCtx);
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *evt == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
    dev->PushEvent(*evt);

    if (flag == RT_EVENT_DEFAULT) { // default flag not alloc id in create.
        return RT_ERROR_NONE;
    }
    const rtError_t error = (*evt)->GenEventId();
    COND_PROC_RETURN_ERROR(error != RT_ERROR_NONE, error, DELETE_O(*evt);,
        "Gen event id failed, device_id=%u, tsId=%u, retCode=%#x", dev->Id_(), dev->DevGetTsId(), error);
    return RT_ERROR_NONE;
}

rtError_t ApiImplEvent::EventCreateEx(Event ** const evt, const uint64_t flag)
{
    RT_LOG(RT_LOG_DEBUG, "flag=%" PRIu64 ".", flag);
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    COND_RETURN_ERROR(dev == nullptr, RT_ERROR_INVALID_VALUE, "device is NULL.");
    if (flag == RT_EVENT_IPC) {
        *evt = new (std::nothrow) IpcEvent(dev, flag, curCtx);
        COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *evt == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
        const rtError_t error = (*evt)->Setup();
        COND_PROC_RETURN_ERROR(error != RT_ERROR_NONE, error, DELETE_O(*evt);,
                            "setup failed, retCode=%#x", error);
    } else {
        *evt = new (std::nothrow) Event(dev, flag, curCtx, false, true);
        COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *evt == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
    }
    dev->PushEvent(*evt);
    return RT_ERROR_NONE;
}

rtError_t ApiImplEvent::EventDestroy(Event *evt)
{
    TIMESTAMP_NAME(__func__);
    if (evt->GetEventFlag() == RT_EVENT_IPC) {
        IpcEvent *eventIpc = dynamic_cast<IpcEvent *>(evt);
        IpcEventDestroy(&eventIpc, MAX_INT32_NUM, true);
    } else {
        RT_LOG(RT_LOG_INFO, "event destroy event_id=%d.", evt->EventId_());
        TryToFreeEventIdAndDestroyEvent(&evt, evt->EventId_(), true);
    }
    return RT_ERROR_NONE;
}

rtError_t ApiImplEvent::EventDestroySync(Event *evt)
{
    TIMESTAMP_NAME(__func__);
    const bool isDisableThreadFlag = Runtime::Instance()->GetDisableThread();
    if (!isDisableThreadFlag) {
        return EventDestroy(evt);
    }

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    NULL_PTR_RETURN_MSG(dev, RT_ERROR_DEVICE_NULL);
    if ((!dev->IsStarsPlatform()) && (!dev->CheckFeatureSupport(TS_FEATURE_EVENT_DESTROY_SYNC_FIX))) {
        RT_LOG(RT_LOG_WARNING, "ts not support event destroy sync in this drv, revert event destroy.");
        return EventDestroy(evt);
    }

    evt->SetDestroySync(true);
    DestroyEventSync(evt);
    return RT_ERROR_NONE;
}

rtError_t ApiImplEvent::EventRecord(Event * const evt, Stream * const stm)
{
    RT_LOG(RT_LOG_DEBUG, "event record.");
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    Stream *curStm = stm;
    if (curStm == nullptr) {
        curStm = curCtx->DefaultStream_();
        NULL_STREAM_PTR_RETURN_MSG(curStm);
    }
    const bool supportFlag = (evt->IsNewMode() || (evt->GetEventFlag() == RT_EVENT_DEFAULT)) &&
        (curStm->GetModelNum() != 0);
    COND_RETURN_WARN(supportFlag, RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support current mode bind stm, mode=%d, flag=%" PRIu64 ", isModel=%d.",
        evt->IsNewMode(), evt->GetEventFlag(), (curStm->GetModelNum() != 0U));
    COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "Event record failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());

    if (evt->ToBeCaptured(curStm)) {
        COND_RETURN_WARN(!evt->IsNewMode(), RT_ERROR_FEATURE_NOT_SUPPORT,
            "Not support call rtEventCreate or rtEventCreateWithFlag without external flag, mode=%d",
            evt->IsNewMode());
        COND_RETURN_ERROR_MSG_INNER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID,
        "stream flag does not support capture to model, flag=%u.", curStm->Flags());
        COND_RETURN_ERROR_MSG_INNER(curStm == curCtx->DefaultStream_(),
            RT_ERROR_STREAM_CAPTURE_IMPLICIT,
            "A disallowed implicit dependency from default stream.");
        COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_NONE,
            "The event flag %" PRIu64 " is not supported in capture mode.", evt->GetEventFlag());
        const std::lock_guard<std::mutex> lk(curCtx->GetCaptureLock());
        if (evt->ToBeCaptured(curStm)) {
            const rtError_t retCode = CaptureEventRecord(curCtx, evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm), "Capture event record failed.");
            return RT_ERROR_NONE;
        }
    }
    if (evt->GetEventFlag() == RT_EVENT_IPC) {
        return (dynamic_cast<IpcEvent *>(evt))->IpcEventRecord(curStm);
    } else {
        return evt->Record(curStm, true);
    }
}

rtError_t ApiImplEvent::GetEventID(Event * const evt, uint32_t * const evtId)
{
    TIMESTAMP_NAME(__func__);
    return evt->GetEventID(evtId);
}

rtError_t ApiImplEvent::EventReset(Event * const evt, Stream * const stm)
{
    RT_LOG(RT_LOG_DEBUG, "event reset.");
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    Stream *curStm = stm;
    if (curStm == nullptr) {
        curStm = curCtx->DefaultStream_();
        NULL_STREAM_PTR_RETURN_MSG(curStm);
    }
    const bool supportFlag = (evt->IsNewMode()) || ((!evt->IsNotify())
        && (evt->GetEventFlag() == RT_EVENT_DEFAULT) && (curStm->GetModelNum() != 0));
    COND_RETURN_WARN(supportFlag, RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support current mode bind stm, mode=%d, flag=%" PRIu64 ", isModel=%d.",
        evt->IsNewMode(), evt->GetEventFlag(), (curStm->GetModelNum() != 0U));
    COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "Event reset failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());

    if (evt->IsCapturing()) {
        COND_RETURN_ERROR_MSG_INNER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID,
        "stream flag does not support capture to model, flag=%u.", curStm->Flags());
        COND_RETURN_ERROR_MSG_INNER(curStm == curCtx->DefaultStream_(),
            RT_ERROR_STREAM_CAPTURE_IMPLICIT,
            "A disallowed implicit dependency from default stream.");
        COND_RETURN_ERROR_MSG_INNER(evt->IsEventWithoutWaitTask(),
            RT_ERROR_INVALID_VALUE,
            "The event flag %" PRIu64 " is not supported in capture mode.", evt->GetEventFlag());
        const std::lock_guard<std::mutex> lk(curCtx->GetCaptureLock());
        if (evt->IsCapturing()) {
            const rtError_t retCode = CaptureEventReset(evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm), "Capture event record failed.");
            return RT_ERROR_NONE;
        }
    } else {
        if ((curStm != curCtx->DefaultStream_()) && (evt->ToBeCaptured(curStm))) {
            RT_LOG(RT_LOG_WARNING,  "Not support call rtEventCreate or rtEventCreateWithFlag without external flag");
            return RT_ERROR_FEATURE_NOT_SUPPORT;
        }
    }

    return evt->Reset(curStm);
}

rtError_t ApiImplEvent::EventSynchronize(Event * const evt, const int32_t timeout)
{
    TIMESTAMP_NAME(__func__);
    Context *eventCtx = evt->Context_();
    rtError_t error = RT_ERROR_NONE;
    if (eventCtx != nullptr) {
        error = eventCtx->CheckStatus();
        ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<uint32_t>(error));
    }
    RT_LOG(RT_LOG_DEBUG, "Event synchronize entry, timeout=%dms.", timeout);
    if (evt->GetEventFlag() == RT_EVENT_IPC) {
        error = (dynamic_cast<IpcEvent *>(evt))->IpcEventSync(timeout);
    } else {
        error = evt->Synchronize(timeout);
    }
    ERROR_RETURN(error, "Synchronize event failed.");
    RT_LOG(RT_LOG_INFO, "Event synchronize exit");
    return error;
}

rtError_t ApiImplEvent::EventQuery(Event * const evt)
{
    TIMESTAMP_NAME(__func__);
    Context *eventCtx = evt->Context_();
    if (eventCtx != nullptr) {
        const rtError_t error = eventCtx->CheckStatus();
        ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<uint32_t>(error));
    }
    return evt->Query();
}

rtError_t ApiImplEvent::EventQueryStatus(Event * const evt, rtEventStatus_t * const status)
{
    Context *eventCtx = evt->Context_();
    if (eventCtx != nullptr) {
        const rtError_t error = eventCtx->CheckStatus();
        ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<uint32_t>(error));
    }
    *status = RT_EVENT_INIT;
    if (evt->GetEventFlag() == RT_EVENT_IPC) {
        return (dynamic_cast<IpcEvent *>(evt))->IpcEventQuery(status);
    } else {
        return evt->QueryEventStatus(status);
    }
}

rtError_t ApiImplEvent::EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status)
{
    TIMESTAMP_NAME(__func__);
    Context *const curCtx = CurrentContext();
    rtError_t error = RT_ERROR_NONE;

    if ((curCtx != nullptr)) {
        Device *device = curCtx->Device_();
        (void)device->GetDevRunningState();
        error = device->GetDevStatus();
        COND_PROC_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, error != RT_ERROR_NONE, error,
                                        RT_LOG_INNER_DETAIL_MSG(RT_DRV_INNER_ERROR, {"device_id"}, {std::to_string(device->Id_())});,
                                        "Device[%u] fault, ret=%#x.", device->Id_(), error);
        error = device->GetDeviceStatus();
        ERROR_RETURN(error, "device_id=%d status=%d is abnormal.", device->Id_(), error);
        error = curCtx->GetFailureError();
        ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<uint32_t>(error));
    }
    *status = EVENT_STATUS_NOT_READY;
    bool waitStatus = false;
    const bool isDisableThreadFlag = Runtime::Instance()->GetDisableThread();
    error = evt->QueryEventWaitStatus(isDisableThreadFlag, waitStatus);
    if (waitStatus) {
        *status = EVENT_STATUS_COMPLETE;
    }
    return error;
}

rtError_t ApiImplEvent::EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt)
{
    TIMESTAMP_NAME(__func__);
    return endEvt->ElapsedTime(retTime, startEvt);
}

rtError_t ApiImplEvent::EventGetTimeStamp(uint64_t * const retTime, Event * const evt)
{
    TIMESTAMP_NAME(__func__);
    return evt->GetTimeStamp(retTime);
}

rtError_t ApiImplEvent::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    return evt->IpcGetEventHandle(handle);
}

rtError_t ApiImplEvent::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    *event = new (std::nothrow) IpcEvent(dev, RT_EVENT_IPC, curCtx);
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *event == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
    RT_LOG(RT_LOG_INFO, "new event success");
    const rtError_t error = (*event)->IpcOpenEventHandle(handle);
    COND_PROC_RETURN_ERROR(error != RT_ERROR_NONE, error, DELETE_O(*event);,
        "IpcOpenEventHandle failed, retCode=%#x", error);
    return RT_ERROR_NONE;
}


}  // namespace runtime
}  // namespace cce