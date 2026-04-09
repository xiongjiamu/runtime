/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "label_c.hpp"
#include "context/context.hpp"
#include "stream.hpp"
#include "task/task_info.hpp"
#include "cond_op_stream_task.h"
#include "error_message_manage.hpp"
#include "task/task.hpp"
#include "common/inner_thread_local.hpp"
#include "context_guard.hpp"

namespace cce {
namespace runtime {

rtError_t CondLabelSwitchByIndex(void* const ptr, const uint32_t maxIndex, void* const labelInfoPtr, Stream* const stm)
{
    const int32_t streamId = stm->Id_();
    rtError_t error = RT_ERROR_NONE;
    const ContextAcquire ctxGuard((stm == nullptr) ? nullptr : stm->Context_(), ContextAccessMode::USER);
    Context* const ctx = ctxGuard.get();
    COND_RETURN_ERROR_MSG_INNER(ctx == nullptr, ctxGuard.error(), "Get stream context failed, stream_id=%d.", streamId);
    Device* const dev = ctx->Device_();
    NULL_PTR_RETURN_MSG(dev, RT_ERROR_DEVICE_NULL);

    TaskInfo taskSubmit = {};
    rtError_t errorReason;
    TaskInfo* rtStreamLabelSwitchIndexTask =
        stm->AllocTask(&taskSubmit, TS_TASK_TYPE_STREAM_LABEL_SWITCH_BY_INDEX, errorReason);
    NULL_PTR_RETURN_MSG(rtStreamLabelSwitchIndexTask, errorReason);

    error = StreamLabelSwitchByIndexTaskInit(rtStreamLabelSwitchIndexTask, ptr, maxIndex, labelInfoPtr);
    ERROR_GOTO_MSG_INNER(
        error, ERROR_RECYCLE, "Failed to init stream_label_switch_by_index task, stream_id=%d, task_id=%hu, retCode=%#x.",
        streamId, rtStreamLabelSwitchIndexTask->id, error);

    error = dev->SubmitTask(rtStreamLabelSwitchIndexTask, ctx->TaskGenCallback_());
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit stream_label_switch_by_index task, retCode=%#x.", error);

    GET_THREAD_TASKID_AND_STREAMID(rtStreamLabelSwitchIndexTask, streamId);
    return error;

ERROR_RECYCLE:
    (void)dev->GetTaskFactory()->Recycle(rtStreamLabelSwitchIndexTask);
    return error;
}

} // namespace runtime
} // namespace cce
