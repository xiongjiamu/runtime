/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl.hpp"
#include "base.hpp"
#include "osal.hpp"
#include "profiler.hpp"
#include "npu_driver.hpp"
#include "stream.hpp"
#include "thread_local_container.hpp"
#include "dvpp_grp.hpp"
#include "inner_thread_local.hpp"
#include "api_c.h"
#include "api.hpp"
#include "uvm_callback.hpp"
#include "api_impl.hpp"
#include "api_impl_uvm.hpp"

namespace cce {
namespace runtime {
rtError_t ApiImpl::MemManagedAdvise(const void *const ptr, uint64_t size, uint16_t advise, rtMemManagedLocation location)
{
    RT_LOG(RT_LOG_DEBUG, "MemManaged advise, size=%" PRIu64 ", advise=%u.", size, advise);
    Context *ctx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(ctx, RT_ERROR_CONTEXT_NULL);

    return ctx->Device_()->Driver_()->MemManagedAdvise(ptr, size, advise, location);
}

rtError_t ApiImpl::MemManagedGetAttr(rtMemManagedRangeAttribute attribute, const void *ptr, size_t size, void *data, size_t dataSize)
{
    RT_LOG(RT_LOG_DEBUG, "get memory attribute.");

    Context * const curCtx = CurrentContext();
    Driver *curDrv = nullptr;
    if (ContextManage::CheckContextIsValid(curCtx, true)) {
        const ContextProtect cp(curCtx);
        curDrv = curCtx->Device_()->Driver_();
    } else {
        curDrv = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    }
    NULL_PTR_RETURN_MSG(curDrv, RT_ERROR_DRV_NULL);
    return curDrv->MemManagedGetAttr(attribute, ptr, size, data, dataSize);
}

rtError_t ApiImpl::MemManagedGetAttrs(rtMemManagedRangeAttribute *attributes, size_t numAttributes, const void *ptr, size_t size, void **data, size_t *dataSizes)
{
    RT_LOG(RT_LOG_DEBUG, "get memory attributes.");
    Context * const curCtx = CurrentContext();
    Driver *curDrv = nullptr;

    const bool isContextValid = ContextManage::CheckContextIsValid(curCtx, true);
    if (!isContextValid) {
        curDrv = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    } else {
        const ContextProtect cp(curCtx);
        curDrv = curCtx->Device_()->Driver_();
    }
    NULL_PTR_RETURN_MSG(curDrv, RT_ERROR_DRV_NULL);
    return curDrv->MemManagedGetAttrs(attributes, numAttributes, ptr, size, data, dataSizes);
}

// [CHR]TODO tiny拆分与隔离
rtError_t ApiImplUvm::MemManagedPrefetchAsync(const void* ptr, size_t size, rtMemManagedLocation location,
    uint32_t flags, Stream* const stream)
{
    // [CHR]TODO: 参数校验挪到ApiError层,不留在ApiImpl层
    NULL_PTR_RETURN_MSG(ptr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(stream, RT_ERROR_STREAM_NULL);
    COND_RETURN_ERROR_MSG_INNER((flags != 0),  RT_ERROR_INVALID_VALUE, "Currently flag can only be set to 0");
    // [CHR]TODO: 需要确认驱动接口不支持的场景，对外打日志和打屏到底是打error还是warning级别（是否打屏）
    COND_RETURN_WARN(&halMemManagedPrefetch == nullptr, RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetch does not exist.");
    size_t bufferSize = sizeof(PrefetchParams);
    uint8_t *memBuffer = new (std::nothrow) uint8_t[bufferSize];
    // [CHR]TODO 这里直接判断memBuffer是否为空,不要转换之后再判断,并且日志打一下重要信息，尤其是 bufferSize
    PrefetchParams *params = RtPtrToPtr<PrefetchParams*>(memBuffer);
    NULL_PTR_RETURN_MSG(params, RT_ERROR_MEMORY_ALLOCATION);
    rtError_t ret = UvmCallback::ConvertUvmLocationStruct(params->location, location);
    COND_PROC_RETURN_ERROR_MSG_INNER((ret != RT_ERROR_NONE),  RT_ERROR_INVALID_VALUE, DELETE_A(memBuffer),
        "ConvertUvmLocationStruct failed, retCode=%#x", static_cast<uint32_t>(ret));
    params->paramSize = sizeof(PrefetchParams);
    params->ptr = RtPtrToPtr<DVdeviceptr>(ptr);
    params->size = size;
    params->flags = flags;
    // [CHR]TODO to adapt new LaunchHostFunc func, you will need to add a new para "true" at the end
    Api* const apiInstance = Runtime::Instance()->ApiImpl_();
    NULL_PTR_RETURN_MSG(apiInstance, RT_ERROR_INSTANCE_NULL);
    ret = apiInstance->LaunchHostFunc(stream, UvmCallback::PrefetchCallbackWrapper, static_cast<void *>(memBuffer));
    ERROR_PROC_RETURN_MSG_INNER(ret, DELETE_A(memBuffer), "LaunchHostFunc fails with error code %#x",
        static_cast<uint32_t>(ret));
    return ret;
}

// [CHR]TODO 批量预取接口的参数拷贝需要做重构,重新设计函数用于参数拷贝动作,一拷一解包,原型如下:
// UvmCallback::FillPara(uint8_t *memBuffer, size_t offset, size_t totalLen, xx_type input_data)
// UvmCallback::FillArrayPara(uint8_t *memBuffer, size_t offset, size_t totalLen, xx_type input_data)

rtError_t ApiImplUvm::MemManagedPrefetchBatchAsync(const void** ptrs, size_t* sizes, size_t count,
    rtMemManagedLocation* prefetchLocs, size_t* prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags,
    Stream* const stream)
{
    // [CHR]TODO: 参数校验挪到ApiError层,不留在ApiImpl层
    NULL_PTR_RETURN_MSG(ptrs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(sizes, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(prefetchLocs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(prefetchLocIdxs, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(stream, RT_ERROR_STREAM_NULL);
    // [CHR]TODO: 需要确认驱动接口不支持的场景，对外打日志和打屏到底是打error还是warning级别（是否打屏）
    COND_RETURN_WARN(&halMemManagedPrefetchBatch == nullptr, RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetchBatch does not exist.");
    size_t bufferSize = sizeof(count) + sizeof(numPrefetchLocs) + sizeof(flags) + count * sizeof(DVdeviceptr) +
        count * sizeof(size_t) + numPrefetchLocs * sizeof(drv_uvm_location) + numPrefetchLocs * + sizeof(size_t);
    // [CHR]TODO 这里直接判断memBuffer是否为空,不要转换之后再判断,并且日志打一下重要信息，尤其是 bufferSize
    uint8_t *memBuffer = new (std::nothrow) uint8_t[bufferSize];
    NULL_PTR_RETURN_MSG(memBuffer, RT_ERROR_MEMORY_ALLOCATION);
    RT_LOG(RT_LOG_ERROR, "count %u numPrefetchLocs %u flags %u bufferSize %u", count, numPrefetchLocs, flags, bufferSize);
    size_t tmpOffset = 0;
    // Copy int data
    size_t* tmpPtr = RtPtrToPtr<size_t*>(memBuffer);
    *tmpPtr = count;
    tmpOffset += sizeof(count);
    tmpPtr = RtPtrToPtr<size_t*>(memBuffer + tmpOffset);
    *tmpPtr = numPrefetchLocs;
    tmpOffset += sizeof(numPrefetchLocs);
    uint64_t *flagsPtr = RtPtrToPtr<uint64_t*>(memBuffer + tmpOffset);
    *flagsPtr = flags;
    tmpOffset += sizeof(flags);

    // Copy array ptrs
    DVdeviceptr* devPtrArr = RtPtrToPtr<DVdeviceptr *>(memBuffer + tmpOffset);
    for (size_t index = 0; index < count; index++) {
        devPtrArr[index] = RtPtrToPtr<DVdeviceptr>(ptrs[index]);
    }
    tmpOffset += count * sizeof(DVdeviceptr);

    // Copy array sizes
    size_t arrSize = count * sizeof(size_t);
    errno_t err = memcpy_s(memBuffer + tmpOffset, arrSize, sizes, arrSize);
    COND_PROC_RETURN_ERROR_MSG_INNER((err != EOK), RT_ERROR_SEC_HANDLE, DELETE_A(memBuffer),
        "memcpy_s arr failed, retCode=%#x", static_cast<uint32_t>(err));
    tmpOffset += arrSize;

    // copy array prefetchLocs
    drv_uvm_location* drvUvmLocArr = RtPtrToPtr<drv_uvm_location *>(memBuffer + tmpOffset);
    rtError_t ret = RT_ERROR_NONE;
    for (size_t index = 0; index < numPrefetchLocs; index++) {
        ret = UvmCallback::ConvertUvmLocationStruct(drvUvmLocArr[index], prefetchLocs[index]);
        COND_PROC_RETURN_ERROR_MSG_INNER((ret != RT_ERROR_NONE), RT_ERROR_INVALID_VALUE, DELETE_A(memBuffer),
            "ConvertUvmLocationStruct failed, retCode=%#x", static_cast<uint32_t>(ret));
    }
    tmpOffset += numPrefetchLocs * sizeof(drv_uvm_location);

    // copy array prefetchLocIdxs
    arrSize = numPrefetchLocs * sizeof(size_t);
    err = memcpy_s(memBuffer + tmpOffset, arrSize, prefetchLocIdxs, arrSize);
    COND_PROC_RETURN_ERROR_MSG_INNER((err != EOK), RT_ERROR_SEC_HANDLE, DELETE_A(memBuffer),
        "memcpy_s arr failed, retCode=%#x", static_cast<uint32_t>(err));

    // [CHR]TODO to adapt new LaunchHostFunc func, you will need to add a new para "true" at the end
    Api* const apiInstance = Runtime::Instance()->ApiImpl_();
    NULL_PTR_RETURN_MSG(apiInstance, RT_ERROR_INSTANCE_NULL);
    ret = apiInstance->LaunchHostFunc(stream, UvmCallback::PrefetchBatchCallbackWrapper, static_cast<void*>(memBuffer));
    ERROR_PROC_RETURN_MSG_INNER(ret, DELETE_A(memBuffer), "LaunchHostFunc fails with error code %#x",
        static_cast<uint32_t>(ret));
    return ret;
}

}  // namespace runtime
}  // namespace cce
