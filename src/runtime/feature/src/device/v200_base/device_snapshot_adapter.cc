/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "device_snapshot.hpp"
#include "stream.hpp"
#include "device.hpp"
#include "kernel.hpp"
#include "runtime.hpp"
#include "context.hpp"
#include "inner_thread_local.hpp"
#include "error_message_manage.hpp"
#include "uma_arg_loader.hpp"
#include "memcpy_c.hpp"

namespace cce {
namespace runtime {

void DeviceSnapshot::RecordArgsAddrAndSize(TaskInfo *const task)
{
    if (task->type == TS_TASK_TYPE_KERNEL_AICORE || task->type == TS_TASK_TYPE_KERNEL_AIVEC) {
        void *args = task->u.aicTaskInfo.comm.args;
        const size_t size = task->u.aicTaskInfo.comm.argsSize;
        AddOpVirtualAddr(args, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_KERNEL_AICPU) {
        void *args = task->u.aicpuTaskInfo.comm.args;
        const size_t size = task->u.aicpuTaskInfo.comm.argsSize;
        AddOpVirtualAddr(args, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_FUSION_KERNEL) {
        // GetArgsInfoForFusionKernelTask
        void *args = task->u.fusionKernelTask.args;
        const size_t size = task->u.fusionKernelTask.argsSize;
        AddOpVirtualAddr(args, static_cast<size_t>(size));
    } else {
        // do nothing
    }
    return;
}

void DeviceSnapshot::RecordOpAddrAndSize(const Stream *const stm)
{
    uint16_t head = 0U;
    uint16_t tail = 0U;
    (dynamic_cast<TaskResManageDavid *>(stm->taskResMang_))->GetHeadTail(head, tail);
    RT_LOG(RT_LOG_INFO, "stream_id=%d, head=%hu, tail=%hu.", stm->Id_(), head, tail);
    TaskInfo *nextTask = nullptr;
    for (uint32_t i = head; i < tail;) {
        nextTask = (dynamic_cast<TaskResManageDavid *>(stm->taskResMang_))->GetTaskInfo(i);
        if (unlikely(nextTask == nullptr)) {
            i++;
            continue;
        }
        RT_LOG(RT_LOG_DEBUG, "stream_id==%d, taskId=%u, type=%d.", stm->Id_(), nextTask->id, nextTask->type);
        RecordArgsAddrAndSize(nextTask);
        RecordFuncCallAddrAndSize(nextTask);
        i = static_cast<uint32_t>(nextTask->id) + nextTask->sqeNum;
    }
    return;
}

}
} // namespace cce
