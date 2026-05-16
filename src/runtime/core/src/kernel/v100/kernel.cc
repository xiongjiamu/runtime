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
#include "kernel_utils.hpp"
#include "davinci_kernel_task.h"
#include "para_convertor.hpp"
#include "capture_model.hpp"
#include "arg_loader.hpp"
#include "error_message_manage.hpp"
#include "task/task_info.hpp"

namespace cce {
namespace runtime {

rtError_t GetPrefetchCnt(Kernel * const kernel)
{
    UNUSED(kernel);
    return RT_ERROR_NONE;
}

static rtError_t UpdateKernelTaskInfoWithArgsAndCfg(
    TaskInfo* const taskInfo, Kernel* kernel, const rtArgsEx_t* argsInfo, const TaskCfg* taskCfg, uint32_t blockDim)
{
    Stream* stm = taskInfo->stream;
    Device* dev = stm->Device_();
    TaskUnInitProc(taskInfo);
    uint8_t mixType = NO_MIX;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    Program* prog = kernel->Program_();
    rtError_t error = GetPrefetchCntAndMixTypeWithKernel(kernel, prefetchCnt1, prefetchCnt2, mixType);
    ERROR_RETURN(
        error, "failed to get prefetch cnt, retCode=%#x, device_id=%u, stream_id=%d, task_id=%hu.", error, dev->Id_(),
        stm->Id_(), taskInfo->id);
    rtKernelAttrType kernelAttrType = kernel->GetKernelAttrType();
    ArgLoaderResult result = {};
    error = dev->ArgLoader_()->Load(argsInfo, stm, &result);
    ERROR_RETURN(
        error, "failed to load args, retCode=%#x, device_id=%u, stream_id=%d, task_id=%hu.", error, dev->Id_(),
        stm->Id_(), taskInfo->id);

    bool isNeedAllocSqeDevBuf = false;
    AicTaskInit(taskInfo, kernelAttrType, static_cast<uint16_t>(blockDim), 0, taskCfg, isNeedAllocSqeDevBuf);
    AicTaskInfo* aicTask = &(taskInfo->u.aicTaskInfo);
    aicTask->kernel = kernel;
    aicTask->progHandle = prog;

    uint64_t kernelPc1 = 0ULL;
    uint64_t kernelPc2 = 0ULL;
    error = kernel->GetFunctionDevAddr(kernelPc1, kernelPc2);
    ERROR_RETURN(error, "get function address failed.");
    aicTask->funcAddr = kernelPc1;
    aicTask->funcAddr1 = kernelPc2;
    kernel->SetPrefetchCnt1_(prefetchCnt1);
    kernel->SetPrefetchCnt2_(prefetchCnt2);

    if (result.handle != nullptr) {
        SetAicoreArgs(taskInfo, result.kerArgs, argsInfo->argsSize, result.handle);
        result.handle = nullptr;
    }

    RT_LOG(
        RT_LOG_INFO,
        "device_id=%u, stream_id=%d, task_id=%hu, kernelAttrType=%d, kernel_name=%s, arg_size=%u, "
        "blockDim=%u, taskRation=%u, funcType=%u, addr1=0x%llx, addr2=0x%llx, "
        "mixType=%u, kernelFlag=0x%x, qos=%u, partId=%u, schemMode=%u, infoAddr=%p, atomicIndex=%lu.",
        dev->Id_(), stm->Id_(), taskInfo->id, kernelAttrType, kernel->Name_().c_str(), argsInfo->argsSize, blockDim,
        kernel->GetTaskRation(), kernel->GetFuncType(), kernelPc1, kernelPc2, mixType, aicTask->comm.kernelFlag,
        aicTask->qos, aicTask->partId, aicTask->schemMode, aicTask->inputArgsSize.infoAddr,
        aicTask->inputArgsSize.atomicIndex);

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
    ERROR_RETURN(error, "update task info failed, retCode=%#x.", error);
    error = WaitAsyncCopyComplete(taskInfo);
    ERROR_RETURN(error, "WaitAsyncCopyComplete Failed");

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