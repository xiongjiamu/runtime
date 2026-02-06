/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "v100_kernel_launch_c.hpp"

#include "context.hpp"
#include "stream.hpp"
#include "device.hpp"
#include "program.hpp"
#include "module.hpp"
#include "kernel.hpp"
#include "task.hpp"
#include "task_info.hpp"
#include "task_submit.hpp"
#include "runtime.hpp"
#include "uma_arg_loader.hpp"
#include "profiler.hpp"
#include "thread_local_container.hpp"
#include "capture_model.hpp"
#include "capture_adapt.hpp"
#include "capture_model_utils.hpp"
#include "inner_thread_local.hpp"
#include "para_convertor.hpp"

namespace cce {
namespace runtime {

TIMESTAMP_EXTERN(rtKernelLaunch_KernelLookup);
TIMESTAMP_EXTERN(rtKernelLaunch_ALLKernelLookup);
TIMESTAMP_EXTERN(rtKernelLaunch_GetModule);
TIMESTAMP_EXTERN(rtKernelLaunch_AllocTask);
TIMESTAMP_EXTERN(rtKernelLaunch_SubmitTask);
TIMESTAMP_EXTERN(rtKernelLaunch_PutProgram);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoad);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoadForMix);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoad_Lite);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoadAll);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoadAllForMix);
TIMESTAMP_EXTERN(rtKernelLaunch_ArgLoadAll_LITE);
TIMESTAMP_EXTERN(rtLaunchKernel_ArgLoadAll);
TIMESTAMP_EXTERN(rtLaunchKernel_ArgLoadAll_LITE);
TIMESTAMP_EXTERN(rtKernelLaunchWithHandle_SubMit);
TIMESTAMP_EXTERN(rtLaunchKernel_SubMit);
TIMESTAMP_EXTERN(rtKernelLaunch_CpuArgLoad);

