/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_c.h"
#include "profiler.hpp"
#include "api_event_profile_decorator.hpp"

namespace cce {
namespace runtime {

ApiEventProfileDecorator::ApiEventProfileDecorator(ApiEvent * const impl,
    Profiler * const prof) : ApiEventDecorator(impl), profiler_(prof)
{
    UNUSED(impl);
    UNUSED(prof);
}

void ApiEventProfileDecorator::CallApiBegin(const uint16_t profileType,
    const uint64_t dataSize, const uint16_t cpyDirection) const
{
    if (!profiler_->GetApiProfEnable()) {
        return;
    }

    RuntimeProfApiData &profApiData = profiler_->GetProfApiData();
    profApiData.magicNumber = static_cast<uint16_t>(MSPROF_DATA_HEAD_MAGIC_NUM);
    profApiData.dataTag = static_cast<uint16_t>(MSPROF_RUNTIME_DATA_TAG_API);
    profApiData.threadId = PidTidFetcher::GetCurrentTid();
    profApiData.dataSize = dataSize;
    profApiData.memcpyDirection = cpyDirection;
    profApiData.maxSize = CalculateMemcpyAsyncSingleMaxSize(static_cast<rtMemcpyKind_t>(cpyDirection));
    profApiData.streamId = static_cast<uint32_t>(UINT16_MAX);
    profApiData.taskNum = 0U;
    profApiData.profileType = profileType;

    RT_LOG(RT_LOG_DEBUG, "profileType=%hu", profApiData.profileType);
    profApiData.entryTime = MsprofSysCycleTime();
}

void ApiEventProfileDecorator::CallApiEnd(const rtError_t retCode, const uint32_t devId) const
{
    if (!profiler_->GetApiProfEnable()) {
        return;
    }

    const uint64_t endTime = MsprofSysCycleTime();
    uint32_t deviceId = devId;
    TaskTrackInfo &trackMngInfo = profiler_->GetProfTaskTrackData();
    const uint32_t taskNum = trackMngInfo.taskNum;

    if (deviceId == static_cast<uint32_t>(UINT16_MAX)) {
        Context *curCtx = nullptr;
        const rtError_t error = impl_->ContextGetCurrent(&curCtx);
        if ((error == RT_ERROR_NONE) && (ContextManage::CheckContextIsValid(curCtx, true))) {
            const ContextProtect cp(curCtx);
            deviceId = curCtx->Device_()->Id_();
        }
    }

    // report task track info
    for (uint32_t i = 0U; i < taskNum; i++) {
        RuntimeProfTrackData *data = &trackMngInfo.trackBuff[i];
        RT_LOG(RT_LOG_DEBUG, "isModel=%u, threadId=%u, timeStamp=%llu, devId=%u, stream_id=%u, task_id=%u, "
            "task_type=%u, kernel_name=%llu",
            data->isModel, data->compactInfo.threadId, data->compactInfo.timeStamp,
            data->compactInfo.data.runtimeTrack.deviceId, data->compactInfo.data.runtimeTrack.streamId,
            data->compactInfo.data.runtimeTrack.taskId, data->compactInfo.data.runtimeTrack.taskType,
            data->compactInfo.data.runtimeTrack.kernelName);
        const bool agingFlag = (data->isModel != 0) ? false : true;
        const int32_t ret = MsprofReportCompactInfo(static_cast<uint32_t>(agingFlag), &(data->compactInfo),
            static_cast<uint32_t>(sizeof(MsprofCompactInfo)));
        if (ret != MSPROF_ERROR_NONE) {
            RT_LOG_CALL_MSG(ERR_MODULE_PROFILE, "Profiling reporter report task_track failed, ret=%d.", ret);
            return;
        }
    }
    trackMngInfo.taskNum = 0U;

    // report runtime api info
    RuntimeProfApiData &profApiData = profiler_->GetProfApiData();
    profApiData.retCode = static_cast<uint32_t>(RT_TRANS_EXT_ERRCODE(retCode));
    profApiData.exitTime = endTime;
    profiler_->ReportProfApi(deviceId, profApiData);

    profApiData.dataTag = static_cast<uint16_t>(UINT16_MAX);
    RT_LOG(RT_LOG_DEBUG, "profileType=%hu, devId=%u, retCode=%u", profApiData.profileType, deviceId, retCode);
}

// rtError_t ApiEventProfileDecorator::EventCreate(Event ** const evt, const uint64_t flag)
// {
//     CallApiBegin(RT_PROF_API_EVENT_CREATE);
//     const rtError_t error = impl_->EventCreate(evt, flag);
//     CallApiEnd(error);
//     return error;
// }

// rtError_t ApiEventProfileDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
// {
//     CallApiBegin(RT_PROF_API_EVENT_CREATE_EX);
//     const rtError_t error = impl_->EventCreateEx(evt, flag);
//     CallApiEnd(error);
//     return error;
// }

rtError_t ApiEventProfileDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    CallApiBegin(RT_PROF_API_GetEventID);
    const rtError_t error = impl_->GetEventID(evt, evtId);
    CallApiEnd(error);
    return error;
}

// rtError_t ApiEventProfileDecorator::EventDestroy(Event *evt)
// {
//     CallApiBegin(RT_PROF_API_EVENT_DESTROY);
//     const rtError_t error = impl_->EventDestroy(evt);
//     CallApiEnd(error);
//     return error;
// }

rtError_t ApiEventProfileDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    CallApiBegin(RT_PROF_API_EVENT_RECORD);
    const rtError_t error = impl_->EventRecord(evt, stm);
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

rtError_t ApiEventProfileDecorator::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    CallApiBegin(RT_PROF_API_GET_EVENT_HANDLE);
    const rtError_t error = impl_->IpcGetEventHandle(evt, handle);
    CallApiEnd(error);
    return error;
}

rtError_t ApiEventProfileDecorator::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    CallApiBegin(RT_PROF_API_OPEN_EVENT_HANDLE);
    const rtError_t error = impl_->IpcOpenEventHandle(handle, event);
    CallApiEnd(error);
    return error;
}

}  // namespace runtime
}  // namespace cce
