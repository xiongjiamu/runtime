/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "uvm_callback.hpp"
#include "error_message_manage.hpp"

namespace cce {
namespace runtime {

drv_uvm_location_type UvmCallback::ConvertUvmLocTypeToDrvUvmLocType(rtMemManagedLocationType const uvmLocType)
{
    switch (uvmLocType) {
        case rtMemLocationTypeHost:
            return DRV_UVM_LOCATION_TYPE_HOST;
        case rtMemLocationTypeDevice:
            return DRV_UVM_LOCATION_TYPE_DEVICE;
        case rtMemLocationTypeHostNuma:
            return DRV_UVM_LOCATION_TYPE_HOST_NUMA;
        case rtMemLocationTypeHostNumaCurrent:
            return DRV_UVM_LOCATION_TYPE_HOST_NUMA;
        default:
            return DRV_UVM_LOCATION_TYPE_INVALID;
    }
}

rtError_t UvmCallback::ConvertUvmLocationStruct(drv_uvm_location& drvUvmLoc, rtMemManagedLocation& memManagedLoc)
{
    drv_uvm_location_type tmpDrvUvmLocType = ConvertUvmLocTypeToDrvUvmLocType(memManagedLoc.type);
    if (tmpDrvUvmLocType == DRV_UVM_LOCATION_TYPE_INVALID) {
        return RT_ERROR_DRV_QUEUE_EMPTY; //[CHR]todo: 错误码用来填坑用的,后面估计要替换
    }

    rtMemManagedLocationType memManagedLocType = memManagedLoc.type;
    int32_t drvUvmLocId = memManagedLoc.id;
    if (memManagedLocType == rtMemLocationTypeHostNumaCurrent) {
        int32_t currentNumaNode = 0;
        rtError_t ret = GetCurrentThreadNumaNode(currentNumaNode);
        COND_RETURN_ERROR((ret != RT_ERROR_NONE), RT_ERROR_INVALID_VALUE, "GetCurrentThreadNumaNode failed");
        drvUvmLocId = currentNumaNode;
    }

    // numa类型的location中的id,外层的n对应drv层的n+1,需要加1传给drv层
    // [CHR]TODO 这个地方单独写一个函数，万一有改动，从函数名字也能看出来用意
    if (tmpDrvUvmLocType == DRV_UVM_LOCATION_TYPE_HOST_NUMA) {
        drvUvmLocId++;
    }

    drvUvmLoc.type = tmpDrvUvmLocType;
    drvUvmLoc.id = drvUvmLocId;
    return RT_ERROR_NONE;
}

rtError_t UvmCallback::CheckHalMemPrefetchAbility(void)
{
    COND_RETURN_WARN((&halMemManagedPrefetch == nullptr), RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetch does not exist.");
    return RT_ERROR_NONE;
}

rtError_t UvmCallback::CheckHalMemBatchPrefetchAbility(void)
{
    COND_RETURN_WARN((&halMemManagedPrefetchBatch == nullptr), RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halMemManagedPrefetchBatch does not exist.");
    return RT_ERROR_NONE;
}

void UvmCallback::PrefetchCallbackWrapper(void *userData)
{
    RT_LOG(RT_LOG_DEBUG, "enter PrefetchCallbackWrapper");
    NULL_PTR_RETURN_DIRECTLY(userData);

    PrefetchParams* params = static_cast<PrefetchParams*>(userData);

    if (params->ptr == 0) {
        RT_LOG(RT_LOG_ERROR, "Device pointer cannot be 0");
        DELETE_O(params);
        return;
    }

    // [CHR]todo: 如何校验 size and location
    if (params->location.type > DRV_UVM_LOCATION_TYPE_HOST_NUMA) {
        RT_LOG(RT_LOG_ERROR, "Invalid memory side");
        DELETE_O(params);
        return;
    }

    // halMemManagedPrefetch existance has been checked before sending hostFunc task.
    drvError_t drvRet = halMemManagedPrefetch(params->ptr, params->size, params->location, params->flags);
    if (drvRet != RT_ERROR_NONE) {
        DRV_ERROR_PROCESS(drvRet, "[drv api] halMemManagedPrefetch failed: size=%d, loc_type=%u, loc_id=%d, flags=%u,"
            "drvRetCode=%d!", params->size, static_cast<uint32_t>(params->location.type), params->location.id,
            params->flags, static_cast<int32_t>(drvRet));
        DELETE_O(params);
    }
    return;
}

void UvmCallback::PrefetchBatchCallbackWrapper(void *userData)
{
    // [CHR]todo:待补充
    NULL_PTR_RETURN_DIRECTLY(userData);
    uint8_t* memBuffer = static_cast<uint8_t*>(userData);
    size_t tmpOffset = 0;
    size_t count = *(RtPtrToPtr<size_t*>(userData));
    tmpOffset += sizeof(count);
    size_t numPrefetchLocs = *(RtPtrToPtr<size_t*>(memBuffer + tmpOffset));
    tmpOffset += sizeof(numPrefetchLocs);
    uint64_t flags = *(RtPtrToPtr<uint64_t*>(memBuffer + tmpOffset));
    tmpOffset += sizeof(flags);
    // Extract devPtrs
    DVdeviceptr* devPtrs = RtPtrToPtr<DVdeviceptr*>(memBuffer + tmpOffset);
    tmpOffset += count * sizeof(DVdeviceptr);
    // Extract size
    size_t* size = RtPtrToPtr<size_t*>(memBuffer + tmpOffset);
    tmpOffset += count * sizeof(size_t*);
    // Extract prefetchLocs
    drv_uvm_location* prefetchLocs = RtPtrToPtr<drv_uvm_location*>(memBuffer + tmpOffset);
    tmpOffset += numPrefetchLocs * sizeof(drv_uvm_location*);
    // Extract prefetchLocIdxs
    size_t* prefetchLocIdxs = RtPtrToPtr<size_t*>(memBuffer + tmpOffset);

    // halMemManagedPrefetchBatch existance has been checked before sending hostFunc task.
    drvError_t result = halMemManagedPrefetchBatch(devPtrs, size, count, prefetchLocs, prefetchLocIdxs, numPrefetchLocs,
        flags);
    // [CHR]TODO 这里错误处理参考 npu_driver_res.cc里面DRV_ERROR_PROCESS的使用逻辑修改
    if (result != RT_ERROR_NONE) {
        DRV_ERROR_PROCESS(drvRet, "[drv api] halMemManagedPrefetchBatch failed: count=%d, numPrefetchLocs=%u, flags=%u,"
            "drvRetCode=%d!", count, numPrefetchLocs, flags, static_cast<int32_t>(drvRet));
        DELETE_O(params);
        RT_LOG(RT_LOG_ERROR, "halMemManagedPrefetchBatch error with code %u", static_cast<uint32_t>(result));
        DELETE_A(memBuffer);
    }
    return;
}

rtError_t UvmCallback::GetCurrentThreadNumaNode(int32_t &currentNumaNode) // [CHR] TODO 引用 int32_t &currentNumaNode
{
    // CHR 日志级别确认
    COND_RETURN_WARN(&halGetCurrentThreadNumaNode == nullptr, RT_ERROR_DRV_NOT_SUPPORT,
        "[drv api] halGetCurrentThreadNumaNode does not exist.");
    int32_t numaNode = static_cast<int32_t>(halGetCurrentThreadNumaNode());
    if (numaNode == -1) {
        return RT_ERROR_DRV_QUEUE_EMPTY; //[CHR]todo: 错误码用来填坑用的,后面估计要替换
    }
    currentNumaNode = numaNode;
    // [CHR]TODO 和HDK确认这里是否需要确认numaNode符合numa规格
    return RT_ERROR_NONE;
}

}
}
