/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "cmo_barrier_c.hpp"
#include "context/context.hpp"
#include "thread_local_container.hpp"
#include "inner_thread_local.hpp"
#include "rt_log.h"
#include "barrier_task.h"
#include "context_guard.hpp"

namespace cce {
namespace runtime {

rtError_t BarrierTaskLaunch(const rtBarrierTaskInfo_t* const taskInfo, Stream* const stm, const uint32_t flag)
{
    if (stm == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Barrier task launch failed, stream is nullptr.");
        return RT_ERROR_STREAM_NULL;
    }

    Device* const dev = stm->Device_();
    NULL_PTR_RETURN_MSG(dev, RT_ERROR_DEVICE_NULL);
    rtError_t error = RT_ERROR_NONE;
    Context* const rawCtx = stm->Context_();
    const bool hasContext = (rawCtx != nullptr);
    const ContextAcquire ctxGuard(rawCtx, ContextAccessMode::USER);
    Context* const curCtx = ctxGuard.get();
    if (hasContext && (curCtx == nullptr)) {
        return ctxGuard.error();
    }
    Device* const submitDev = (curCtx == nullptr) ? dev : curCtx->Device_();
    NULL_PTR_RETURN_MSG(submitDev, RT_ERROR_DEVICE_NULL);

    const int32_t streamId = stm->Id_();
    TaskInfo taskSubmit = {};
    rtError_t errorReason;
    TaskInfo* rtBarrierTask = stm->AllocTask(&taskSubmit, TS_TASK_TYPE_BARRIER, errorReason);
    NULL_PTR_RETURN(rtBarrierTask, errorReason);
    const auto submitBarrierTask = [&]() -> rtError_t {
        error = BarrierTaskInit(rtBarrierTask, taskInfo, stm, flag);
        ERROR_GOTO_MSG_INNER(
            error, ERROR_RECYCLE, "Failed to init barrier task, stream_id=%d, task_id=%hu, retCode=%#x.",
            streamId, rtBarrierTask->id, error);

        error = submitDev->SubmitTask(rtBarrierTask, (curCtx != nullptr) ? curCtx->TaskGenCallback_() : nullptr);
        ERROR_GOTO_MSG_INNER(
            error, ERROR_RECYCLE, "Failed to submit barrier task, stream_id=%d, task_id=%hu, retCode=%#x.",
            streamId, rtBarrierTask->id, error);

        GET_THREAD_TASKID_AND_STREAMID(rtBarrierTask, streamId);
        return error;
ERROR_RECYCLE:
        (void)submitDev->GetTaskFactory()->Recycle(rtBarrierTask);
        return error;
    };

    if (curCtx != nullptr) {
        return submitBarrierTask();
    }
    return submitBarrierTask();
}

} // namespace runtime
} // namespace cce
