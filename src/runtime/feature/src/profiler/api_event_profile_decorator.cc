/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to to License for details. You may not use this file except in compliance with\ License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in\ root of\ software repository for\ full text of\ License.
 */
#include "api_event_profile_decorator.hpp"

namespace ccever namespace runtime {

ApiEventProfileDecorator::ApiEventProfileDecorator(ApiEvent * const impl, Profiler * const prof)
    : ApiEventDecorator(impl), profiler_(prof)
{
}

void ApiEventProfileDecorator::CallApiBegin(const uint16_t profileType) const
{
    if (!profiler_->GetApiProfEnable()) {
        return;
    }

    RuntimeProfApiData &profApiData = profiler_->GetProfApiData();
    profApiData.magicNumber = static_cast<uint16_t>(MSPROF_DATA_HEAD_MAGIC_NUM);
    profApiData.dataTag = static_cast<uint16_t>(MSPROF_RUNTIME_DATA_TAG_API);
    profApiData.threadId = PidTidFetcher::GetCurrentTid();
    profApiData.dataSize = 0;
    profApiData.memcpyDirection = 0;
    profApiData.maxSize = 0;
    profApiData.streamId = static_cast<uint32_t>(UINT16_MAX);
    profApiData.taskNum = 0U;
    profApiData.profileType = profileType;

    RT_LOG(RT_LOG_DEBUG, "Event API profileType=%hu", profApiData.profileType);
    profApiData.entryTime = MsprofSysCycleTime();
}

void ApiEventProfileDecorator::CallApiEnd(const rtError_t retCode, const uint32_t devId) const
{
    if (!profiler_->GetApiProfEnable()) {
        return;
    }

    const uint64_t endTime = MsprofSysCycleTime();
    uint32_t deviceId = devId;

    RuntimeProfApiData &profApiData = profiler_->GetProfApiData();
    profApiData.retCode = static_cast<uint32_t>(RT_TRANS_EXT_ERRCODE(retCode));
    profApiData.exitTime = endTime;
    profiler_->ReportProfApi(deviceId, profApiData);

    profApiData.dataTag = static_cast<uint16_t>(UINT16_MAX);
    RT_LOG(RT_LOG_DEBUG, "Event API profileType=%hu, devId=%u, retCode=%u",
             profApiData.profileType, deviceId, retCode);
}

rtError_t ApiEventProfileDecorator::EventCreate(Event ** const evt, const uint64_t flag)
{
    CallApiBegin(RT_PROF_API_EVENT_CREATE);
    const rtError_t error = impl_->EventCreate(evt, flag);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
{
    CallApiBegin(RT_PROF_API_EVENT_CREATE_EX);
    const rtError_t error = impl_->EventCreateEx(evt, flag);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventDestroy(Event *evt)
{
    CallApiBegin(RT_PROF_API_EVENT_DESTROY);
    const rtError_t error = impl_->EventDestroy(evt);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventDestroySync(Event *evt)
{
    CallApiBegin(RT_PROF_API_EVENT_DESTROY_SYNC);
    const rtError_t error = impl_->EventDestroySync(evt);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    CallApiBegin(RT_PROF_API_EVENT_RECORD);
    const rtError_t error = impl_->EventRecord(evt, stm);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventReset(Event * const evt, Stream * const stm)
{
    CallApiBegin(RT_PROF_API_EVENT_RESET);
    const rtError_t error = impl_->EventReset(evt, stm);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventSynchronize(Event * const evt, const int32_t timeout)
{
    CallApiBegin(RT_PROF_API_EVENT_SYNCHRONIZE);
    const rtError_t error = impl_->EventSynchronize(evt, timeout);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventQuery(Event * const evt)
{
    CallApiBegin(RT_PROF_API_EVENT_QUERY);
    const rtError_t error = impl_->EventQuery(evt);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventQueryStatus(Event * const evt, rtEventStatus_t * const status)
{
    CallApiBegin(RT_PROF_API_EVENT_QUERY_STATUS);
    const rtError_t error = impl_->EventQueryStatus(evt, status);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventQueryWaitStatus(Event * const evt, rtEventWaitStatus_t * const status)
{
    CallApiBegin(RT_PROF_API_EVENT_QUERY_WAIT_STATUS);
    const rtError_t error = impl_->EventQueryWaitStatus(evt, status);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventElapsedTime(float32_t * const retTime, Event * const startEvt, Event * const endEvt)
{
    CallApiBegin(RT_PROF_API_EVENT_ELAPSED_TIME);
    const rtError_t error = impl_->EventElapsedTime(retTime, startEvt, endEvt);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::EventGetTimeStamp(uint64_t * const retTime, Event * const evt)
{
    CallApiBegin(RT_PROF_API_EVENT_GET_TIMESTAMP);
    const rtError_t error = impl_->EventGetTimeStamp(retTime, evt);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    CallApiBegin(RT_PROF_API_GET_EVENT_ID);
    const rtError_t error = impl_->GetEventID(evt, evtId);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    CallApiBegin(RT_PROF_API_IPC_GET_EVENT_HANDLE);
    const rtError_t error = impl_->IpcGetEventHandle(evt, handle);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    CallApiBegin(RT_PROF_API_IPC_OPEN_EVENT_HANDLE);
    const rtError_t error = impl_->IpcOpenEventHandle(handle, event);
    CallApiEnd(error);
    return error;
}

}  // namespace runtime
}  // namespace ccever