rtError_t OBPLaunchKernel(Context * const curCtx, const void * const stubFunc, const uint32_t coreDim, const rtArgsEx_t *argsInfo,
    rtL2Ctrl_t *l2ctrl, Stream *stm, const uint32_t flag, const TaskCfg * const taskcfg,
    const bool isLaunchVec)
{
    rtError_t error;
    uint32_t kernelType = 0U;
    ArgLoaderResult result = {};
    bool copyFlag = true;

    uint64_t addr1 = 0ULL;
    uint64_t addr2 = 0ULL;
    uint32_t smArgsSize = 0U;
    uint8_t mixType = NO_MIX;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    TaskInfo submitTask = {};
    rtError_t errorReason;
    TaskInfo *kernTask = nullptr;
    AicTaskInfo *aicTask = nullptr;
    Program *prog = nullptr;
    Module *launchMdl = nullptr;
    const rtChipType_t chipType = curCtx->Device_()->GetChipType();
    bool mixOpt = false;
    Kernel *registeredKernel = nullptr;
    bool isNeedAllocSqeDevBuf = false;
    const bool noMixFlag = curCtx->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX);

    TIMESTAMP_BEGIN(rtKernelLaunch_AllocTask);
    kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason, 1U, UpdateTaskFlag::SUPPORT);
    TIMESTAMP_END(rtKernelLaunch_AllocTask);
    COND_RETURN_ERROR_MSG_INNER(kernTask == nullptr, errorReason, "Failed to alloc task, stream_id=%d,"
        " retCode=%#x.", stm->Id_(), errorReason);

    error = curCtx->LaunchKernelPrepare(chipType, smArgsSize, registeredKernel, prog, kernelType, launchMdl, stubFunc,
        l2ctrl, addr1, addr2, nullptr, 0, prefetchCnt1, prefetchCnt2);
    COND_PROC_RETURN_ERROR_MSG_INNER((error == RT_ERROR_MEMORY_ADDRESS_UNALIGNED) || (error == RT_ERROR_KERNEL_NULL),
        error, curCtx->LaunchKernelRecycle(result, kernTask, nullptr);, "kernel launch kernel prepare failed.");
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "launch kernel prepare failed.");

    mixType = registeredKernel->GetMixType();
    if (noMixFlag) {
        mixType = static_cast<uint8_t>(NO_MIX); // both 51dc aic aiv not support mixtype
    }

    if (kernTask->isUpdateSinkSqe == 1U) {
        error = curCtx->UpdateTaskPrepare(kernTask, registeredKernel, kernelType, stm);
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Check kernel task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stm->Id_(), kernTask->id, error);
    }
    RT_LOG(RT_LOG_INFO, "kernel info : stream_id=%d, task_id=%hu, kernelType=%u, "
           "arg_size=%u, mixType=%u, isNoNeedH2DCopy=%u, isUpdateSinkSqe=%u,",
           stm->Id_(), kernTask->id, kernelType, argsInfo->argsSize, mixType,
           argsInfo->isNoNeedH2DCopy, kernTask->isUpdateSinkSqe);
    if ((mixType != static_cast<uint8_t>(NO_MIX)) && (curCtx->Device_()->ArgLoader_()->CheckPcieBar()) &&
        (argsInfo->argsSize <= (PCIE_BAR_COPY_SIZE - static_cast<uint32_t>(CONTEXT_ALIGN_LEN))) &&
        !stm->NonSupportModelCompile() && !(stm->IsTaskGrouping()) && (kernTask->isUpdateSinkSqe == 0U)) {
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoadForMix);
        error = curCtx->Device_()->ArgLoader_()->LoadForMix(kernelType, argsInfo, l2ctrl, stm, &result, mixOpt);
        TIMESTAMP_END(rtKernelLaunch_ArgLoadForMix);
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Mix Failed to load args and l2ctrl, stream_id=%d,"
                             " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else if (((argsInfo->argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
               (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernTask)) ||
               (kernTask->isUpdateSinkSqe == 1U)) {
        RT_LOG(RT_LOG_INFO, "args loader load for no mix");
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoad);
        error = curCtx->Device_()->ArgLoader_()->Load(kernelType, argsInfo, l2ctrl, stm, &result);
        TIMESTAMP_END(rtKernelLaunch_ArgLoad);
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to load args and l2ctrl, stream_id=%d,"
        " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else {
        // do nothing
    }
    if (noMixFlag) {
        TransDavinciTaskToVectorCore(stm->Flags(), addr2, addr1, mixType, kernelType, isLaunchVec);
    }
    error = CheckMixKernelValid(mixType, addr2);
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
        "Mix kernel check failed, stream_id=%d, task_id=%hu, kernelType=%u, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelType, error);

    COND_PROC(((kernTask->isUpdateSinkSqe == 1U) && (!(kernTask->stream->IsSoftwareSqEnable()))), isNeedAllocSqeDevBuf = true);
    RT_LOG(RT_LOG_INFO, "isNeedAllocSqeDevBuf=%u", static_cast<uint32_t>(isNeedAllocSqeDevBuf));
    AicTaskInit(kernTask, kernelType, static_cast<uint16_t>(coreDim), flag, taskcfg, isNeedAllocSqeDevBuf);

    aicTask = &kernTask->u.aicTaskInfo;
    if (copyFlag) {
        aicTask->argsInfo = const_cast<rtArgsEx_t*>(argsInfo);
    }
    aicTask->mixOpt = mixOpt;
    aicTask->funcAddr = addr1;
    aicTask->funcAddr1 = addr2;
    aicTask->kernel = registeredKernel;
    aicTask->progHandle = prog;
    if (noMixFlag &&
        (kernTask->type == TS_TASK_TYPE_KERNEL_AICORE) && (!curCtx->GetINFMode())) {
        aicTask->infMode = TASK_UN_SATURATION_MODE;
    }
    registeredKernel->SetPrefetchCnt1_(prefetchCnt1);
    registeredKernel->SetPrefetchCnt2_(prefetchCnt2);
    // just offline support pctrace
    if (curCtx->Device_()->Driver_()->GetRunMode() == RT_RUN_MODE_OFFLINE) {
        std::shared_ptr<PCTrace> rtPCTrace = nullptr;
        error = curCtx->ConfigPCTraceTask(aicTask->kernel, rtPCTrace, coreDim, stm, kernTask->id, launchMdl);
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Config pctrace task during kernel launching failed, retCode=%#x", error);
        SetPcTrace(kernTask, rtPCTrace);
    }

    RT_LOG(RT_LOG_INFO, "device_id=%lu, stream_id=%d, task_id=%hu, kernelType=%u, kernel_name=%s, "
           "arg_size=%u, taskRation=%u, funcType=%u, mixType=%hhu, addr1=0x%llx, addr2=0x%llx, "
           "stubFunc=%p, flag=%lu, kernelFlag=0x%x, qos=%u, partId=%u, schemMode=%u, infoAddr=%p, atomicIndex=%lu.",
           curCtx->Device_()->Id_(), stm->Id_(), kernTask->id, kernelType, registeredKernel->Name_().c_str(), argsInfo->argsSize,
           registeredKernel->GetTaskRation(), registeredKernel->GetFuncType(), mixType, addr1, addr2,
           stubFunc, flag, aicTask->comm.kernelFlag, aicTask->qos, aicTask->partId, aicTask->schemMode,
           aicTask->inputArgsSize.infoAddr, aicTask->inputArgsSize.atomicIndex);

    error = curCtx->LaunchKernelSubmit(kernTask, stm, argsInfo, result, smArgsSize, prog);
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "kernel launch submit failed.");
    return RT_ERROR_NONE;

ERROR_RECYCLE:
    curCtx->LaunchKernelRecycle(result, kernTask, prog);
    return error;
}

