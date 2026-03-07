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
#include "kernel.hpp"

namespace cce {
namespace runtime {

void DeviceSnapshot::RecordArgsAddrAndSize(TaskInfo *const task)
{
    if (task->type == TS_TASK_TYPE_KERNEL_AICORE || task->type == TS_TASK_TYPE_KERNEL_AIVEC) {
        // mix scene
        if ((task->u.aicTaskInfo.kernel != nullptr) &&
            (task->u.aicTaskInfo.kernel->GetMixType() != NO_MIX)) {
                void *contextAddr = task->u.aicTaskInfo.descAlignBuf;
                AddOpVirtualAddr(contextAddr, static_cast<size_t>(sizeof(rtFftsPlusMixAicAivCtx_t)));
        } 
        // no mix scene
        void *args = task->u.aicTaskInfo.comm.args;
        const size_t size = task->u.aicTaskInfo.comm.argsSize;
        AddOpVirtualAddr(args, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_KERNEL_AICPU) {
        void *args = task->u.aicpuTaskInfo.comm.args;
        const size_t size = task->u.aicpuTaskInfo.comm.argsSize;
        AddOpVirtualAddr(args, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_FFTS_PLUS) {
        FftsPlusTaskInfo *fftsPlusTask = &task->u.fftsPlusTask;
        void* contextAddr = fftsPlusTask->descAlignBuf;
        const size_t size = fftsPlusTask->descBufLen;
        AddOpVirtualAddr(contextAddr, static_cast<size_t>(size));
    } else {
        // do nothing
    }
    return;
}

void DeviceSnapshot::RecordOpAddrAndSize(const Stream *const stm)
{
    const std::vector<uint16_t>& taskIds = stm->GetDelayRecycleTaskId();
    const size_t size = taskIds.size();
    Device *dev = stm->Device_();
    for (uint16_t i = 0U; i < size; i++) {
        const uint16_t taskId = taskIds[i];
        TaskInfo *task = dev->GetTaskFactory()->GetTask(stm->Id_(), taskId);
        if (task == nullptr) {
            RT_LOG(RT_LOG_WARNING, "get task is nullptr, stream_id=%d, task_id=%u.", stm->Id_(), taskId);
            continue;
        }
        RT_LOG(RT_LOG_DEBUG, "stream_id==%d, taskId=%u, type=%d.", stm->Id_(), taskId, task->type);
        RecordArgsAddrAndSize(task);
        RecordFuncCallAddrAndSize(task);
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
    } else if (task->type == TS_TASK_TYPE_RDMA_PI_VALUE_MODIFY) {
        RdmaPiValueModifyInfo *rdmaPiValueModifyInfo = &(task->u.rdmaPiValueModifyInfo);
        void *addr = rdmaPiValueModifyInfo->funCallMemAddr;
        const size_t size = rdmaPiValueModifyInfo->funCallMemSize;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_STREAM_ACTIVE) {
        StreamActiveTaskInfo *streamActiveTask = &(task->u.streamactiveTask);
        void *addr = streamActiveTask->funcCallSvmMem;
        const size_t size = streamActiveTask->funCallMemSize;
        AddOpVirtualAddr(addr, static_cast<size_t>(size));
    } else if (task->type == TS_TASK_TYPE_MODEL_TASK_UPDATE) {
        MdlUpdateTaskInfo *mdlUpdateTaskInfo = &(task->u.mdlUpdateTask);
        const size_t size = mdlUpdateTaskInfo->tilingTabLen * sizeof(TilingTabl);
        void *addr = mdlUpdateTaskInfo->tilingTabAddr;
        AddOpVirtualAddr(addr, size);
        AddOpVirtualAddr(mdlUpdateTaskInfo->tilingKeyAddr, sizeof(uint64_t));
        AddOpVirtualAddr(mdlUpdateTaskInfo->blockDimAddr, sizeof(uint64_t));
    } else {
        // do nothing
    }
    return;
}

}
} // namespace cce
