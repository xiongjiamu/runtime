/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl_soma.hpp"
#include "base.hpp"
#include "stream.hpp"
#include "stream_sqcq_manage.hpp"
#include "event.hpp"
#include "program.hpp"
#include "notify.hpp"
#include "device.hpp"
#include "task.hpp"
#include "host_task.hpp"
#include "osal.hpp"
#include "profiler.hpp"
#include "npu_driver.hpp"
#include "device_state_callback_manager.hpp"
#include "task_fail_callback_manager.hpp"
#include "prof_ctrl_callback_manager.hpp"
#include "profiling_agent.hpp"
#include "error_message_manage.hpp"
#include "device_msg_handler.hpp"
#include "thread_local_container.hpp"
#include "dvpp_grp.hpp"
#include "driver/ascend_hal.h"
#include "task_submit.hpp"
#include "platform/platform_info.h"
#include "stream_factory.hpp"
#include "device/device_error_proc.hpp"
#include "stream_state_callback_manager.hpp"
#include "heterogenous.h"
#include "capture_model.hpp"
#include "capture_model_utils.hpp"
#include "stars_engine.hpp"
#include "binary_loader.hpp"
#include "args_handle_allocator.hpp"
#include "para_convertor.hpp"
#include "soc_info.h"
#include "ipc_event.hpp"
#include "inner_thread_local.hpp"
#include "soma.hpp"
#include "aicpu_c.hpp"
 
namespace cce {
namespace runtime {
 
rtError_t ApiImplSoma::StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool create.");
    return SomaApi::StreamMemPoolCreate(memPool, poolProps);
}
 
rtError_t ApiImplSoma::StreamMemPoolDestroy(const rtMemPool_t memPool)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool destroy, poolId=%#" PRIx64 ".", RtPtrToValue(memPool));
    return SomaApi::StreamMemPoolDestroy(memPool);
}
 
rtError_t ApiImplSoma::StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool set attribute, poolId=%#" PRIx64 ", attr=%u.", RtPtrToValue(memPool), static_cast<uint32_t>(attr));
    return SomaApi::StreamMemPoolSetAttr(memPool, attr, value);
}
 
rtError_t ApiImplSoma::StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool get attribute, poolId=%#" PRIx64 ", attr=%u.", RtPtrToValue(memPool), static_cast<uint32_t>(attr));
    return SomaApi::StreamMemPoolGetAttr(memPool, attr, value);
}
 
rtError_t ApiImplSoma::MemPoolMallocAsync(void ** const devPtr, const uint64_t size, const rtMemPool_t memPoolId,
                                      Stream * const stm)
{
    COND_RETURN_ERROR(stm == nullptr, RT_ERROR_STREAM_NULL, "Invalid stream for malloc pool async.");
    const int32_t streamId = stm->Id_();
    RT_LOG(RT_LOG_DEBUG, "Memory allocation stream_id=%d.", streamId);
 
    // Align the allocation size to DEVICE_POOL_MIN_BLOCK_SIZE
    uint64_t aligned_size = (size + DEVICE_POOL_MIN_BLOCK_SIZE - 1) & ~(DEVICE_POOL_MIN_BLOCK_SIZE - 1);
    rtError_t error = SomaApi::AllocFromMemPool(devPtr, aligned_size, memPoolId, streamId);
    COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "AllocFromMemPool failed.");
    RT_LOG(RT_LOG_INFO, "Memory allocated success! Start ptr=0x%llx, end ptr=0x%llx", size, RtPtrToValue<void *>(memPoolId),
           RtPtrToValue(*devPtr), (RtPtrToValue(*devPtr) + size));
    uint64_t va = RtPtrToValue(*devPtr);
    
    AicpuOpType opType = AicpuOpType::MALLOC;
    ReuseFlag flag = ReuseFlag::REUSE_FLAG_NONE;
    error = SomaAicpuKernelLaunch("SomaMemMng", aligned_size, va, memPoolId, stm, static_cast<int32_t>(opType), static_cast<int32_t>(flag));
    RT_LOG(RT_LOG_INFO, "Memory allocated from pool, size=%" PRIu64 ", memPoolId=%" PRIx64,
           size, RtPtrToValue<void *> (memPoolId));
    return error;
}
 
rtError_t ApiImplSoma::MemPoolFreeAsync(void * const ptr, Stream * const stm)
{
    COND_RETURN_ERROR(stm == nullptr, RT_ERROR_STREAM_NULL, "Invalid stream for malloc pool async.");
 
    RT_LOG(RT_LOG_DEBUG, "Free memory ptr=%" PRIx64 ", stream_id=%d.", RtPtrToValue(ptr), stm->Id_());
 
    rtMemPool_t memPool = RtPtrToPtr<rtMemPool_t>(SomaApi::FindMemPoolByPtr(ptr));
    COND_RETURN_ERROR(memPool == nullptr, RT_ERROR_INVALID_VALUE, "Find mempool ptr == nullptr.");
    uint64_t va = RtPtrToValue(ptr);
    rtError_t error = SomaApi::FreeToMemPool(ptr);
    COND_RETURN_ERROR(
        error != RT_ERROR_NONE, error, "Failed to release va to the memory pool, ptr=%" PRIx64 ", stream_id=%d.",
        RtPtrToValue(ptr), stm->Id_());
    RT_LOG(
        RT_LOG_INFO, "The va is successfully released to the memory pool, ptr=%" PRIx64 ", stream_id=%d.",
        RtPtrToValue(ptr), stm->Id_());
 
    AicpuOpType opType = AicpuOpType::FREE;
    ReuseFlag flag = ReuseFlag::REUSE_FLAG_NONE;
    error = SomaAicpuKernelLaunch("SomaMemMng", 0ULL, va, memPool, stm, static_cast<int32_t>(opType), static_cast<int32_t>(flag));
    
    return error;
}
 
rtError_t ApiImplSoma::SomaAicpuLaunchValidation(const rtKernelLaunchNames_t * const launchNames, const uint32_t blockDim,
    const rtArgsEx_t * const argsInfo, const Stream * const stm, const uint32_t flags) const
{
    NULL_PTR_RETURN_MSG_OUTER(launchNames->kernelName, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(argsInfo, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(argsInfo->args, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_AND_MSG_OUTER(argsInfo->argsSize);
 
    COND_RETURN_OUT_ERROR_MSG_CALL(
        (stm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U,
        RT_ERROR_STREAM_INVALID,
        "CPU kernel launch ex with args failed, the stm can not be coprocessor stream flag=%u",
        stm->Flags()
    );
 
    RT_LOG(RT_LOG_DEBUG,
           "Launch CPU kernel params: coreDim=%u, argsSize=%u, hostInputLen=%hu,"
           " flag=%u.", blockDim, argsInfo->argsSize, argsInfo->hostInputInfoNum, flags);
 
    return RT_ERROR_NONE;
}
 
rtError_t ApiImplSoma::SomaAicpuKernelLaunch(const char *kernelName, const uint64_t size, const uint64_t va,
 	     const rtMemPool_t memPool, Stream * const stm, const int32_t opType, const int32_t subCmd)
{   
    rtKernelLaunchNames_t launchNames;
    launchNames.kernelName = kernelName;
    launchNames.soName = nullptr;
    launchNames.opName = nullptr;
 
    SegmentManager* mempool = RtPtrToPtr<SegmentManager*>(memPool);
    
    AicpuPoolCtxArgs args;
    args.size = size;
    args.va = va;
    args.mempoolId = mempool->MemPoolId();
    args.deviceId = mempool->DeviceId();
    args.memAsyncOpType = opType;
    args.memAsyncSubCMD = subCmd;
    RT_LOG(RT_LOG_DEBUG,
        "AICPU arguments: Kernel Name: %s, Size: %" PRIu64 ", VA: %" PRIx64 ", "
        "MemPool: %" PRIx64 ", DeviceID: %u, MemAsyncOpType: %d, MemAsyncSubCMD: %d",
        launchNames.kernelName, args.size, args.va, args.mempoolId, args.deviceId, args.memAsyncOpType, args.memAsyncSubCMD);
 
    rtArgsEx_t rtArgs;
    (void)memset_s(&rtArgs, sizeof(rtArgs), 0, sizeof(rtArgs));
    rtArgs.args = &args;
    rtArgs.argsSize = sizeof(args);
    rtError_t error;
    rtError_t validation_error = SomaAicpuLaunchValidation(&launchNames, 1U, &rtArgs, stm, 0U);
    ERROR_GOTO_MSG_INNER(validation_error, ERROR_RECYCLE, "Soma aicpu kernel validation failed.");
 
    error = StreamLaunchCpuKernel(&launchNames, 1U, &rtArgs, stm, 0U);
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Soma aicpu kernel StreamLaunchCpuKernel failed.");
 
    return RT_ERROR_NONE;
 
ERROR_RECYCLE:
    opType == 1 ? (void)0 : (void)SomaApi::FreeToMemPool(RtValueToPtr<void*>(va));
    return error;
}
 
}  // namespace runtime
}  // namespace cce