rtError_t OBPLaunchKernel(Context * const curCtx, Kernel * const kernel, const uint32_t coreDim, const rtArgsEx_t *argsInfo,
    Stream *stm, const TaskCfg * const taskcfg, const bool isLaunchVec)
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
    uint32_t kernelType = kernel->KernelType_();
    AicTaskInfo *aicTask = nullptr;
    bool copyFlag = true;
    bool mixOpt = false;
    rtError_t errorReason;
    bool isNeedAllocSqeDevBuf = false;

    TIMESTAMP_BEGIN(rtKernelLaunch_AllocTask);
    kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason, 1U, UpdateTaskFlag::SUPPORT);
    TIMESTAMP_END(rtKernelLaunch_AllocTask);
    COND_RETURN_ERROR_MSG_INNER(kernTask == nullptr, errorReason, "Failed to alloc task, stream_id=%d."
        " retCode=%#x.", stm->Id_(), errorReason);

    error = curCtx->LaunchKernelGetPrefetchCnt(kernel, prog, prefetchCnt1, prefetchCnt2, mixType);
    if (curCtx->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX)) {
                mixType = static_cast<uint8_t>(NO_MIX);
    }

    if (kernTask->isUpdateSinkSqe == 1U) {
        error = curCtx->UpdateTaskPrepare(kernTask, kernel, kernelType, stm);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
            "Check kernel task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stm->Id_(), kernTask->id, error);
    }

    RT_LOG(RT_LOG_DEBUG, "get prefetchCnt1=%u, prefetchCnt1=%u, mixType is %hhu, isNoNeedH2DCopy=%u.",
        prefetchCnt1, prefetchCnt2, mixType, argsInfo->isNoNeedH2DCopy);
    if ((mixType != NO_MIX) && (curCtx->Device_()->ArgLoader_()->CheckPcieBar()) &&
        (argsInfo->argsSize <= (PCIE_BAR_COPY_SIZE - CONTEXT_ALIGN_LEN)) && !stm->NonSupportModelCompile() &&
        !(stm->IsTaskGrouping()) && (kernTask->isUpdateSinkSqe == 0U)) {
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoadAllForMix);
        error = curCtx->Device_()->ArgLoader_()->LoadForMix(kernelType, argsInfo, nullptr, stm, &result, mixOpt);
        TIMESTAMP_END(rtKernelLaunch_ArgLoadAllForMix);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Mix Failed to load args and l2ctrl, stream_id=%d,"
                              " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else if (((argsInfo->argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
               (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernTask)) ||
               (kernTask->isUpdateSinkSqe == 1U)) {
        RT_LOG(RT_LOG_INFO, "args loader load for no mix");
        TIMESTAMP_BEGIN(rtLaunchKernel_ArgLoadAll);
        error = curCtx->Device_()->ArgLoader_()->Load(kernelType, argsInfo, nullptr, stm, &result);
        TIMESTAMP_END(rtLaunchKernel_ArgLoadAll);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to load args, stream_id=%d, retCode=%#x.",
                             stm->Id_(), error);
        copyFlag = false;
    } else {
        // do nothing
    }
    if (curCtx->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX)) {
        TransDavinciTaskToVectorCore(stm->Flags(), kernelPc2, kernelPc1, mixType, kernelType, isLaunchVec);
    }
    error = CheckMixKernelValid(mixType, kernelPc2);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
        "Mix kernel check failed, stream_id=%d, task_id=%hu, kernelType=%u, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelType, error);

    COND_PROC(((kernTask->isUpdateSinkSqe == 1U) && (!(kernTask->stream->IsSoftwareSqEnable()))), isNeedAllocSqeDevBuf = true);

    AicTaskInit(kernTask, kernelType, static_cast<uint16_t>(coreDim), 0, taskcfg, isNeedAllocSqeDevBuf);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
        "Init kernel task failed, stream_id=%d, task_id=%hu, kernelType=%u, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelType, error);

    aicTask = &kernTask->u.aicTaskInfo;
    if (copyFlag) {
        aicTask->argsInfo = const_cast<rtArgsEx_t*>(argsInfo);
    }

    aicTask->mixOpt = mixOpt;
    aicTask->funcAddr = kernelPc1;
    aicTask->kernel = const_cast<Kernel *>(kernel);
    aicTask->progHandle = prog;
    aicTask->funcAddr1 = kernelPc2;
    kernel->SetPrefetchCnt1_(prefetchCnt1);
    kernel->SetPrefetchCnt2_(prefetchCnt2);

    RT_LOG(RT_LOG_INFO, "kernel info : device_id=%u, stream_id=%d, task_id=%hu, kernelType=%u, kernel_name=%s, arg_size=%u, "
        "coreDim=%u, taskRation=%u, funcType=%u, addr1=0x%llx, addr2=0x%llx, "
        "mixType=%u, kernelFlag=0x%x, qos=%u, partId=%u, schemMode=%u, infoAddr=%p, atomicIndex=%lu.",
        curCtx->Device_()->Id_(), stm->Id_(), kernTask->id, kernelType, kernel->Name_().c_str(),
        argsInfo->argsSize, coreDim, kernel->GetTaskRation(), kernel->GetFuncType(), kernelPc1, kernelPc2,
        mixType, aicTask->comm.kernelFlag, aicTask->qos, aicTask->partId, aicTask->schemMode,
        aicTask->inputArgsSize.infoAddr, aicTask->inputArgsSize.atomicIndex);

    TIMESTAMP_BEGIN(rtLaunchKernel_SubMit);
    error = curCtx->LaunchKernelSubmit(kernTask, stm, argsInfo, result, 0, nullptr);
    TIMESTAMP_END(rtLaunchKernel_SubMit);

    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "kernel launch submit failed.");
    return RT_ERROR_NONE;

