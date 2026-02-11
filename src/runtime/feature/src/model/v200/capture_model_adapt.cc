/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "capture_model.hpp"
#include "context.hpp"
#include "task_info.h"
#include "stream_david.hpp"
#include "memory_task.h"
#include "task.hpp"

namespace cce {
namespace runtime {

rtError_t CaptureModel::BindSqCqAndSendSqe(void)
{
    rtError_t error = BindSqCq();
    ERROR_RETURN_MSG_INNER(error, "bind sq cq failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    error = UpdateAsyncDmaTask();
    ERROR_RETURN_MSG_INNER(error, "update sqe failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    error = SendSqe();
    ERROR_RETURN_MSG_INNER(error, "send sqe failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    error = BindStreamToModel();
    ERROR_RETURN_MSG_INNER(error, "bind stream to model failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));
    
    error = ConfigSqTail();
    ERROR_RETURN_MSG_INNER(error, "config sq tail failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    return error;
}

rtError_t CaptureModel::UpdateAsyncDmaTask(void)
{
    rtError_t error = RT_ERROR_NONE;
    errno_t ret = 0U;
    TaskFactory * const taskFactory = Context_()->Device_()->GetTaskFactory();
    NULL_PTR_RETURN_MSG(taskFactory, RT_ERROR_INVALID_VALUE);
    /*
        场景1:acl graph下的ub dma task, 延迟获取sq id, 刷新memcpy sqe
        场景2:sqe update, 从memcpy改成直接刷新aic/aiv/fusion的sqe
    */
   size_t size = sizeof(rtDavidSqe_t);
    for (auto stm : StreamList_()) {
        DavidStream *davidStm = static_cast<DavidStream *>(stm);
        const std::list<uint16_t> &taskIdList = davidStm->GetAsyncDmaTaskList();
        for (const auto &taskId : taskIdList) {
            size = sizeof(rtDavidSqe_t);
            // TODO: 这里的task id应该是task sn? 要确认taskFactory 中task id分配策略
            TaskInfo * taskInfo = taskFactory->GetTask(stm->Id_(), taskId);
            rtDavidSqe_t sqe = {};
            if (taskInfo->type == TS_TASK_TYPE_MEMCPY) {
                // ub dma
                error = ConvertAsyncDma(taskInfo, nullptr);
                ERROR_RETURN_MSG_INNER(error, "Convert async dma task failed, retCode=%#x.", error);
            } else if (taskInfo->type == TS_TASK_TYPE_FUSION_KERNEL) {
                size *= taskInfo->u.fusionKernelTask.sqeLen;
            }
            ToConstructDavidSqe(taskInfo, &sqe, stm->GetSqBaseAddr());
            ret = memcpy_s(RtPtrToPtr<void *>(RtPtrToValue(stm->GetSqeBuffer()) + sizeof(rtDavidSqe_t) * taskInfo->pos),
                size, RtPtrToPtr<void *, rtDavidSqe_t *>(&sqe), size);
            COND_RETURN_ERROR_MSG_INNER((ret != EOK), RT_ERROR_INVALID_VALUE,
                "Update async dma task, memcpy failed, retCode=%#x", static_cast<uint32_t>(ret));
        }
        davidStm->ClearAsyncDmaTaskList();
    }
    return error;
}

} // namespace runtime
} // namespace cce