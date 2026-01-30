/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "capture_adapt.hpp"
#include "task_info.hpp"
#include "capture_model.hpp"
#include "thread_local_container.hpp"
namespace cce {
namespace runtime {

bool StreamFlagIsSupportCapture(uint32_t flag)
{
    static constexpr uint32_t flags[]{
        RT_STREAM_AICPU,
        RT_STREAM_FORBIDDEN_DEFAULT,
        RT_STREAM_CP_PROCESS_USE,
        RT_STREAM_VECTOR_CORE_USE
    };

    for (const uint32_t elem : flags) {
        if ((flag & elem) == elem) {
            return false;
        }
    }

    return true;
}

uint32_t GetCaptureStreamFlag()
{
    return RT_STREAM_DEFAULT;
}

bool IsCaptureEventWaitNonOp(const Stream * const stm, Event * const evt)
{
    Event * const captureEvt = evt->GetCaptureEvent();
    bool isNonOp = (captureEvt == nullptr) ? true : false;
    if (isNonOp) {
        RT_LOG(RT_LOG_INFO, "No-op wait, stream_id=%d, event_id=%d.",
            stm->Id_(), ((captureEvt != nullptr) ? captureEvt->EventId_() : evt->EventId_()));
    }
    return isNonOp;
}

rtError_t ResetCaptureEventsProc(const CaptureModel * const captureModel, Stream * const stm)
{
    for (Event * const evt : captureModel->GetCaptureEvent()) {
        COND_RETURN_ERROR((!(evt->HasRecord())),
            RT_ERROR_CAPTURE_DEPENDENCY,
            "the capture event has not been recorded, stream_id=%d, event_id=%d.",
            stm->Id_(), evt->EventId_());
        const rtError_t error = evt->Reset(stm);
        COND_RETURN_ERROR((error != RT_ERROR_NONE), error,
            "Capture stream reset event failed, stream_id=%d, error=%d.",
            stm->Id_(), error);
    }
    return RT_ERROR_NONE;
}

TaskInfo* GetStreamTaskInfo(const Device * const dev, uint16_t streamId, uint16_t pos)
{
    if (dev != nullptr) {
        return dev->GetTaskFactory()->GetTask(static_cast<int32_t>(streamId), pos);
    }
    return nullptr;
}

rtError_t SendNopTask(const Context * const curCtx, Stream * const stm)
{
    return curCtx->NopTask(stm);
}

bool TaskTypeIsSupportTaskGroup(const TaskInfo * const task)
{
    return ((task->type == TS_TASK_TYPE_KERNEL_AICORE) || (task->type == TS_TASK_TYPE_KERNEL_AIVEC));
}
} // namespace runtime
} // namespace cce