ERROR_FREE:
    curCtx->LaunchKernelRecycle(result, kernTask, refProg);
    return error;
}

rtError_t OBPLaunchKernelWithHandle(Context * const curCtx, void * const progHandle, const uint64_t tilingKey,
    const uint32_t coreDim, const rtArgsEx_t *argsInfo, rtL2Ctrl_t *l2ctrl, Stream *stm, const uint32_t flag,
    const rtTaskCfgInfo_t * const cfgInfo, const bool isLaunchVec)
{
    rtError_t error;
    uint32_t kernelType = 0U;
    ArgLoaderResult result = {};
    bool copyFlag = true;
    uint8_t mixType = NO_MIX;
    NULL_PTR_RETURN_MSG_OUTER(progHandle, RT_ERROR_PROGRAM_NULL);

    uint64_t addr1 = 0ULL;
    uint64_t addr2 = 0ULL;
    uint32_t smArgsSize = 0U;
    TaskInfo submitTask = {};
    TaskInfo *kernTask = nullptr;
    AicTaskInfo *aicTask = nullptr;
    Program *prog = nullptr;
    Module *launchMdl = nullptr;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    Kernel *registeredKernel = nullptr;
    const rtChipType_t chipType = curCtx->Device_()->GetChipType();
    bool mixOpt = false;
    rtError_t errorReason;
    uint32_t taskRation = 0U;
    uint32_t funcType = 0U;
    TaskCfg taskCfg = {};
    bool isNeedAllocSqeDevBuf = false;
    const bool noMixFlag = curCtx->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_KERNEL_LAUNCH_CANNOT_MIX);

    TIMESTAMP_BEGIN(rtKernelLaunch_AllocTask);
    kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason, 1U, UpdateTaskFlag::SUPPORT);
    TIMESTAMP_END(rtKernelLaunch_AllocTask);
    COND_RETURN_ERROR_MSG_INNER(kernTask == nullptr, errorReason, "Failed to alloc task, stream_id=%d."
        " retCode=%#x.", stm->Id_(), errorReason);

    error = curCtx->LaunchKernelPrepare(chipType, smArgsSize, registeredKernel, prog, kernelType, launchMdl, nullptr,
        l2ctrl, addr1, addr2, progHandle, tilingKey, prefetchCnt1, prefetchCnt2);
    COND_PROC_RETURN_ERROR_MSG_INNER((error == RT_ERROR_MEMORY_ADDRESS_UNALIGNED) || (error == RT_ERROR_KERNEL_NULL),
        error, curCtx->LaunchKernelRecycle(result, kernTask, nullptr);, "kernel launch kernel prepare failed.");
    COND_PROC_RETURN_ERROR_MSG_INNER((error == RT_ERROR_PROGRAM_BASE) || (error == RT_ERROR_PROGRAM_NULL), error,
        curCtx->LaunchKernelRecycle(result, kernTask, nullptr);, "kernel launch prog prepare failed.");
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "kernel launch prepare failed.");

    mixType = (tilingKey == DEFAULT_TILING_KEY) ? static_cast<uint8_t>(NO_MIX) : registeredKernel->GetMixType();
    if (noMixFlag) {
        mixType = static_cast<uint8_t>(NO_MIX); // both 51dc aic aiv not support mixtype
    }

    if (kernTask->isUpdateSinkSqe == 1U) {
        error = curCtx->UpdateTaskPrepare(kernTask, registeredKernel, kernelType, stm);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
            "Check kernel task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stm->Id_(), kernTask->id, error);
    }

    RT_LOG(RT_LOG_INFO, "kernel info : stream_id=%d, task_id=%hu, kernelType=%u, "
           "arg_size=%u, mixType=%u, taskRation=%u, funcType=%u, isNoNeedH2DCopy=%u, isUpdateSinkSqe=%u,",
           stm->Id_(), kernTask->id, kernelType, argsInfo->argsSize, mixType, taskRation, funcType,
           argsInfo->isNoNeedH2DCopy, kernTask->isUpdateSinkSqe);

    if ((mixType != NO_MIX) && (curCtx->Device_()->ArgLoader_()->CheckPcieBar()) &&
       (argsInfo->argsSize <= (PCIE_BAR_COPY_SIZE - CONTEXT_ALIGN_LEN)) && !stm->NonSupportModelCompile() &&
       !(stm->IsTaskGrouping()) && (kernTask->isUpdateSinkSqe == 0U)) {
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoadAllForMix);
        error = curCtx->Device_()->ArgLoader_()->LoadForMix(kernelType, argsInfo, l2ctrl, stm, &result, mixOpt);
        TIMESTAMP_END(rtKernelLaunch_ArgLoadAllForMix);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Mix Failed to load args and l2ctrl, stream_id=%d,"
                             " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else if (((argsInfo->argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
               (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernTask)) ||
               (kernTask->isUpdateSinkSqe == 1U)) {
        // 只要不预留pcie,都走公共load流程
        TIMESTAMP_BEGIN(rtKernelLaunch_ArgLoadAll);
        error = curCtx->Device_()->ArgLoader_()->Load(kernelType, argsInfo, l2ctrl, stm, &result);
        TIMESTAMP_END(rtKernelLaunch_ArgLoadAll);
        ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to load args and l2ctrl, stream_id=%d,"
        " retCode=%#x.", stm->Id_(), error);
        copyFlag = false;
    } else {
        // do nothing
    }
    if (noMixFlag) {
        TransDavinciTaskToVectorCore(stm->Flags(), addr2, addr1, mixType, kernelType, isLaunchVec);
    }

    error = CheckMixKernelValid(mixType, addr2);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE,
        "Mix kernel check failed, stream_id=%d, task_id=%hu, kernelType=%u, retCode=%#x.",
        stm->Id_(), kernTask->id, kernelType, error);

    if (cfgInfo != nullptr) {
        taskCfg.isBaseValid = 1U;
        taskCfg.base = *cfgInfo;
    }
    COND_PROC(((kernTask->isUpdateSinkSqe == 1U) && (!(kernTask->stream->IsSoftwareSqEnable()))), isNeedAllocSqeDevBuf = true);

    AicTaskInit(kernTask, kernelType, static_cast<uint16_t>(coreDim), flag, &taskCfg, isNeedAllocSqeDevBuf);

    aicTask = &kernTask->u.aicTaskInfo;
    if (copyFlag) {
        aicTask->argsInfo = const_cast<rtArgsEx_t*>(argsInfo);
    }

    aicTask->mixOpt = mixOpt;
    aicTask->funcAddr = addr1;
    aicTask->funcAddr1 = addr2;
    aicTask->tilingKey = tilingKey;
    aicTask->kernel = registeredKernel;
    aicTask->progHandle = (prog != nullptr) ? prog : RtPtrToPtr<Program *>(progHandle);
    if (noMixFlag &&
        (kernTask->type == TS_TASK_TYPE_KERNEL_AICORE) && (!curCtx->GetINFMode())) {
        aicTask->infMode = TASK_UN_SATURATION_MODE;
    }

    if (registeredKernel != nullptr) {
        taskRation = registeredKernel->GetTaskRation();
        funcType = registeredKernel->GetFuncType();
        registeredKernel->SetPrefetchCnt1_(prefetchCnt1);
        registeredKernel->SetPrefetchCnt2_(prefetchCnt2);
    }

    RT_LOG(RT_LOG_INFO, "kernel info : device_id=%lu, stream_id=%d, task_id=%hu, kernelType=%u, kernel_name=%s, "
           "arg_size=%u, mixType=%u, taskRation=%u, funcType=%u, addr1=0x%llx, addr2=0x%llx, "
           "flag=%lu, kernelFlag=0x%x, qos=%u, partId=%u, schemMode=%u, infoAddr=%p, atomicIndex=%u.",
           curCtx->Device_()->Id_(), stm->Id_(), kernTask->id, kernelType,
           (tilingKey == DEFAULT_TILING_KEY) ? "" : registeredKernel->Name_().c_str(),
           argsInfo->argsSize, mixType, taskRation, funcType, addr1, addr2,
           flag, aicTask->comm.kernelFlag, aicTask->qos, aicTask->partId, aicTask->schemMode,
           aicTask->inputArgsSize.infoAddr, aicTask->inputArgsSize.atomicIndex);

    TIMESTAMP_BEGIN(rtKernelLaunchWithHandle_SubMit);
    error = curCtx->LaunchKernelSubmit(kernTask, stm, argsInfo, result, smArgsSize, prog);
    TIMESTAMP_END(rtKernelLaunchWithHandle_SubMit);

    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "kernel launch submit failed.");
    return RT_ERROR_NONE;

