/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "memory_c.hpp"

#include "common/inner_thread_local.hpp"
#include "context/context.hpp"
#include "device.hpp"
#include "memory_task.h"
#include "task.hpp"

namespace cce {
namespace runtime {

rtError_t MemWriteValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    UNUSED(flag);
    const int32_t streamId = stm->Id_();
    rtError_t errorReason;

    TaskInfo taskSubmit = {};
    TaskInfo *rtMemWriteValueTask = stm->AllocTask(&taskSubmit, TS_TASK_TYPE_MEM_WRITE_VALUE, errorReason);
    NULL_PTR_RETURN(rtMemWriteValueTask, errorReason);

    rtError_t error = MemWriteValueTaskInit(rtMemWriteValueTask, devAddr, value);
    MemWriteValueTaskInfo *memWriteValueTask = &rtMemWriteValueTask->u.memWriteValueTask;
    ERROR_GOTO(error, ERROR_RECYCLE, "mem write value task init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
        streamId, rtMemWriteValueTask->id, static_cast<uint32_t>(error));
    rtMemWriteValueTask->typeName = "MEM_WRITE_VALUE";
    rtMemWriteValueTask->type = TS_TASK_TYPE_MEM_WRITE_VALUE;
    memWriteValueTask->awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_64BIT;
    error = stm->Device_()->SubmitTask(rtMemWriteValueTask, stm->Context_()->TaskGenCallback_());
    ERROR_GOTO(error, ERROR_RECYCLE, "mem write value task submit failed, retCode=%#x", static_cast<uint32_t>(error));

    GET_THREAD_TASKID_AND_STREAMID(rtMemWriteValueTask, stm->AllocTaskStreamId());
    return error;
ERROR_RECYCLE:
    (void)stm->Device_()->GetTaskFactory()->Recycle(rtMemWriteValueTask);
    return error;
}

rtError_t MemWaitValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    const int32_t streamId = stm->Id_();
    rtError_t errorReason;

    TaskInfo taskSubmit = {};
    TaskInfo *rtMemWaitValueTask = stm->AllocTask(&taskSubmit, TS_TASK_TYPE_MEM_WAIT_VALUE, errorReason, MEM_WAIT_SQE_NUM);
    NULL_PTR_RETURN(rtMemWaitValueTask, errorReason);

    rtMemWaitValueTask->typeName = "MEM_WAIT_VALUE";
    rtMemWaitValueTask->type = TS_TASK_TYPE_MEM_WAIT_VALUE;
    rtError_t error = MemWaitValueTaskInit(rtMemWaitValueTask, devAddr, value, flag);
    MemWaitValueTaskInfo *memWaitValueTask = &rtMemWaitValueTask->u.memWaitValueTask;
    ERROR_GOTO(error, ERROR_RECYCLE, "mem wait value init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
        streamId, rtMemWaitValueTask->id, static_cast<uint32_t>(error));
    memWaitValueTask->awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_64BIT;
    error = stm->Device_()->SubmitTask(rtMemWaitValueTask, stm->Context_()->TaskGenCallback_());
    ERROR_GOTO(error, ERROR_RECYCLE, "mem wait value task submit failed, retCode=%#x", static_cast<uint32_t>(error));

    GET_THREAD_TASKID_AND_STREAMID(rtMemWaitValueTask, stm->AllocTaskStreamId());
    return error;
ERROR_RECYCLE:
    (void)stm->Device_()->GetTaskFactory()->Recycle(rtMemWaitValueTask);
    return error;
}

} // namespace runtime
} // namespace cce
