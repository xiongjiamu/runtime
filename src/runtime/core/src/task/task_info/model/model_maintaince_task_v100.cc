/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "stream.hpp"
#include "runtime.hpp"
#include "context.hpp"
#include "model.hpp"
#include "notify.hpp"
#include "task_info_v100.h"
#include "model_maintaince_task.h"

namespace cce {
namespace runtime {

#if F_DESC("ModelMaintainceTask")

void ConstructSqeForModelMaintainceTask(TaskInfo * const taskInfo, rtStarsSqe_t * const command)
{
    ModelMaintainceTaskInfo * const modelMaintainceTaskInfo = &(taskInfo->u.modelMaintainceTaskInfo);
    Stream * const stream = taskInfo->stream;

    RtStarsPhSqe * const sqe = &(command->phSqe);
    sqe->type = RT_STARS_SQE_TYPE_PLACE_HOLDER;
    sqe->pre_p = 1U;
    sqe->wr_cqe = stream->GetStarsWrCqeFlag();
    sqe->task_type = TS_TASK_TYPE_MODEL_MAINTAINCE;
    sqe->rt_streamID = static_cast<uint16_t>(stream->Id_());
    sqe->task_id = taskInfo->id;
    sqe->kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;

    sqe->u.model_maintaince_info.model_id = static_cast<uint16_t>(modelMaintainceTaskInfo->model->Id_());
    sqe->u.model_maintaince_info.stream_id = static_cast<uint16_t>(modelMaintainceTaskInfo->opStream->Id_());
    sqe->u.model_maintaince_info.operation = static_cast<uint16_t>(modelMaintainceTaskInfo->type);
    sqe->u.model_maintaince_info.stream_type = static_cast<uint16_t>(modelMaintainceTaskInfo->streamType);
    sqe->u.model_maintaince_info.first_task_id = static_cast<uint16_t>(modelMaintainceTaskInfo->firstTaskId);

    const int32_t type = static_cast<int32_t>(modelMaintainceTaskInfo->type);
    switch (type) {
        case MMT_STREAM_ADD:
            sqe->u.model_maintaince_info.streamExecTimesAddr = modelMaintainceTaskInfo->execTimesSvmOffset;
            modelMaintainceTaskInfo->opStream->SetBindFlag(true);
            PrintSqe(command, "ModelBindTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, bind stream_id=%hu to modelId=%hu, task_id=%hu",
                type, stream->Device_()->Id_(), sqe->u.model_maintaince_info.stream_id,
                sqe->u.model_maintaince_info.model_id, taskInfo->id);
            break;
        case MMT_STREAM_DEL:
            modelMaintainceTaskInfo->opStream->SetBindFlag(false);
            PrintSqe(command, "ModelUnbindTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, unbind stream_id=%hu from modelId=%hu,"
                "task_id=%hu", type, stream->Device_()->Id_(), sqe->u.model_maintaince_info.stream_id,
                sqe->u.model_maintaince_info.model_id, taskInfo->id);
            break;
        case MMT_MODEL_PRE_PROC:
            sqe->u.model_maintaince_info.executor_flag = MODEL_EXECUTOR_RESERVED;
            if (modelMaintainceTaskInfo->model->ModelExecuteType() == EXECUTOR_AICPU) {
                sqe->u.model_maintaince_info.executor_flag = MODEL_EXECUTOR_AICPU;
            } else {
                if (modelMaintainceTaskInfo->model->GetModelType() == RT_MODEL_CAPTURE_MODEL) {
                    sqe->u.model_maintaince_info.executor_flag = MODEL_EXECUTOR_CAPTURE;
                }
                sqe->u.model_maintaince_info.endgraph_notify_id =
                    static_cast<uint16_t>(modelMaintainceTaskInfo->model->GetEndGraphNotify()->GetNotifyId());
            }
            PrintSqe(command, "ModelPreProcTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, pre proc stream_id=%hu of modelId=%hu,"
                "endgraphNotifyId=%hu, taskId=%hu, executorFlag=%u.", type, stream->Device_()->Id_(),
                sqe->u.model_maintaince_info.stream_id, sqe->u.model_maintaince_info.model_id,
                sqe->u.model_maintaince_info.endgraph_notify_id, taskInfo->id, sqe->u.model_maintaince_info.executor_flag);
            break;
        case MMT_MODEL_LOAD_COMPLETE:
            PrintSqe(command, "ModelLoadCompleteTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, load complete stream_id=%hu of modelId=%hu,"
                "task_id=%hu", type, stream->Device_()->Id_(), sqe->u.model_maintaince_info.stream_id,
                sqe->u.model_maintaince_info.model_id, taskInfo->id);
            break;
        case MMT_MODEL_ABORT:
            PrintSqe(command, "ModelAbortTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, abort stream_id=%hu of modelId=%hu, task_id=%hu",
                type, stream->Device_()->Id_(), sqe->u.model_maintaince_info.stream_id,
                sqe->u.model_maintaince_info.model_id, taskInfo->id);
            break;
        default:
            PrintSqe(command, "ModelMaintainceTask");
            RT_LOG(RT_LOG_INFO, "model maintaince type=%d, device_id=%u, stream_id=%hu, modelId=%hu, task_id=%hu",
                type, stream->Device_()->Id_(), sqe->u.model_maintaince_info.stream_id,
                sqe->u.model_maintaince_info.model_id, taskInfo->id);
            break;
    }
    return;
}

#endif

}  // namespace runtime
}  // namespace cce
