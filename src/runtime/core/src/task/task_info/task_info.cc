/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "stream.hpp"
#include "model_execute_task.h"
#include "runtime.hpp"
#include "driver.hpp"
#include "thread_local_container.hpp"
#include "stars_cond_isa_helper.hpp"
#include "event.hpp"
#include "notify.hpp"
#include "task_fail_callback_manager.hpp"
#include "device/device_error_proc.hpp"
#include "hwts.hpp"
#include "stars_common_task.h"
#include "task_manager.h"
#include "model.hpp"
#include "error_code.h"
#include "davinci_kernel_task.h"
#include "rdma_task.h"
#include "stub_task.hpp"

namespace cce {
namespace runtime {

#if F_DESC("SqeUpdateTaskInit")
rtError_t SqeUpdateTaskInit(TaskInfo* taskInfo, TaskInfo * const updateTask, void * const updateArgHandle)
{
    TaskCommonInfoInit(taskInfo);
    taskInfo->type = TS_TASK_TYPE_TASK_SQE_UPDATE;
    taskInfo->typeName = "TASK_SQE_UPDATE";
    AicTaskInfo *aicTaskInfo = &(updateTask->u.aicTaskInfo);
    taskInfo->u.sqeUpdateTask.funcPtr = aicTaskInfo->funcAddr;
    taskInfo->u.sqeUpdateTask.funcDesc = RtPtrToValue(aicTaskInfo->comm.args);
    taskInfo->u.sqeUpdateTask.literalSrcAddr = static_cast<uint64_t>(aicTaskInfo->blockDimOffset);
    taskInfo->u.sqeUpdateTask.literalSize = 0;
    taskInfo->u.sqeUpdateTask.literalSize |= static_cast<uint32_t>(aicTaskInfo->infMode);
    taskInfo->u.sqeUpdateTask.blockDim = aicTaskInfo->comm.dim;
    taskInfo->u.sqeUpdateTask.desStreamId = updateTask->stream->Id_();
    taskInfo->u.sqeUpdateTask.desTaskId = updateTask->id;
    taskInfo->u.sqeUpdateTask.schemMode = aicTaskInfo->schemMode;
    taskInfo->u.sqeUpdateTask.updateArgHandle = updateArgHandle;
    return RT_ERROR_NONE;
}
#endif

}  // namespace runtime
}  // namespace cce
