/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "kernel.hpp"
#include "program.hpp"
#include "runtime.hpp"
#include "kernel_utils.hpp"
#include "davinci_kernel_task.h"
#include "para_convertor.hpp"
#include "capture_model.hpp"
#include "error_message_manage.hpp"
#include "task/task_info.hpp"
#include "stream_david.hpp"

namespace cce {
namespace runtime {

rtError_t GetPrefetchCnt(Kernel * const kernel)
{
    if (kernel->GetKernelAttrType() == RT_KERNEL_ATTR_TYPE_AICPU) {
        return RT_ERROR_NONE;
    }

    uint32_t icachePrefetchCnt1 = 0U;
    uint32_t icachePrefetchCnt2 = 0U;
    // 32KB, K=1024. aicore can prefetch 32KB at most.
    constexpr uint32_t aicoreIcachePrefetchSizeMax = 32768U;
    // 16KB, K=1024. aivector can prefetch 16KB at most.
    constexpr uint32_t aivectorIcachePrefetchSizeMax = 16384U;
    constexpr uint32_t prefetchUnits = 2048U;

    uint32_t restSize1 = 0U;
    uint32_t restSize2 = 0U;
    kernel->GetKernelLength(restSize1, restSize2);
    uint32_t prefetchMaxSize1 = 0U;
    uint32_t prefetchMaxSize2 = 0U;

    const uint8_t mixtype = kernel->GetMixType();
    switch (kernel->GetKernelAttrType()) {
        case RT_KERNEL_ATTR_TYPE_AICORE:
        case RT_KERNEL_ATTR_TYPE_CUBE:
            prefetchMaxSize1 = aicoreIcachePrefetchSizeMax;
            break;
        case RT_KERNEL_ATTR_TYPE_VECTOR:
            prefetchMaxSize1 = aivectorIcachePrefetchSizeMax;
            break;
        case RT_KERNEL_ATTR_TYPE_MIX:
            prefetchMaxSize1 = aicoreIcachePrefetchSizeMax;
            prefetchMaxSize2 = aivectorIcachePrefetchSizeMax;
            break;
        default:
            RT_LOG(RT_LOG_ERROR, "get prefetch cnt failed, kernelAttrType=%d.", kernel->GetKernelAttrType());
            return RT_ERROR_INVALID_VALUE;
    }

    // Icache_prefetch_cnt:aic aiv prefetch instruction length, the unit is 2KB, K=1024
    const uint32_t restSizeCnt1 = restSize1 / prefetchUnits;
    const uint32_t prefetchMaxSizeCnt1 = prefetchMaxSize1 / prefetchUnits;
    icachePrefetchCnt1 = (restSizeCnt1 > prefetchMaxSizeCnt1) ? prefetchMaxSizeCnt1 : restSizeCnt1;
    if (mixtype == static_cast<uint8_t>(MIX_AIC_AIV_MAIN_AIC)) {
        const uint32_t restSizeCnt2 = restSize2 / prefetchUnits;
        const uint32_t prefetchMaxSizeCnt2 = prefetchMaxSize2 / prefetchUnits;
        icachePrefetchCnt2 = (restSizeCnt2 > prefetchMaxSizeCnt2) ? prefetchMaxSizeCnt2 : restSizeCnt2;
    }

    kernel->SetPrefetchCnt1_(icachePrefetchCnt1);
    kernel->SetPrefetchCnt2_(icachePrefetchCnt2);
    RT_LOG(RT_LOG_DEBUG, "get prefetch cnt success, kernel_name=%s, prefetchCnt1=%u, prefetchCnt2=%u, mixtype=%hu.",
           kernel->Name_().c_str(), kernel->PrefetchCnt1_(), kernel->PrefetchCnt2_(), mixtype);
    return RT_ERROR_NONE;
}

static rtError_t UpdateKernelTaskInfoWithArgsAndCfg(
    TaskInfo* const taskInfo, const Kernel* kernel, const rtArgsEx_t* argsInfo, const TaskCfg* taskCfg, uint32_t blockDim)
{
    Stream* stm = taskInfo->stream;
    DavidStream* davidStm = static_cast<DavidStream*>(stm);
    TaskUnInitProc(taskInfo);

    uint64_t kernelPc1 = 0ULL;
    uint64_t kernelPc2 = 0ULL;
    rtError_t error = kernel->GetFunctionDevAddr(kernelPc1, kernelPc2);
    ERROR_RETURN_MSG_INNER(error, "Failed to get kernel function address.");

    uint8_t mixType = kernel->GetMixType();
    error = CheckMixKernelValid(mixType, kernelPc2);
    ERROR_RETURN_MSG_INNER(error, "Failed to check mix kernel, kernelAttrType=%d, retCode=%#x.",
        kernel->GetKernelAttrType(), static_cast<uint32_t>(error));

    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    error = GetPrefetchCntAndMixTypeWithKernel(kernel, prefetchCnt1, prefetchCnt2, mixType);
    ERROR_RETURN_MSG_INNER(error, "Failed to get prefetch cnt, retCode=%#x.", static_cast<uint32_t>(error));

    DavidArgLoaderResult result = {};
    bool useArgPool = false;
    error = davidStm->LoadArgsInfo(const_cast<rtArgsEx_t*>(argsInfo), useArgPool, &result);
    ERROR_RETURN_MSG_INNER(error, "Failed to load args, useArgPool=%u, retCode=%#x.", useArgPool, static_cast<uint32_t>(error));

    const rtKernelAttrType kernelAttrType = kernel->GetKernelAttrType();
    AicTaskInit(taskInfo, kernelAttrType, static_cast<uint16_t>(blockDim), 0, taskCfg, false);

    AicTaskInfo* aicTask = &(taskInfo->u.aicTaskInfo);
    aicTask->kernel = const_cast<Kernel*>(kernel);
    aicTask->funcAddr = kernelPc1;
    aicTask->funcAddr1 = kernelPc2;

    SetKernelLaunchParams(stm, argsInfo, *taskInfo);
    aicTask->comm.argsSize = argsInfo->argsSize;
    aicTask->comm.args = result.kerArgs;
    aicTask->oldArgHandle = aicTask->comm.argHandle;
    if (result.handle != nullptr) {
        aicTask->comm.argHandle = result.handle;
        taskInfo->needPostProc = true;
    }
    taskInfo->stmArgPos = davidStm->GetArgPos();

    return RT_ERROR_NONE;
}

rtError_t UpdateKernelParams(TaskInfo* const taskInfo, rtTaskParams* const params)
{
    COND_RETURN_AND_MSG_OUTER(
        (taskInfo->type != TS_TASK_TYPE_KERNEL_AICORE && taskInfo->type != TS_TASK_TYPE_KERNEL_AIVEC),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", taskInfo->type, "taskInfo->type", "0:AI core task or 66:AI vector task");
    COND_RETURN_AND_MSG_OUTER((params->taskGrp != nullptr),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", params->taskGrp, "params->taskGrp", "NULL pointer");

    const rtKernelTaskParams* kernelTaskParams = &(params->kernelTaskParams);
    Kernel* const kernel = RtPtrToPtr<Kernel*>(kernelTaskParams->funcHandle);
    COND_RETURN_AND_MSG_OUTER((kernel == nullptr),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->funcHandle");
    COND_RETURN_AND_MSG_OUTER((kernelTaskParams->args == nullptr),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->args");
    COND_RETURN_AND_MSG_OUTER((kernelTaskParams->argsSize == 0U),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", kernelTaskParams->argsSize, "params->kernelTaskParams->argsSize", "greater than 0");

    TaskCfg taskCfg = {};
    rtError_t error = ConvertLaunchCfgToTaskCfg(taskCfg, kernelTaskParams->cfg);
    ERROR_RETURN(error, "convert task cfg failed, retCode=%#x.", error);

    rtArgsEx_t argsInfo = {};
    argsInfo.args = kernelTaskParams->args;
    argsInfo.argsSize = kernelTaskParams->argsSize;
    argsInfo.isNoNeedH2DCopy = (kernelTaskParams->isHostArgs == 0U) ? 1U : 0U;

    error = UpdateKernelTaskInfoWithArgsAndCfg(taskInfo, kernel, &argsInfo, &taskCfg, kernelTaskParams->numBlocks);
    ERROR_RETURN_MSG_INNER(error, "Failed to update kernel task info, retCode=%#x.", static_cast<uint32_t>(error));

    Stream* stm = taskInfo->stream;
    Model* mdl = stm->Model_();
    NULL_PTR_RETURN(mdl, RT_ERROR_MODEL_NULL);
    COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_FEATURE_NOT_SUPPORT, 
        ErrorCode::EE1006, __func__, "non aclGraph mode");
    CaptureModel* captureModel = dynamic_cast<CaptureModel*>(mdl);

    if (params->opInfoPtr != nullptr && params->opInfoSize != 0) {
        taskInfo->taskTrackTimeStamp = MsprofSysCycleTime();
        error = captureModel->SetShapeInfo(stm, GetTaskId(taskInfo), params->opInfoPtr, params->opInfoSize);
        ERROR_RETURN(error, "update shape info failed, stream_id=%d, task_id=%u.", stm->Id_(), GetTaskId(taskInfo));
    } else {
        captureModel->ClearShapeInfo(stm->Id_(), GetTaskId(taskInfo));
    }

    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce