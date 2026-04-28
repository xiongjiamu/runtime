/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_c.h"
#include "profiler.hpp"
#include "api_profile_decorator.hpp"

namespace cce {
namespace runtime {

ApiProfileDecorator::ApiProfileDecorator(Api * const impl,
    Profiler * const prof) : ApiDecorator(impl), profiler_(prof)
{
    UNUSED(impl);
    UNUSED(prof);
}

bool ApiProfileDecorator::CallApiBegin(const uint16_t profileType,
    const uint64_t dataSize, const uint16_t cpyDirection) const
{
    if (!profiler_->GetApiProfEnable()) {
        return false;
    }

    RuntimeProfApiContext *const profContext = profiler_->PushProfApiContext();
    if (profContext == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Push profiling context failed, profileType=%hu.", profileType);
        return false;
    }

    RuntimeProfApiData &profApiData = profContext->apiData;
    profApiData.magicNumber = static_cast<uint16_t>(MSPROF_DATA_HEAD_MAGIC_NUM);
    profApiData.dataTag = static_cast<uint16_t>(MSPROF_RUNTIME_DATA_TAG_API);
    profApiData.threadId = PidTidFetcher::GetCurrentTid();
    profApiData.dataSize = dataSize;
    profApiData.memcpyDirection = cpyDirection;
    profApiData.maxSize = CalculateMemcpyAsyncSingleMaxSize(static_cast<rtMemcpyKind_t>(cpyDirection));
    profApiData.streamId = static_cast<uint32_t>(UINT16_MAX);
    profApiData.taskNum = 0U;
    profApiData.profileType = profileType;

    RT_LOG(RT_LOG_DEBUG, "profileType=%hu", profApiData.profileType);
    profApiData.entryTime = MsprofSysCycleTime();
    return true;
}

void ApiProfileDecorator::CallApiEnd(const bool profStarted, const rtError_t retCode, const uint32_t devId) const
{
    if (!profStarted) {
        return;
    }

    RuntimeProfApiContext profContext{};
    if (!profiler_->PopProfApiContext(profContext)) {
        RT_LOG(RT_LOG_ERROR, "Pop profiling context failed, retCode=%u.", retCode);
        return;
    }

    const uint64_t endTime = MsprofSysCycleTime();
    uint32_t deviceId = devId;
    TaskTrackInfo &trackMngInfo = profContext.taskTrackInfo;
    const uint32_t taskNum = trackMngInfo.taskNum;

    if (deviceId == static_cast<uint32_t>(UINT16_MAX)) {
        Context *curCtx = nullptr;
        const rtError_t error = impl_->ContextGetCurrent(&curCtx);
        if ((error == RT_ERROR_NONE) && (ContextManage::CheckContextIsValid(curCtx, true))) {
            const ContextProtect cp(curCtx);
            deviceId = curCtx->Device_()->Id_();
        }
    }

    // report task track info
    for (uint32_t i = 0U; i < taskNum; i++) {
        RuntimeProfTrackData *data = &trackMngInfo.trackBuff[i];
        RT_LOG(RT_LOG_DEBUG, "isModel=%u, threadId=%u, timeStamp=%llu, devId=%u, stream_id=%u, task_id=%u, "
            "task_type=%u, kernel_name=%llu",
            data->isModel, data->compactInfo.threadId, data->compactInfo.timeStamp,
            data->compactInfo.data.runtimeTrack.deviceId, data->compactInfo.data.runtimeTrack.streamId,
            data->compactInfo.data.runtimeTrack.taskId, data->compactInfo.data.runtimeTrack.taskType,
            data->compactInfo.data.runtimeTrack.kernelName);
        const bool agingFlag = (data->isModel != 0) ? false : true;
        const int32_t ret = MsprofReportCompactInfo(static_cast<uint32_t>(agingFlag), &(data->compactInfo),
            static_cast<uint32_t>(sizeof(MsprofCompactInfo)));
        if (ret != MSPROF_ERROR_NONE) {
            RT_LOG_CALL_MSG(ERR_MODULE_PROFILE, "Profiling reporter report task_track failed, ret=%d.", ret);
            return;
        }
    }
    trackMngInfo.taskNum = 0U;

    // report runtime api info
    RuntimeProfApiData &profApiData = profContext.apiData;
    profApiData.retCode = static_cast<uint32_t>(RT_TRANS_EXT_ERRCODE(retCode));
    profApiData.exitTime = endTime;
    profiler_->ReportProfApi(deviceId, profApiData);

    profApiData.dataTag = static_cast<uint16_t>(UINT16_MAX);
    RT_LOG(RT_LOG_DEBUG, "profileType=%hu, devId=%u, retCode=%u", profApiData.profileType, deviceId, retCode);
}

rtError_t ApiProfileDecorator::DevBinaryRegister(const rtDevBinary_t * const bin, Program ** const prog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEVBINARY_REGISTER);
    const rtError_t error = impl_->DevBinaryRegister(bin, prog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetNotifyAddress(Notify * const notify, uint64_t * const notifyAddress)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_NOTIFY_ADDR);
    const rtError_t error = impl_->GetNotifyAddress(notify, notifyAddress);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::RegisterAllKernel(const rtDevBinary_t * const bin, Program ** const prog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_ALLKERNEL_REGISTER);
    const rtError_t error = impl_->RegisterAllKernel(bin, prog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevBinaryUnRegister(Program * const prog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEVBINARY_UNREGISTER);
    const rtError_t error = impl_->DevBinaryUnRegister(prog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MetadataRegister(Program * const prog, const char_t * const metadata)
{
    return impl_->MetadataRegister(prog, metadata);
}

rtError_t ApiProfileDecorator::DependencyRegister(Program * const mProgram, Program * const sProgram)
{
    return impl_->DependencyRegister(mProgram, sProgram);
}

rtError_t ApiProfileDecorator::FunctionRegister(Program * const prog, const void * const stubFunc,
    const char_t * const stubName, const void * const kernelInfoExt, const uint32_t funcMode)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_FUNCTION_REGISTER);
    const rtError_t error = impl_->FunctionRegister(prog, stubFunc, stubName, kernelInfoExt, funcMode);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetFunctionByName(const char_t * const stubName, void ** const stubFunc)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_FUNCTION_BY_NAME);
    const rtError_t error = impl_->GetFunctionByName(stubName, stubFunc);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::QueryFunctionRegistered(const char_t * const stubName)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_QUERY_FUNCTION_REGISTERED);
    const rtError_t error = impl_->QueryFunctionRegistered(stubName);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelFusionStart(Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_FUSION_START);
    const rtError_t error = impl_->KernelFusionStart(stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelFusionEnd(Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_FUSION_END);
    const rtError_t error = impl_->KernelFusionEnd(stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BuffGetInfo(const rtBuffGetCmdType type, const void * const inBuff, const uint32_t inLen,
    void * const outBuff, uint32_t * const outLen)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BUFF_GET_INFO);
    const rtError_t error = impl_->BuffGetInfo(type, inBuff, inLen, outBuff, outLen);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelLaunch(const void * const stubFunc, const uint32_t coreDim,
    const rtArgsEx_t * const argsInfo, Stream * const stm, const uint32_t flag,
    const rtTaskCfgInfo_t * const cfgInfo, const bool isLaunchVec)
{
    bool profStarted = false;
    const uint32_t argSize = argsInfo->argsSize;
    const bool isNotFlowCtrl = ((stm == nullptr) || (!(stm->GetFlowCtrlFlag())));
    if (isNotFlowCtrl) {
        if (argSize > 32768U) { // 32768 is large
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_LARGE);
        } else if (argSize > 4096U) { // 4096 is huge
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_HUGE);
        } else if (argSize > 1024U) { // 1024 is the big
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_BIG);
        } else {
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH);
        }
    } else {
        stm->ClearFlowCtrlFlag();
        profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_FLOW_CTRL);
    }

    const rtError_t error = impl_->KernelLaunch(stubFunc, coreDim, argsInfo, stm, flag, cfgInfo, isLaunchVec);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelLaunchWithHandle(void * const hdl, const uint64_t tilingKey,
    const uint32_t coreDim, const rtArgsEx_t * const argsInfo, Stream * const stm,
    const rtTaskCfgInfo_t * const cfgInfo, const bool isLaunchVec)
{
    bool profStarted = false;
    const uint32_t argSize = argsInfo->argsSize;
    const bool isNotFlowCtrl = ((stm == nullptr) || (!(stm->GetFlowCtrlFlag())));
    if (isNotFlowCtrl) {
        if (argSize > 32768U) { // 32768 is large
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_WITH_HANDLE_LARGE);
        } else if (argSize > 4096U) { // 4096 is huge
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_WITH_HANDLE_HUGE);
        } else if (argSize > 1024U) { // 1024 is the big
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_WITH_HANDLE_BIG);
        } else {
            profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_WITH_HANDLE);
        }
    } else {
        stm->ClearFlowCtrlFlag();
        profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_WITH_HANDLE_FLOW_CTRL);
    }

    const rtError_t error =
        impl_->KernelLaunchWithHandle(hdl, tilingKey, coreDim, argsInfo, stm, cfgInfo, isLaunchVec);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelLaunchEx(const char_t * const opName, const void * const args,
    const uint32_t argsSize, const uint32_t flags, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_LAUNCH_EX);
    const rtError_t error = impl_->KernelLaunchEx(opName, args, argsSize, flags, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetServerIDBySDID(uint32_t sdid, uint32_t *srvId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GetServerIDBySDID);
    const rtError_t error = impl_->GetServerIDBySDID(sdid, srvId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CpuKernelLaunch(const rtKernelLaunchNames_t * const launchNames, const uint32_t coreDim,
    const rtArgsEx_t * const argsInfo, Stream * const stm, const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CpuKernelLaunch);
    const rtError_t error = impl_->CpuKernelLaunch(launchNames, coreDim, argsInfo, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CpuKernelLaunchExWithArgs(const char_t * const opName,
    const uint32_t coreDim, const rtAicpuArgsEx_t * const argsInfo, Stream * const stm,
    const uint32_t flag, const uint32_t kernelType)
{
    bool profStarted = false;
    const uint32_t argSize = argsInfo->argsSize;
    if (argSize > 32768U) { // 32768 is large
        profStarted = CallApiBegin(RT_PROF_API_CpuKernelLaunch_EX_WITH_ARG_LARGE);
    } else if (argSize > 4096U) { // 4096 is huge
        profStarted = CallApiBegin(RT_PROF_API_CpuKernelLaunch_EX_WITH_ARG_HUGE);
    } else if (argSize > 1024U) { // 1024 is the big
        profStarted = CallApiBegin(RT_PROF_API_CpuKernelLaunch_EX_WITH_ARG_BIG);
    } else {
        profStarted = CallApiBegin(RT_PROF_API_CpuKernelLaunch_EX_WITH_ARG);
    }

    const rtError_t error = impl_->CpuKernelLaunchExWithArgs(opName, coreDim, argsInfo, stm, flag, kernelType);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MultipleTaskInfoLaunch(const rtMultipleTaskInfo_t * const taskInfo, Stream * const stm,
    const uint32_t flag)
{
    return impl_->MultipleTaskInfoLaunch(taskInfo, stm, flag);
}

rtError_t ApiProfileDecorator::BinaryLoad(const rtDevBinary_t * const bin, Program ** const prog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_LOAD);
    const rtError_t error = impl_->BinaryLoad(bin, prog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryGetFunction(const Program * const prog, const uint64_t tilingKey,
                                                 Kernel ** const funcHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_GET_FUNCTION);
    const rtError_t error = impl_->BinaryGetFunction(prog, tilingKey, funcHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryLoadWithoutTilingKey(const void *data, const uint64_t length,
                                                          Program ** const prog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_LOAD_WITHOUT_TILING_KEY);
    const rtError_t error = impl_->BinaryLoadWithoutTilingKey(data, length, prog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryGetFunctionByName(const Program * const binHandle, const char_t *kernelName,
                                                       Kernel ** const funcHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_GET_FUNCTION_BY_NAME);
    const rtError_t error = impl_->BinaryGetFunctionByName(binHandle, kernelName, funcHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryGetFunctionByEntry(const Program * const binHandle, const uint64_t funcEntry,
                                                        Kernel ** const funcHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_GET_FUNCTION_BY_ENTRY);
    const rtError_t error = impl_->BinaryGetFunctionByEntry(binHandle, funcEntry, funcHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryUnLoad(Program * const binHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_UNLOAD);
    const rtError_t error = impl_->BinaryUnLoad(binHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryLoadFromFile(const char_t * const binPath,
                                                  const rtLoadBinaryConfig_t * const optionalCfg,
                                                  Program **handle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_LOAD_FROM_FILE);
    const rtError_t error = impl_->BinaryLoadFromFile(binPath, optionalCfg, handle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BinaryLoadFromData(const void * const data, const uint64_t length,
                                                  const rtLoadBinaryConfig_t * const optionalCfg, Program **handle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BINARY_LOAD_FROM_DATA);
    const rtError_t error = impl_->BinaryLoadFromData(data, length, optionalCfg, handle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::FuncGetAddr(const Kernel * const funcHandle, void ** const aicAddr, void ** const aivAddr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_FUNC_GET_ADDR);
    const rtError_t error = impl_->FuncGetAddr(funcHandle, aicAddr, aivAddr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchKernel(Kernel * const kernel, uint32_t blockDim, const rtArgsEx_t * const argsInfo,
                                            Stream * const stm, const rtTaskCfgInfo_t * const cfgInfo)
{
    bool profStarted = false;
    const uint32_t argSize = argsInfo->argsSize;
    if (argSize > 32768U) { // 32768 is large
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_LARGE);
    } else if (argSize > 4096U) { // 4096 the huge
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_HUGE);
    } else if (argSize > 1024U) { // 1024 is the big
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_BIG);
    } else {
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL);
    }

    const rtError_t error = impl_->LaunchKernel(kernel, blockDim, argsInfo, stm, cfgInfo);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchKernelV2(Kernel * const kernel, uint32_t blockDim, const RtArgsWithType * const argsWithType,
    Stream * const stm, const rtKernelLaunchCfg_t * const cfg)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_V2);
    const rtError_t error = impl_->LaunchKernelV2(kernel, blockDim, argsWithType, stm, cfg);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchKernelV3(Kernel * const kernel, const rtArgsEx_t * const argsInfo,
                                              Stream * const stm, const rtLaunchConfig_t * const launchConfig)
{
    bool profStarted = false;
    const uint32_t argSize = argsInfo->argsSize;
    if (argSize > 32768U) { // 32768 is large
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_LARGE);
    } else if (argSize > 4096U) { // big then 4096 is huge
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_HUGE);
    } else if (argSize > 1024U) { // 1024 is the big
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL_BIG);
    } else {
        profStarted = CallApiBegin(RT_PROF_API_LAUNCH_KERNEL);
    }

    const rtError_t error = impl_->LaunchKernelV3(kernel, argsInfo, stm, launchConfig);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DatadumpInfoLoad(const void * const dumpInfo, const uint32_t length, const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DATA_DUMP_INFO_LOAD);
    const rtError_t error = impl_->DatadumpInfoLoad(dumpInfo, length, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::AicpuInfoLoad(const void * const aicpuInfo, const uint32_t length)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_AI_CPU_INFO_LOAD);
    const rtError_t error = impl_->AicpuInfoLoad(aicpuInfo, length);
    CallApiEnd(profStarted, error);

    return error;
}

rtError_t ApiProfileDecorator::StreamCreate(Stream ** const stm, const int32_t priority, const uint32_t flags,
    DvppGrp *grp)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_CREATE);
    const rtError_t error = impl_->StreamCreate(stm, priority, flags, grp);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamDestroy(Stream * const stm, const bool flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_DESTROY);
    const rtError_t error = impl_->StreamDestroy(stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamWaitEvent(Stream * const stm, Event * const evt, const uint32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_WAITEVENT);
    const rtError_t error = impl_->StreamWaitEvent(stm, evt, timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamSynchronize(Stream * const stm, const int32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_SYNCHRONIZE);
    const rtError_t error = impl_->StreamSynchronize(stm, timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamSetMode(Stream * const stm, const uint64_t stmMode)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_SET_MODE);
    const rtError_t error = impl_->StreamSetMode(stm, stmMode);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamGetMode(const Stream * const stm, uint64_t * const stmMode)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_GET_MODE);
    const rtError_t error = impl_->StreamGetMode(stm, stmMode);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::EventCreate(Event ** const evt, const uint64_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_EVENT_CREATE);
    const rtError_t error = impl_->EventCreate(evt, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_EVENT_CREATE_EX);
    const rtError_t error = impl_->EventCreateEx(evt, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GetEventID);
    const rtError_t error = impl_->GetEventID(evt, evtId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::EventDestroy(Event *evt)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_EVENT_DESTROY);
    const rtError_t error = impl_->EventDestroy(evt);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_EVENT_RECORD);
    const rtError_t error = impl_->EventRecord(evt, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::EventSynchronize(Event * const evt, const int32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_EVENT_SYNCHRONIZE);
    const rtError_t error = impl_->EventSynchronize(evt, timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevMalloc(void ** const devPtr, const uint64_t size, const rtMemType_t type,
    const uint16_t moduleId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEV_MALLOC);
    const rtError_t error = impl_->DevMalloc(devPtr, size, type, moduleId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevFree(void * const devPtr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEV_FREE);
    const rtError_t error = impl_->DevFree(devPtr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevMallocCached(void ** const devPtr, const uint64_t size, const rtMemType_t type,
    const uint16_t moduleId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CAHCEDMEM_ALLOC);
    const rtError_t error = impl_->DevMallocCached(devPtr, size, type, moduleId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevDvppMalloc(void ** const devPtr, const uint64_t size, const uint32_t flag,
    const uint16_t moduleId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEV_DVPP_MALLOC);
    const rtError_t error = impl_->DevDvppMalloc(devPtr, size, flag, moduleId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevDvppFree(void * const devPtr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEV_DVPP_FREE);
    const rtError_t error = impl_->DevDvppFree(devPtr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemAdvise(void *devPtr, const uint64_t count, const uint32_t advise)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_ADVISE);
    const rtError_t error = impl_->MemAdvise(devPtr, count, advise);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::HostMalloc(void ** const hostPtr, const uint64_t size, const uint16_t moduleId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_HOST_MALLOC);
    const rtError_t error = impl_->HostMalloc(hostPtr, size, moduleId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::HostFree(void * const hostPtr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_HOST_FREE);
    const rtError_t error = impl_->HostFree(hostPtr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ManagedMemAlloc(void ** const ptr, const uint64_t size, const uint32_t flag,
    const uint16_t moduleId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MANAGEDMEM_ALLOC);
    const rtError_t error = impl_->ManagedMemAlloc(ptr, size, flag, moduleId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ManagedMemFree(const void * const ptr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MANAGEDMEM_FREE);
    const rtError_t error = impl_->ManagedMemFree(ptr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemCopySync(void * const dst, const uint64_t destMax, const void * const src,
    const uint64_t cnt, const rtMemcpyKind_t kind, const uint32_t checkKind)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_CPY, cnt, kind);
    const rtError_t error = impl_->MemCopySync(dst, destMax, src, cnt, kind, checkKind);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemcpyAsync(void * const dst, const uint64_t destMax, const void * const src,
    const uint64_t cnt, const rtMemcpyKind_t kind, Stream * const stm, const rtTaskCfgInfo_t * const cfgInfo,
    const rtD2DAddrCfgInfo_t * const addrCfg, bool checkKind, const rtMemcpyConfig_t * const memcpyConfig)
{
    UNUSED(checkKind);
    UNUSED(memcpyConfig);
    const bool isNotFlowCtrl = ((stm == nullptr) || (!(stm->GetFlowCtrlFlag())));
    uint16_t profileType = RT_PROF_API_MEMCPY_ASYNC;

    rtProfApiType_t typeTmp = (cnt > 4096ULL) ? RT_PROF_API_MEMCPY_ASYNC_HUGE : RT_PROF_API_MEMCPY_ASYNC;
    profileType = (!isNotFlowCtrl) ? RT_PROF_API_MEMCPY_ASYNC_FLOW_CTRL : typeTmp;

    if (!isNotFlowCtrl) {
        stm->ClearFlowCtrlFlag();
    }

    const bool profStarted = CallApiBegin(profileType, cnt, kind);
    const rtError_t error = impl_->MemcpyAsync(dst, destMax, src, cnt, kind, stm, cfgInfo, addrCfg);
    CallApiEnd(profStarted, error);
    return error;
}
rtError_t ApiProfileDecorator::GetDevArgsAddr(Stream * const stm, rtArgsEx_t * const argsInfo,
    void ** const devArgsAddr, void ** const argsHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_DEV_ARG_ADDR);
    const rtError_t error = impl_->GetDevArgsAddr(stm, argsInfo, devArgsAddr, argsHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ReduceAsync(void * const dst, const void * const src, const uint64_t cnt,
    const rtRecudeKind_t kind, const rtDataType_t type, Stream * const stm,
    const rtTaskCfgInfo_t * const cfgInfo)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_ReduceAsync, cnt, kind);
    const rtError_t error = impl_->ReduceAsync(dst, src, cnt, kind, type, stm, cfgInfo);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ReduceAsyncV2(void * const dst, const void * const src, const uint64_t cnt,
    const rtRecudeKind_t kind, const rtDataType_t type, Stream * const stm, void * const overflowAddr)
{
    bool profStarted = false;
    const Runtime *const rtInstance = Runtime::Instance();
    NULL_PTR_RETURN_MSG(rtInstance, RT_ERROR_INSTANCE_NULL);
    Context *const curCtx = rtInstance->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device *const dev = curCtx->Device_();
    NULL_PTR_RETURN_MSG(dev, RT_ERROR_DEVICE_NULL);
    const uint32_t tsVersion = dev->GetTschVersion() & 0xFFFFU;  // low 16bit means tschverion
    const auto reduceOverflowProp = dev->GetDevProperties().reduceOverflow;
    if ((reduceOverflowProp == ReduceOverflowType::REDUCE_OVERFLOW_TS_VERSION_REDUCE_V2_ID) &&
        (tsVersion >= static_cast<uint32_t>(TS_VERSION_REDUCE_V2_ID))) {
        profStarted = CallApiBegin(RT_PROF_API_REDUCE_ASYNC_V2);
    } else if ((reduceOverflowProp == ReduceOverflowType::REDUCE_OVERFLOW_TS_VERSION_REDUCV2_SUPPORT_DC) &&
        (tsVersion >= static_cast<uint32_t>(TS_VERSION_REDUCV2_SUPPORT_DC))) {
        profStarted = CallApiBegin(RT_PROF_API_REDUCE_ASYNC_V2);
    } else {
        profStarted = CallApiBegin(RT_PROF_API_REDUCE_ASYNC_V2, cnt, kind);
    }
    const rtError_t error = impl_->ReduceAsyncV2(dst, src, cnt, kind, type, stm, overflowAddr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemCopy2DSync(void * const dst, const uint64_t dstPitch, const void * const src,
    const uint64_t srcPitch, const uint64_t width, const uint64_t height,
    const rtMemcpyKind_t kind, const rtMemcpyKind newKind)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_CPY2D);
    const rtError_t error = impl_->MemCopy2DSync(dst, dstPitch, src, srcPitch, width, height, kind, newKind);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemCopy2DAsync(void * const dst, const uint64_t dstPitch, const void * const src,
    const uint64_t srcPitch, const uint64_t width, const uint64_t height, Stream * const stm,
    const rtMemcpyKind_t kind, const rtMemcpyKind newKind)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_CPY2D_ASYNC, width * height, kind);
    const rtError_t error = impl_->MemCopy2DAsync(dst, dstPitch, src, srcPitch, width, height, stm, kind, newKind);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemcpyAsyncPtr(void * const memcpyAddrInfo, const uint64_t destMax,
    const uint64_t count, Stream * const stm, const rtTaskCfgInfo_t * const cfgInfo, const bool isMemcpyDesc)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_CPY_ASYNC_PTR, count, RT_MEMCPY_ADDR_DEVICE_TO_DEVICE);
    const rtError_t error = impl_->MemcpyAsyncPtr(memcpyAddrInfo, destMax, count, stm, cfgInfo, isMemcpyDesc);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemcpyHostTask(void * const dst, const uint64_t destMax, const void * const src,
    const uint64_t cnt, const rtMemcpyKind_t kind, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_HOST_TASK_MEMCPY);
    const rtError_t error = impl_->MemcpyHostTask(dst, destMax, src, cnt, kind, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::SetDevice(const int32_t devId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_SET_DEVICE);
    const rtError_t error = impl_->SetDevice(devId);
    CallApiEnd(profStarted, error, static_cast<uint32_t>(devId));
    return error;
}

rtError_t ApiProfileDecorator::DeviceReset(const int32_t devId, const bool isForceReset)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEVICE_RESET);
    const rtError_t error = impl_->DeviceReset(devId, isForceReset);
    CallApiEnd(profStarted, error, static_cast<uint32_t>(devId));
    return error;
}

rtError_t ApiProfileDecorator::DeviceResetForce(const int32_t devId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEVICE_RESET_FORCE);
    const rtError_t error = impl_->DeviceResetForce(devId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DeviceSynchronize(const int32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEVICE_SYNCHRONIZE);
    const rtError_t error = impl_->DeviceSynchronize(timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ContextCreate(Context ** const inCtx, const int32_t devId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CONTEXT_CREATE);
    const rtError_t error = impl_->ContextCreate(inCtx, devId);
    CallApiEnd(profStarted, error, static_cast<uint32_t>(devId));
    return error;
}

rtError_t ApiProfileDecorator::ContextDestroy(Context * const inCtx)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CONTEXT_DESTROY);
    const uint32_t devId = inCtx->Device_()->Id_();
    const rtError_t error = impl_->ContextDestroy(inCtx);
    CallApiEnd(profStarted, error, devId);
    return error;
}

rtError_t ApiProfileDecorator::ContextGetCurrent(Context ** const inCtx)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CONTEXT_GET_CURRENT);
    const rtError_t error = impl_->ContextGetCurrent(inCtx);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetPrimaryCtxState(const int32_t devId, uint32_t *flags, int32_t *active)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_DEFAULT_CTX_STATE);
    const rtError_t error = impl_->GetPrimaryCtxState(devId, flags, active);
    CallApiEnd(profStarted, error);
    return error;
}
rtError_t ApiProfileDecorator::ContextSetCurrent(Context * const inCtx)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CONTEXT_SETCURRENT);
    const rtError_t error = impl_->ContextSetCurrent(inCtx);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NameStream(Stream * const stm, const char_t * const name)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(name, RT_ERROR_INVALID_VALUE);

    const uint32_t nameLen = strnlen(name, static_cast<size_t>(M_PROF_STREAM_NAME_LEN));
    if (nameLen >= static_cast<uint32_t>(M_PROF_STREAM_NAME_LEN)) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream name too long, range[0, %u).", M_PROF_STREAM_NAME_LEN);
        return RT_ERROR_PROF_NAME;
    }
    stm->SetName(name);
    return impl_->NameStream(stm, name);
}

rtError_t ApiProfileDecorator::ModelCreate(Model ** const mdl, const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_CREATE);
    const rtError_t error = impl_->ModelCreate(mdl, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelSetExtId(Model * const mdl, const uint32_t extId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_SET_EXT_ID);
    const rtError_t error = impl_->ModelSetExtId(mdl, extId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelDestroy(Model * const mdl)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_DESTROY);
    const rtError_t error = impl_->ModelDestroy(mdl);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelBindStream(Model * const mdl, Stream * const stm, const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_BIND_STREAM);
    const rtError_t error = impl_->ModelBindStream(mdl, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelUnbindStream(Model * const mdl, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_UNBIND_STREAM);
    const rtError_t error = impl_->ModelUnbindStream(mdl, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelExecute(Model *const mdl, Stream * const stm,
    const uint32_t flag, int32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_EXECUTE);
    const rtError_t error = impl_->ModelExecute(mdl, stm, flag, timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelExecuteSync(Model *const mdl, int32_t timeout)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_EXECUTE_SYNC);
    const rtError_t error = impl_->ModelExecuteSync(mdl, timeout);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelExecuteAsync(Model *const mdl, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_EXECUTE_ASYNC);
    const rtError_t error = impl_->ModelExecuteAsync(mdl, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NotifyCreate(const int32_t deviceId, Notify ** const retNotify, uint64_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_NotifyCreate);
    const rtError_t error = impl_->NotifyCreate(deviceId, retNotify, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NotifyDestroy(Notify * const inNotify)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_NotifyDestroy);
    const rtError_t error = impl_->NotifyDestroy(inNotify);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NotifyRecord(Notify * const inNotify, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_NotifyRecord);
    const rtError_t error = impl_->NotifyRecord(inNotify, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NotifyReset(Notify * const inNotify)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_NOTIFY_RESET);
    const rtError_t error = impl_->NotifyReset(inNotify);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::NotifyWait(Notify * const inNotify, Stream * const stm, const uint32_t timeOut)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_NotifyWait);
    const rtError_t error = impl_->NotifyWait(inNotify, stm, timeOut);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::IpcOpenNotify(Notify ** const retNotify, const char_t * const name, uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_IpcOpenNotify);
    const rtError_t error = impl_->IpcOpenNotify(retNotify, name, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelSetSchGroupId(Model * const mdl, const int16_t schGrpId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_SET_SCH_GROUP_ID);
    const rtError_t error = impl_->ModelSetSchGroupId(mdl, schGrpId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ModelTaskUpdate(Stream *desStm, uint32_t desTaskId, Stream *sinkStm,
                                               rtMdlTaskUpdateInfo_t *para)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MODEL_TASK_UPDATE);
    const rtError_t error = impl_->ModelTaskUpdate(desStm, desTaskId, sinkStm, para);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::SubscribeReport(const uint64_t threadId, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_rtSubscribeReport);
    const rtError_t error = impl_->SubscribeReport(threadId, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CallbackLaunch(const rtCallback_t callBackFunc, void * const fnData,
    Stream * const stm, const bool isBlock)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_rtCallbackLaunch);
    const rtError_t error = impl_->CallbackLaunch(callBackFunc, fnData, stm, isBlock);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::ProcessReport(const int32_t timeout, const bool noLog)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_rtProcessReport);
    const rtError_t error = impl_->ProcessReport(timeout, noLog);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::UnSubscribeReport(const uint64_t threadId, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_rtUnSubscribeReport);
    const rtError_t error = impl_->UnSubscribeReport(threadId, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetRunMode(rtRunMode * const runMode)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_rtGetRunMode);
    const rtError_t error = impl_->GetRunMode(runMode);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LabelSwitchByIndex(void * const ptr, const uint32_t maxVal, void * const labelInfoPtr,
    Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LabelSwitchByIndex);
    const rtError_t error = impl_->LabelSwitchByIndex(ptr, maxVal, labelInfoPtr, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LabelGotoEx(Label * const lbl, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LabelGotoEx);
    const rtError_t error = impl_->LabelGotoEx(lbl, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LabelListCpy(Label ** const lbl, const uint32_t labelNumber, void * const dst,
    const uint32_t dstMax)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_Label2Content);
    const rtError_t error = impl_->LabelListCpy(lbl, labelNumber, dst, dstMax);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StarsTaskLaunch(const void * const sqe, const uint32_t sqeLen, Stream * const stm,
    const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STARS_TASK_LAUNCH);
    const rtError_t error = impl_->StarsTaskLaunch(sqe, sqeLen, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LabelDestroy(Label * const lbl)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LABELDESTROY);
    const rtError_t error = impl_->LabelDestroy(lbl);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CmoTaskLaunch(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm,
    const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CMO_TASK_LAUNCH);
    const rtError_t error = impl_->CmoTaskLaunch(taskInfo, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CmoAddrTaskLaunch(void *cmoAddrInfo, const uint64_t destMax,
    const rtCmoOpCode_t cmoOpCode, Stream * const stm, const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CMO_ADDR_TASK_LAUNCH);
    const rtError_t error = impl_->CmoAddrTaskLaunch(cmoAddrInfo, destMax, cmoOpCode, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::BarrierTaskLaunch(const rtBarrierTaskInfo_t * const taskInfo, Stream * const stm,
    const uint32_t flag)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_BARRIER_TASK_LAUNCH);
    const rtError_t error = impl_->BarrierTaskLaunch(taskInfo, stm, flag);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CtxSetSysParamOpt(const rtSysParamOpt configOpt, const int64_t configVal)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CtxSetSysParamOpt);
    const rtError_t error = impl_->CtxSetSysParamOpt(configOpt, configVal);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CtxGetSysParamOpt(const rtSysParamOpt configOpt, int64_t * const configVal)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CtxGetSysParamOpt);
    const rtError_t error = impl_->CtxGetSysParamOpt(configOpt, configVal);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CtxGetOverflowAddr(void ** const overflowAddr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CtxGetOverflowAddr);
    const rtError_t error = impl_->CtxGetOverflowAddr(overflowAddr);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetDeviceSatStatus(void * const outputAddrPtr, const uint64_t outputSize,
    Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GetDeviceSatStatus);
    const rtError_t error = impl_->GetDeviceSatStatus(outputAddrPtr, outputSize, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CleanDeviceSatStatus(Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CleanDeviceSatStatus);
    const rtError_t error = impl_->CleanDeviceSatStatus(stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::StreamClear(Stream * const stm, rtClearStep_t step)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_STREAM_CLEAR);
    const rtError_t error = impl_->StreamClear(stm, step);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetVisibleDeviceIdByLogicDeviceId(const int32_t logicDeviceId,
    int32_t * const visibleDeviceId)
{
    return impl_->GetVisibleDeviceIdByLogicDeviceId(logicDeviceId, visibleDeviceId);
}

rtError_t ApiProfileDecorator::GetHostAtomicCapabilities(uint32_t* capabilities, const rtAtomicOperation* operations,
    const uint32_t count, int32_t deviceId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_HOST_ATOMIC_CAPABILITIES);
    const rtError_t error = impl_->GetHostAtomicCapabilities(capabilities, operations, count, deviceId);
    CallApiEnd(profStarted, error, static_cast<uint32_t>(deviceId));
    return error;
}

rtError_t ApiProfileDecorator::GetP2PAtomicCapabilities(uint32_t* capabilities, const rtAtomicOperation* operations,
    const uint32_t count, int32_t srcDeviceId, int32_t dstDeviceId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_P2P_ATOMIC_CAPABILITIES);
    const rtError_t error = impl_->GetP2PAtomicCapabilities(capabilities, operations, count, srcDeviceId, dstDeviceId);
    CallApiEnd(profStarted, error, static_cast<uint32_t>(srcDeviceId));
    return error;
}

rtError_t ApiProfileDecorator::GetLogicDevIdByUserDevId(const int32_t userDevId, int32_t * const logicDevId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_USER_TO_LOGIC_ID);
    const rtError_t error = impl_->GetLogicDevIdByUserDevId(userDevId, logicDevId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetUserDevIdByLogicDevId(const int32_t logicDevId, int32_t * const userDevId)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LOGIC_TO_USER_ID);
    const rtError_t error = impl_->GetUserDevIdByLogicDevId(logicDevId, userDevId);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::DevMalloc(void ** const devPtr, uint64_t size, rtMallocPolicy policy, rtMallocAdvise advise,
                                        const rtMallocConfig_t * const cfg)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_DEV_MALLOC);
    const rtError_t error = impl_->DevMalloc(devPtr, size, policy, advise, cfg);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchDvppTask(const void * const sqe, const uint32_t sqeLen, Stream * const stm, rtDvppCfg_t *cfg)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LAUNCH_DVPP_TASK);
    const rtError_t error = impl_->LaunchDvppTask(sqe, sqeLen, stm, cfg);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchRandomNumTask(const rtRandomNumTaskInfo_t *taskInfo, Stream * const stm, void *reserve)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LAUNCH_RANDOM_NUM_TASK);
    const rtError_t error = impl_->LaunchRandomNumTask(taskInfo, stm, reserve);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsInit(Kernel * const funcHandle, RtArgsHandle **argsHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_INIT);
    const rtError_t error = impl_->KernelArgsInit(funcHandle, argsHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsAppendPlaceHolder(RtArgsHandle *argsHandle, ParaDetail **paraHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_APEND_PLACE_HOLDER);
    const rtError_t error = impl_->KernelArgsAppendPlaceHolder(argsHandle, paraHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsGetPlaceHolderBuffer(RtArgsHandle *argsHandle, ParaDetail *paraHandle,
    size_t dataSize, void **bufferAddr)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_GET_PLACE_HOLDER_BUFF);
    const rtError_t error = impl_->KernelArgsGetPlaceHolderBuffer(argsHandle, paraHandle, dataSize, bufferAddr);
    CallApiEnd(profStarted, error);
    return error;
}
rtError_t ApiProfileDecorator::KernelArgsGetHandleMemSize(Kernel * const funcHandle, size_t *memSize)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_GET_HANDLE_MEM_SIZE);
    const rtError_t error = impl_->KernelArgsGetHandleMemSize(funcHandle, memSize);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsFinalize(RtArgsHandle *argsHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_FINALIZE);
    const rtError_t error = impl_->KernelArgsFinalize(argsHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsGetMemSize(Kernel * const funcHandle, size_t userArgsSize, size_t *actualArgsSize)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_GET_MEM_SIZE);
    const rtError_t error = impl_->KernelArgsGetMemSize(funcHandle, userArgsSize, actualArgsSize);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsInitByUserMem(Kernel * const funcHandle, RtArgsHandle *argsHandle, void *userHostMem,
        size_t actualArgsSize)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_INIT_BY_USER_MEM);
    const rtError_t error = impl_->KernelArgsInitByUserMem(funcHandle, argsHandle, userHostMem, actualArgsSize);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::KernelArgsAppend(RtArgsHandle *argsHandle, void *para, size_t paraSize, ParaDetail **paraHandle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_KERNEL_ARGS_APEND);
    const rtError_t error = impl_->KernelArgsAppend(argsHandle, para, paraSize, paraHandle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemcpyBatch(void **dsts, void **srcs, size_t *sizes, size_t count,
    rtMemcpyBatchAttr *attrs, size_t *attrsIdxs, size_t numAttrs, size_t *failIdx)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEMCPY_BATCH);
    const rtError_t error = impl_->MemcpyBatch(dsts, srcs, sizes, count, attrs, attrsIdxs, numAttrs, failIdx);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemWriteValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_WRITE_VALUE);
    const rtError_t error = impl_->MemWriteValue(devAddr, value, flag, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemWaitValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEM_WAIT_VALUE);
    const rtError_t error = impl_->MemWaitValue(devAddr, value, flag, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::GetCmoDescSize(size_t *size)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_CMO_DESC_SIZE);
    const rtError_t error = impl_->GetCmoDescSize(size);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::SetCmoDesc(rtCmoDesc_t cmoDesc, void *srcAddr, size_t srcLen)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_SET_CMO_DESC);
    const rtError_t error = impl_->SetCmoDesc(cmoDesc, srcAddr, srcLen);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::MemcpyBatchAsync(void** const dsts, const size_t* const destMaxs, void** const srcs, const size_t* const sizes,
    const size_t count, const rtMemcpyBatchAttr* const attrs, const size_t* const attrsIdxs, const size_t numAttrs, size_t* const failIdx,
    Stream* const stm)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_MEMCPY_ASYNC_BATCH);
    const rtError_t error =
        impl_->MemcpyBatchAsync(dsts, destMaxs, srcs, sizes, count, attrs, attrsIdxs, numAttrs, failIdx, stm);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::LaunchHostFunc(Stream * const stm, const rtCallback_t callBackFunc, void * const fnData)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_LAUNCH_HOST_CALLBACK);
    const rtError_t error = impl_->LaunchHostFunc(stm, callBackFunc, fnData);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CacheLastTaskOpInfo(const void * const infoPtr, const size_t infoSize)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CACHE_LAST_TASK_OP_INFO);
    const rtError_t error = impl_->CacheLastTaskOpInfo(infoPtr, infoSize);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::CacheLastTaskExtendInfo(const char* const extendInfoPtr, const size_t infoSize)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_CACHE_LAST_TASK_EXTEND_INFO);
    const rtError_t error = impl_->CacheLastTaskExtendInfo(extendInfoPtr, infoSize);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_GET_EVENT_HANDLE);
    const rtError_t error = impl_->IpcGetEventHandle(evt, handle);
    CallApiEnd(profStarted, error);
    return error;
}

rtError_t ApiProfileDecorator::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    const bool profStarted = CallApiBegin(RT_PROF_API_OPEN_EVENT_HANDLE);
    const rtError_t error = impl_->IpcOpenEventHandle(handle, event);
    CallApiEnd(profStarted, error);
    return error;
}

}  // namespace runtime
}  // namespace cce
