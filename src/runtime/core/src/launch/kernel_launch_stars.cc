/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "kernel_launch_c.hpp"
#include "kernel.hpp"
#include "context.hpp"
#include "osal.hpp"
#include "arg_loader.hpp"
#include "task_info.hpp"
#include "davinci_kernel_task.h"
#include "capture_model_utils.hpp"

namespace cce {
namespace runtime {

rtError_t UnifiedLaunchKernelWithHostArgs(Kernel * const kernel, const uint32_t coreDim, Stream *stm,
    const TaskCfg * const taskCfg, void *hostArgs, const uint32_t argsSize,
    rtHostInputInfo_t *placeHolderArray, const uint32_t placeHolderNum, const bool isLaunchVec)
{
    TaskInfo submitTask = {};
    uint64_t kernelPc1 = 0ULL;
    uint64_t kernelPc2 = 0ULL;
    uint8_t mixType = NO_MIX;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    TaskInfo *kernTask = nullptr;
    rtError_t error = RT_ERROR_NONE;
    ArgLoaderResult result = {};
    Program *refProg = nullptr;
    Program * const prog = kernel->Program_();
    NULL_PTR_RETURN_MSG(prog, RT_ERROR_PROGRAM_NULL);

    error = kernel->GetFunctionDevAddr(kernelPc1, kernelPc2);
    ERROR_RETURN_MSG_INNER(error, "Launch kernel failed, get function address failed.");

    rtArgsEx_t argsInfo = {};
    argsInfo.args = hostArgs;
    argsInfo.argsSize = argsSize;
    argsInfo.hostInputInfoPtr = placeHolderArray;
    argsInfo.hostInputInfoNum = placeHolderNum;
    argsInfo.isNoNeedH2DCopy = 0U;

    rtKernelAttrType kernelAttrType = kernel->GetKernelAttrType();
    AicTaskInfo *aicTask = nullptr;
    bool copyFlag = true;
    bool mixOpt = false;
    rtError_t errorReason;
    bool isNeedAllocSqeDevBuf = false;

    Context * const curCtx = stm->Context_();
    NULL_PTR_RETURN_MSG(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const device = stm->Device_();
    NULL_PTR_RETURN_MSG(device, RT_ERROR_DEVICE_NULL);

    TIMESTAMP_BEGIN(rtKernelLaunch_AllocTask);
    kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason, 1U, UpdateTaskFlag::SUPPORT);
    TIMESTAMP_END(rtKernelLaunch_AllocTask);
    COND_RETURN_ERROR_MSG_INNER(kernTask == nullptr, errorReason, "Failed to alloc task, stream_id=%d."
        " retCode=%#x.", stm->Id_(), errorReason);

    error = GetPrefetchCntAndMixTypeWithKernel(kernel, prefetchCnt1, prefetchCnt2, mixType);
    if (device->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX)) {
        mixType = static_cast<uint8_t>(NO_MIX);
    }

    if (kernTask->isUpdateSinkSqe == 1U) {
        error = curCtx->UpdateTaskPrepare(kernTask, kernel, stm);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
            "Check kernel task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stm->Id_(), kernTask->id, error);
    }

    if ((mixType != NO_MIX) && (device->ArgLoader_()->CheckPcieBar()) &&
        (argsInfo.argsSize <= (PCIE_BAR_COPY_SIZE - CONTEXT_ALIGN_LEN)) && !stm->NonSupportModelCompile() &&
        !(stm->IsTaskGrouping()) && (kernTask->isUpdateSinkSqe == 0U)) {
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoadAllForMix);
        error = device->ArgLoader_()->LoadForMix(&argsInfo, stm, &result, mixOpt);
        TIMESTAMP_END(rtKernelLaunch_ArgLoadAllForMix);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Mix Failed to load args, stream_id=%d,"
                              " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else if (((argsInfo.argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
               (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernTask)) ||
               (kernTask->isUpdateSinkSqe == 1U)) {
        TIMESTAMP_BEGIN(rtLaunchKernel_ArgLoadAll);
        error = device->ArgLoader_()->Load(&argsInfo, stm, &result);
        TIMESTAMP_END(rtLaunchKernel_ArgLoadAll);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to load args, stream_id=%d, retCode=%#x.",
                             stm->Id_(), error);
        copyFlag = false;
    } else {
        // do nothing
    }

    if (device->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX)) {
        TransDavinciTaskToVectorCore(stm->Flags(), kernelPc2, kernelPc1, mixType, kernelAttrType, isLaunchVec);
    }

    error = CheckMixKernelValid(mixType, kernelPc2);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
        "Mix kernel check failed, stream_id=%d, task_id=%hu, kernelAttrType=%d, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelAttrType, error);

    COND_PROC(((kernTask->isUpdateSinkSqe == 1U) && (!(kernTask->stream->IsSoftwareSqEnable()))), isNeedAllocSqeDevBuf = true);

    AicTaskInit(kernTask, kernelAttrType, static_cast<uint16_t>(coreDim), 0, taskCfg, isNeedAllocSqeDevBuf);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
        "Init kernel task failed, stream_id=%d, task_id=%hu, kernelAttrType=%d, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelAttrType, error);

    aicTask = &kernTask->u.aicTaskInfo;
    if (copyFlag) {
        aicTask->argsInfo = &argsInfo;
    }

    aicTask->mixOpt = mixOpt;
    aicTask->funcAddr = kernelPc1;
    aicTask->kernel = const_cast<Kernel *>(kernel);
    aicTask->progHandle = prog;
    aicTask->funcAddr1 = kernelPc2;
    kernel->SetPrefetchCnt1_(prefetchCnt1);
    kernel->SetPrefetchCnt2_(prefetchCnt2);

    RT_LOG(RT_LOG_INFO, "kernel info : device_id=%u, stream_id=%d, task_id=%hu, kernelAttrType=%d, kernel_name=%s, arg_size=%u, "
        "coreDim=%u, taskRation=%u, funcType=%u, addr1=0x%llx, addr2=0x%llx, "
        "mixType=%u, kernelFlag=0x%x, qos=%u, partId=%u, schemMode=%u, infoAddr=%p, atomicIndex=%lu, "
        "prefetchCnt1=%u, prefetchCnt2=%u, isNoNeedH2DCopy=%u.",
        device->Id_(), stm->Id_(), kernTask->id, kernelAttrType, kernel->Name_().c_str(),
        argsInfo.argsSize, coreDim, kernel->GetTaskRation(), kernel->GetFuncType(), kernelPc1, kernelPc2,
        mixType, aicTask->comm.kernelFlag, aicTask->qos, aicTask->partId, aicTask->schemMode,
        aicTask->inputArgsSize.infoAddr, aicTask->inputArgsSize.atomicIndex,
        prefetchCnt1, prefetchCnt2, argsInfo.isNoNeedH2DCopy);

    TIMESTAMP_BEGIN(rtLaunchKernel_SubMit);
    error = curCtx->LaunchKernelSubmit(kernTask, stm, &argsInfo, result, nullptr);
    TIMESTAMP_END(rtLaunchKernel_SubMit);

    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "kernel launch submit failed.");
    return RT_ERROR_NONE;

ERROR_FREE:
    curCtx->LaunchKernelRecycle(result, kernTask, refProg);
    return error;
}

}  // namespace runtime
}  // namespace cce