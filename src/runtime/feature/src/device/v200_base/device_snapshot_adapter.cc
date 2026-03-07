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

void DeviceSnapshot::RecordFuncCallAddrAndSize(TaskInfo *const task)
{
    if (task->type == TS_TASK_TYPE_STREAM_SWITCH) {
        StreamSwitchTaskInfo* streamSwitchTask = &(task->u.streamswitchTask);
        void *addr = streamSwitchTask->funcCallSvmMem;
        const size_t size = streamSwitchTask->funCallMemSize;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_STREAM_LABEL_SWITCH_BY_INDEX) {
        StmLabelSwitchByIdxTaskInfo * stmLabelSwitchByIdxTaskInfo = &(task->u.stmLabelSwitchIdxTask);
        void *addr = stmLabelSwitchByIdxTaskInfo->funcCallSvmMem;
        const size_t size = stmLabelSwitchByIdxTaskInfo->funCallMemSize;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
        /* index type is uin32_t, device addr need 8 byte align */
        AddOpVirtualAddr(stmLabelSwitchByIdxTaskInfo->indexPtr, sizeof(uint64_t));
        const uint32_t labelMemSize = sizeof(rtLabelDevInfo) * stmLabelSwitchByIdxTaskInfo->max;
        AddOpVirtualAddr(stmLabelSwitchByIdxTaskInfo->labelInfoPtr, labelMemSize);
    } else if (task->type == TS_TASK_TYPE_MEM_WAIT_VALUE) {
        MemWaitValueTaskInfo *memWaitValueTask = &(task->u.memWaitValueTask);
        void *addr = memWaitValueTask->funcCallSvmMem2;
        size_t size = memWaitValueTask->funCallMemSize2;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
        AddOpVirtualAddr(RtPtrToPtr<void *>(memWaitValueTask->devAddr), sizeof(uint64_t)); // devAddr的有效内存位宽为64bit
    }  else if (task->type == TS_TASK_TYPE_STREAM_ACTIVE) {
        StreamActiveTaskInfo *streamActiveTask = &(task->u.streamactiveTask);
        void *addr = streamActiveTask->funcCallSvmMem;
        const size_t size = streamActiveTask->funCallMemSize;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_MODEL_TASK_UPDATE) {
        MdlUpdateTaskInfo *mdlUpdateTaskInfo = &(task->u.mdlUpdateTask);
        const size_t size = mdlUpdateTaskInfo->tilingTabLen * sizeof(TilingTablForDavid);
        void *addr = mdlUpdateTaskInfo->tilingTabAddr;
        AddOpVirtualAddr(addr, size);
        AddOpVirtualAddr(mdlUpdateTaskInfo->tilingKeyOffset, sizeof(uint64_t));
        AddOpVirtualAddr(mdlUpdateTaskInfo->blockDimOffset, sizeof(uint64_t));
    } else {
        // do nothing
    }
    return;
}

}
} // namespace cce
