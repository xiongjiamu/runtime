/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "base.hpp"
#include "stream.hpp"
#include "thread_local_container.hpp"
#include "dvpp_grp.hpp"
#include "inner_thread_local.hpp"
#include "api_c.h"
#include "api.hpp"
#include "uvm_callback.hpp"
#include "api_impl.hpp"

namespace cce {
namespace runtime {

rtError_t ApiImpl::MemManagedPrefetchAsync(const void* ptr, size_t size, rtMemManagedLocation location,
    uint32_t flags, Stream* const stream)
{
    COND_RETURN_WARN((&halMemManagedPrefetch == nullptr), RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetch does not exist.");
    PrefetchParams *params = new (std::nothrow) PrefetchParams;
    COND_RETURN_ERROR((params == nullptr), RT_ERROR_MEMORY_ALLOCATION,
        "New memory for params failed, mem size=%u", sizeof(PrefetchParams));

    rtError_t ret = UvmCallback::ConvertUvmLocationStruct(params->location, location);
    COND_PROC_RETURN_ERROR_MSG_INNER((ret != RT_ERROR_NONE), RT_ERROR_INVALID_VALUE, DELETE_O(params),
        "ConvertUvmLocationStruct failed, retCode=%#x", static_cast<uint32_t>(ret));

    params->ptr = reinterpret_cast<DVdeviceptr>(ptr);
    params->size = size;
    params->flags = flags;

    ret = LaunchHostFunc(stream, UvmCallback::PrefetchCallbackWrapper, static_cast<void *>(params));
    ERROR_PROC_RETURN_MSG_INNER(ret, DELETE_O(params), "LaunchHostFunc fails with error code %#x",
        static_cast<uint32_t>(ret));
    return ret;
}

// [CHR]TODO 批量预取接口的参数拷贝需要做重构,重新设计函数用于参数拷贝动作,一拷一解包,原型如下:
// UvmCallback::FillPara(uint8_t *memBuffer, size_t offset, size_t totalLen, xx_type input_data)
// UvmCallback::FillArrayPara(uint8_t *memBuffer, size_t offset, size_t totalLen, xx_type input_data)

rtError_t ApiImpl::MemManagedPrefetchBatchAsync(const void** ptrs, size_t* sizes, size_t count,
    rtMemManagedLocation* prefetchLocs, size_t* prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags,
    Stream* const stream)
{
    COND_RETURN_WARN(&halMemManagedPrefetchBatch == nullptr, RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetchBatch does not exist.");

    size_t bufferSize = sizeof(count) + sizeof(numPrefetchLocs) + sizeof(flags) + count * sizeof(DVdeviceptr) +
        count * sizeof(size_t) + numPrefetchLocs * sizeof(drv_uvm_location) + numPrefetchLocs * + sizeof(size_t);
    uint8_t *memBuffer = new (std::nothrow) uint8_t[bufferSize];
    COND_RETURN_ERROR((memBuffer == nullptr), RT_ERROR_MEMORY_ALLOCATION,
        "New memory for memBuffer failed, mem size=%u", bufferSize);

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
    drv_uvm_location* drvUvmLocArr = reinterpret_cast<drv_uvm_location *>(memBuffer + tmpOffset);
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

    ret = LaunchHostFunc(stream, UvmCallback::PrefetchBatchCallbackWrapper, static_cast<void*>(memBuffer));
    ERROR_PROC_RETURN_MSG_INNER(ret, DELETE_A(memBuffer), "LaunchHostFunc fails with error code %#x",
        static_cast<uint32_t>(ret));
    return ret;
}

}  // namespace runtime
}  // namespace cce
