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
#include "stars_cond_isa_helper.hpp"
#include "context.hpp"
#include "aclgraph_cond_task.h"

namespace cce {
namespace runtime {

#if F_DESC("aclgraph condition task")
rtError_t AllocFuncCallMemForCaptureCondTask(TaskInfo* taskInfo)
{
    CaptureConditionTaskInfo *condTaskInfo = &(taskInfo->u.captureCondTask);
    condTaskInfo->funCallMemSize = static_cast<uint64_t>(sizeof(RtStarsCaptureModeIfCondFc)); // todo 取最大的size

    void *devMem = nullptr;
    const auto dev = taskInfo->stream->Device_();
    const uint64_t allocSize = condTaskInfo->funCallMemSize + TS_STARS_COND_DFX_SIZE + FUNC_CALL_INSTR_ALIGN_SIZE;
    const rtError_t ret = dev->Driver_()->DevMemAlloc(&devMem, allocSize, RT_MEMORY_DDR, dev->Id_());
    COND_RETURN_ERROR((ret != RT_ERROR_NONE) || (devMem == nullptr), ret,
                      "alloc func call memory failed,retCode=%#x,size=%" PRIu64 "(bytes),dev_id=%u",
                      ret, condTaskInfo->funCallMemSize, dev->Id_());
    condTaskInfo->baseFuncCallSvmMem = devMem;
    // instr addr should align to 256b
    if ((RtPtrToValue<void *>(devMem) & 0xFFULL) != 0ULL) {
        // 2 ^ 8 is 256 align
        const uintptr_t devMemAlign = (((RtPtrToValue<void *>(devMem)) >> 8U) + 1UL) << 8U;
        devMem = RtPtrToPtr<void *, uintptr_t>(devMemAlign);
    }
    condTaskInfo->funcCallSvmMem = devMem;
    condTaskInfo->dfxPtr = RtValueToPtr<void *>(RtPtrToValue(condTaskInfo->funcCallSvmMem) +
        condTaskInfo->funCallMemSize);

    return RT_ERROR_NONE;
}

rtError_t FreeFuncCallMemForCaptureCondTask(TaskInfo * const taskInfo)
{
    CaptureConditionTaskInfo *condTaskInfo = &(taskInfo->u.captureCondTask);
    if (condTaskInfo->baseFuncCallSvmMem != nullptr) {
        const auto dev = taskInfo->stream->Device_();
        const rtError_t ret = dev->Driver_()->DevMemFree(condTaskInfo->baseFuncCallSvmMem, dev->Id_());
        COND_RETURN_ERROR(ret != RT_ERROR_NONE, ret,
            "Free func call svm mem free failed,retCode=%#x,dev_id=%u.", ret, dev->Id_());
        condTaskInfo->baseFuncCallSvmMem = nullptr;
        condTaskInfo->funcCallSvmMem = nullptr;
        condTaskInfo->dfxPtr = nullptr;
    }

    condTaskInfo->funCallMemSize = 0UL;
    return RT_ERROR_NONE;
}

void CaptureModelCondTaskUnInit(TaskInfo * const taskInfo)
{
    (void)FreeFuncCallMemForCaptureCondTask(taskInfo);
}

void CaptureCondTaskInit(TaskInfo *taskInfo, rtCondTaskParams params)
{
    CaptureConditionTaskInfo *condTaskInfo = &(taskInfo->u.captureCondTask);
    TaskCommonInfoInit(taskInfo);
    tsk->typeName = "CONDITION_OP";
    tsk->type = TS_TASK_TYPE_CAPTURE_CONDITION;
    condTaskInfo->size = params.size;
    condTaskInfo->type = params.type;

    rtError_t ret = AllocFuncCallMemForCaptureCondTask(taskInfo);
    ERROR_RETURN(ret, "Alloc func call svm failed,retCode=%#x.", ret);

    // todo 这里无法constuct 得等最后搞个ReConstructStreamActiveTaskFc，
    // todo 遍历Capture model，通过pos -> handle -> submodels逐个进行cond handle sqe的构造

    return;
}

uint32_t ReConstructCaptureModelCondTaskFc(TaskInfo *taskInfo)
{

    return RT_ERROR_NONE;
}

uint32_t GetSendSqeNumForCaptureModelCondTask(const TaskInfo * const taskInfo)
{
    return CAPTURE_MODEL_COND_TASK_SQE_NUM;
}

void ConstructSqeForCaptureModelCondTask(TaskInfo* taskInfo, rtStarsSqe_t *const command)
{
    Stream * const stm = taskInfo->stream;
    CaptureConditionTaskInfo* captureCondTask = &(taskInfo->u.captureCondTask);
    RtStarsFunctionCallSqe &sqe = command->fuctionCallSqe;
    sqe.kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;
    sqe.csc = 1U;
    sqe.sqeHeader.l1_lock = 0U;
    sqe.sqeHeader.l1_unlock = 0U;
    sqe.sqeHeader.type = RT_STARS_SQE_TYPE_COND;
    sqe.sqeHeader.wr_cqe = stm->GetStarsWrCqeFlag();
    sqe.sqeHeader.block_dim = 0U;
    sqe.sqeHeader.rt_stream_id = static_cast<uint16_t>(stm->Id_());
    sqe.sqeHeader.task_id = taskInfo->id;
    sqe.conds_sub_type = CONDS_SUB_TYPE_CAPTURE_MODEL_COND;

    const uint64_t funcAddr = RtPtrToValue(streamSwitchTask->funcCallSvmMem);

    // func call size is rs2[19:0]*4Byte
    ConstructFunctionCallInstr(funcAddr, (streamSwitchTask->funCallMemSize / 4UL), sqe);

    PrintSqe(command, "StreamSwitchTask");
    RT_LOG(RT_LOG_INFO, "StreamSwitchTask current stream_id=%d task_id=%hu true_stream_id_=%u.",
        stm->Id_(), taskInfo->id, streamSwitchTask->trueStreamId);

    return;
}
#endif

}  // namespace runtime
}  // namespace cce