ERROR_FREE:
    curCtx->LaunchKernelRecycle(result, kernTask, prog);
    return error;
}

//
// rtError_t OBPLaunchKernelEx(Context * const curCtx, const void * const args, const uint32_t argsSize, const uint32_t flags,
//     Stream * const stm)
// {
//     rtError_t error;
//     TaskInfo submitTask = {};
//     rtError_t errorReason;
//     TaskInfo *kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason);
//     NULL_PTR_RETURN_MSG(kernTask, errorReason);
//
//     AicpuTaskInit(kernTask, 1U, flags);
//     RT_LOG(RT_LOG_INFO, "kernelFlag=0x%x, blkdim=%u.",
//         kernTask->u.aicpuTaskInfo.comm.kernelFlag, kernTask->u.aicpuTaskInfo.comm.dim);
//
//     SetAicpuArgs(kernTask, args, argsSize, nullptr);
//     kernTask->u.aicpuTaskInfo.aicpuKernelType = static_cast<uint8_t>(TS_AICPU_KERNEL_FMK);
//     kernTask->u.aicpuTaskInfo.aicpuFlags = flags;
//
//     error = curCtx->Device_()->SubmitTask(kernTask, curCtx->TaskGenCallback_());
//     ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit DavinciKernelTask, retCode=%#x.", error);
//
//     GET_THREAD_TASKID_AND_STREAMID(kernTask, stm->AllocTaskStreamId());
//
//     return RT_ERROR_NONE;
//
// ERROR_RECYCLE:
//     (void)curCtx->Device_()->GetTaskFactory()->Recycle(kernTask);
//     return error;
// }
//
// rtError_t OBPLaunchCpuKernel(Context * const curCtx, const rtKernelLaunchNames_t * const launchNames, const uint32_t coreDim,
//     const rtArgsEx_t * const argsInfo, Stream * const stm, const uint32_t flag)
// {
//     rtError_t error = RT_ERROR_NONE;
//     ArgLoader * const devArgLdr = curCtx->Device_()->ArgLoader_();
//     ArgLoaderResult result{};
//     const char_t * const launchSoName = launchNames->soName;
//     const char_t * const kernelName = launchNames->kernelName;
//     TaskInfo submitTask = {};
//     rtError_t errorReason;
//     TaskInfo *kernTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason);
//     NULL_PTR_RETURN_MSG(kernTask, errorReason);
//     tsAicpuKernelType aicpuKernelType;
//     AicpuTaskInfo *aicpuTaskInfo = nullptr;
//
//     // Init task
//     AicpuTaskInit(kernTask, static_cast<uint16_t>(coreDim), flag);
//
//     // Set args for task
//     error = devArgLdr->LoadCpuKernelArgs(argsInfo, stm, &result);
//     ERROR_GOTO(error, ERROR_FREE, "Failed to load cpu Kernel args , retCode=%#x", error);
//     SetAicpuArgs(kernTask, result.kerArgs, argsInfo->argsSize, result.handle);
//     // handle is owned by task.
//     result.handle = nullptr;
//
//     // Set soName and kernelName for task, host aicpu task use GE svm addr directly
//     if (((flag & 0x30U) >> 0x4U) == KERNEL_HOST_AICPU_FLAG) { // host aicpu
//         SetNameArgs(kernTask, static_cast<const void *>(launchSoName), static_cast<const void *>(kernelName));
//     } else {
//         void *soNameAddr = nullptr;
//         void *kernelNameAddr = nullptr;
//         if (launchSoName != nullptr) {
//             error = devArgLdr->GetKernelInfoDevAddr(static_cast<const char_t *>(launchSoName), KernelInfoType::SO_NAME, &soNameAddr);
//             ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to get so address by name, retCode=%#x", error);
//         }
//         if (kernelName != nullptr) {
//             error = devArgLdr->GetKernelInfoDevAddr(static_cast<const char_t *>(kernelName), KernelInfoType::KERNEL_NAME, &kernelNameAddr);
//             ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to get kernel address by name, retCode=%#x", error);
//         }
//         SetNameArgs(kernTask, soNameAddr, kernelNameAddr);
//     }
//
//     aicpuTaskInfo = &(kernTask->u.aicpuTaskInfo);
//     RT_LOG(RT_LOG_INFO, "device_id=%lu, stream_id=%d, task_id=%hu, flag=%u, kernelFlag=0x%x, blkdim=%u, soName=%s, kernel_name=%s.",
//         curCtx->Device_()->Id_(), stm->Id_(), kernTask->id, flag, aicpuTaskInfo->comm.kernelFlag, aicpuTaskInfo->comm.dim,
//         launchSoName != nullptr ? launchSoName : "null", kernelName != nullptr ? kernelName : "null");
//
//     // Set kernel type and flags
//     aicpuKernelType = ((flag & RT_KERNEL_CUSTOM_AICPU) != 0U) ? TS_AICPU_KERNEL_CUSTOM_AICPU : TS_AICPU_KERNEL_AICPU;
//     aicpuTaskInfo->aicpuKernelType = static_cast<uint8_t>(aicpuKernelType);
//
//     // Submit task
//     error = curCtx->Device_()->SubmitTask(kernTask, curCtx->TaskGenCallback_());
//
//     ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to submit kernel task, retCode=%#x", error);
//
//     GET_THREAD_TASKID_AND_STREAMID(kernTask, stm->AllocTaskStreamId());
//
//     return RT_ERROR_NONE;
//
// ERROR_FREE:
//     (void)curCtx->Device_()->GetTaskFactory()->Recycle(kernTask);
//     return error;
// }
//
// rtError_t OBPLaunchCpuKernelExWithArgs(Context * const curCtx, const Kernel * const kernel, const uint32_t coreDim,
//     const rtCpuKernelArgs_t * const cpuKernelArgs, const TaskCfg &taskCfg,
//     Stream * const stm, const uint32_t flag)
// {
//     rtError_t error = RT_ERROR_NONE;
//     TaskInfo submitTask = {};
//     rtError_t errorReason;
//     TaskInfo *kernelTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason);
//     NULL_PTR_RETURN_MSG(kernelTask, errorReason);
//
//     ArgLoader * const devArgLdr = curCtx->Device_()->ArgLoader_();
//     const rtAicpuArgsEx_t *argsInfo = &cpuKernelArgs->baseArgs;
//     const size_t cpuParamHeadOffset = cpuKernelArgs->cpuParamHeadOffset;
//     const uint32_t kernelType = kernel->KernelType_();
//
//     // Init task
//     AicpuTaskInit(kernelTask, static_cast<uint16_t>(coreDim), flag);
//     kernelTask->u.aicpuTaskInfo.headParamOffset = static_cast<uint32_t>(cpuParamHeadOffset);
//     Kernel *newKernel =
//         new (std::nothrow) Kernel(kernel->GetCpuKernelSo(), kernel->GetCpuFuncName(), kernel->GetCpuOpType());
//     NULL_PTR_GOTO_MSG_INNER(newKernel, ERROR_FREE, error, RT_ERROR_KERNEL_NEW);
//
//     /* 默认使用kernel注册时的devAddr */
//     SetNameArgs(kernelTask, kernel->GetSoNameDevAddr(curCtx->Device_()->Id_()), kernel->GetFuncNameDevAddr(curCtx->Device_()->Id_()));
//
//     if ((argsInfo->argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
//         (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernelTask)) {
//         ArgLoaderResult result = {};
//         TIMESTAMP_BEGIN(rtKernelLaunch_CpuArgLoad);
//         error = devArgLdr->LoadCpuKernelArgsEx(argsInfo, stm, &result);
//         TIMESTAMP_END(rtKernelLaunch_CpuArgLoad);
//         // Set args for task
//         ERROR_GOTO(error, ERROR_FREE, "Failed to load cpu Kernel args, retCode=%#x", error);
//         SetAicpuArgs(kernelTask, result.kerArgs, argsInfo->argsSize, result.handle);
//
//         /* 如果aicpuArgsInfo->args中存在soName和kernnelName，则使用args中的devAddr；
//          * 否则，使用kernel注册时的devAddr（见StoreKernelLiteralNameToDevice调用的地方）
//          * 注：部分场景的cpuLaunch没有kernel注册过程 */
//         if ((argsInfo->soNameAddrOffset != 0) || (argsInfo->kernelNameAddrOffset != 0)) {
//              SetNameArgs(kernelTask, (RtPtrToPtr<char_t *, void *>(result.kerArgs) + argsInfo->soNameAddrOffset),
//                          (RtPtrToPtr<char_t *, void *>(result.kerArgs) + argsInfo->kernelNameAddrOffset));
//         }
//
//         RT_LOG(RT_LOG_INFO, "Force cpy args device_id=%u, stream_id=%d, task_id=%u.",
//             curCtx->Device_()->Id_(), stm->Id_(), kernelTask->id);
//     } else {
//         kernelTask->u.aicpuTaskInfo.aicpuArgsInfo = const_cast<rtAicpuArgsEx_t*>(argsInfo);
//     }
//
//     kernelTask->u.aicpuTaskInfo.kernel = newKernel;
//     kernelTask->u.aicpuTaskInfo.aicpuFlags = flag;
//     kernelTask->u.aicpuTaskInfo.aicpuKernelType = static_cast<uint8_t>(kernelType);
//     kernelTask->u.aicpuTaskInfo.timeout = ConvertAicpuTimeout(argsInfo, &taskCfg, flag);
//     RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d, task_id=%u, model_num=%u, NonSupportModelCompile=%u, "
//         "isNoNeedH2DCopy=%u, cpuParamHeadOffset=%zu, kernel_type=%u, flag=0x%x, timeout=%" PRIu64 "us, blkdim=%u.",
//         curCtx->Device_()->Id_(), stm->Id_(), kernelTask->id, stm->GetModelNum(), stm->NonSupportModelCompile(),
//         argsInfo->isNoNeedH2DCopy, cpuParamHeadOffset, kernelType, flag, kernelTask->u.aicpuTaskInfo.timeout,
//         kernelTask->u.aicpuTaskInfo.comm.dim);
//     error = curCtx->Device_()->SubmitTask(kernelTask, curCtx->TaskGenCallback_());
//
//     ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to submit kernel task, retCode=%#x", error);
//     GET_THREAD_TASKID_AND_STREAMID(kernelTask, stm->AllocTaskStreamId());
//
//     return RT_ERROR_NONE;
// ERROR_FREE:
//     (void)curCtx->Device_()->GetTaskFactory()->Recycle(kernelTask);
//     return error;
// }
//
// rtError_t OBPLaunchCpuKernelExWithArgs(Context * const curCtx, const uint32_t coreDim, const rtAicpuArgsEx_t * const argsInfo,
//     Stream * const stm, const uint32_t flag, const uint32_t kernelType)
// {
//     rtError_t error = RT_ERROR_NONE;
//     TaskInfo submitTask = {};
//     rtError_t errorReason;
//     TaskInfo *kernelTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_KERNEL_AICORE, errorReason);
//     NULL_PTR_RETURN_MSG(kernelTask, errorReason);
//
//     const int32_t streamId = stm->Id_();
//     ArgLoader * const devArgLdr = curCtx->Device_()->ArgLoader_();
//
//     // Init task
//     AicpuTaskInit(kernelTask, static_cast<uint16_t>(coreDim), flag);
//     if ((argsInfo->argsSize > RTS_LITE_PCIE_BAR_COPY_SIZE) ||
//         (!stm->isHasPcieBar_) || IsCapturedTask(stm, kernelTask)) {
//         ArgLoaderResult result{};
//         TIMESTAMP_BEGIN(rtKernelLaunch_CpuArgLoad);
//         error = devArgLdr->LoadCpuKernelArgsEx(argsInfo, stm, &result);
//         TIMESTAMP_END(rtKernelLaunch_CpuArgLoad);
//         // Set args for task
//         ERROR_GOTO(error, ERROR_FREE, "Failed to load cpu Kernel args , retCode=%#x", error);
//         SetAicpuArgs(kernelTask, result.kerArgs, argsInfo->argsSize, result.handle);
//         // Set soName and kernelName for task
//         const void *kernelSoName = argsInfo->soNameAddrOffset == MAX_UINT32_NUM ? nullptr :
//             RtPtrToPtr<const void *>(RtPtrToPtr<char_t *>(result.kerArgs) + argsInfo->soNameAddrOffset);
//         SetNameArgs(kernelTask, kernelSoName, (RtPtrToPtr<char_t *>(result.kerArgs) + argsInfo->kernelNameAddrOffset));
//     } else {
//         kernelTask->u.aicpuTaskInfo.aicpuArgsInfo = const_cast<rtAicpuArgsEx_t*>(argsInfo);
//     }
//
//     kernelTask->u.aicpuTaskInfo.aicpuFlags = flag;
//     kernelTask->u.aicpuTaskInfo.aicpuKernelType = static_cast<uint8_t>(kernelType);
//     kernelTask->u.aicpuTaskInfo.timeout = ConvertAicpuTimeout(argsInfo, nullptr, flag);
//     RT_LOG(RT_LOG_INFO, "Force flag device_id=%u, stream_id=%d, task_id=%u, model_num=%u, NonSupportModelCompile=%u "
//         "isNoNeedH2DCopy=%u, kernl_type=%u, flag=0x%x, timeout=%" PRIu64 "us, kernelFlag=0x%x, blkdim=%u",
//         curCtx->Device_()->Id_(), streamId, kernelTask->id, stm->GetModelNum(), stm->NonSupportModelCompile(),
//         argsInfo->isNoNeedH2DCopy, kernelType, flag, kernelTask->u.aicpuTaskInfo.timeout,
//         kernelTask->u.aicpuTaskInfo.comm.kernelFlag, kernelTask->u.aicpuTaskInfo.comm.dim);
//
//     error = curCtx->Device_()->SubmitTask(kernelTask, curCtx->TaskGenCallback_());
//
//     ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to submit kernel task, retCode=%#x", error);
//     GET_THREAD_TASKID_AND_STREAMID(kernelTask, stm->AllocTaskStreamId());
//
//     return RT_ERROR_NONE;
// ERROR_FREE:
//     (void)curCtx->Device_()->GetTaskFactory()->Recycle(kernelTask);
//     return error;
// }

}  // namespace runtime
}  // namespace cce