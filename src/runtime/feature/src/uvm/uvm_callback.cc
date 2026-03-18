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
#include "api_impl.hpp"
#include "error_message_manage.hpp"
#include "inner_thread_local.hpp"

namespace cce {
namespace runtime {

void UvmCallback::MemcpyAsyncCallback(void *userData)
{
    RT_LOG(RT_LOG_DEBUG, "MemcpyAsync start callback.");
    NULL_PTR_RETURN_DIRECTLY(userData);
    auto* params = static_cast<rtMemcpyCallbackParam*>(userData);
    rtMemcpyKind_t kindCov = static_cast<rtMemcpyKind_t>(params->kind);

    Stream * const stm = params->stm;
    Device* device = stm->Device_();
    Driver* driver = device->Driver_();

    if (device->IsSPM(params->dst)) {
        kindCov = (driver->GetRunMode() == static_cast<uint32_t>(RT_RUN_MODE_ONLINE)) ?
            RT_MEMCPY_HOST_TO_DEVICE : RT_MEMCPY_DEVICE_TO_DEVICE;
    }
    
    rtError_t error = driver->MemCopySync(params->dst, params->destMax, params->src, params->cnt, kindCov);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Memcopy sync failed with code %u %p %u %p %u %u %u", static_cast<uint32_t>(error), 
            params->dst, params->destMax, params->src, params->cnt, static_cast<uint32_t>(kindCov), params->checkKind);
    }
    delete params;
}

bool UvmCallback::IsUvmMem(const void * const ptr, const uint64_t cnt)
{
    rtMemLocationType locationStart;
    rtMemLocationType realLocationStart;
    rtError_t ret = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER)->PtrGetRealLocation(ptr, locationStart, realLocationStart);
    if (ret != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to get mem start location, ret = %u.", static_cast<uint32_t>(ret));
        return false;
    }

    rtMemLocationType locationEnd;
    rtMemLocationType realLocationEnd;
    ret = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER)->PtrGetRealLocation(
        static_cast<const void *>((static_cast<const char_t*>(ptr)) + cnt), locationEnd, realLocationEnd);
    if (ret != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to get mem end location, ret = %u.", static_cast<uint32_t>(ret));
        return false;
    }

    if ((locationStart == RT_MEMORY_LOC_UVM_MANAGED) && (locationEnd == RT_MEMORY_LOC_UVM_MANAGED)) {
        return true;
    }

    return false;
}

void UvmCallback::CreateMemcpyCallbackParam(const MemcpyParaConfig& config, rtMemcpyCallbackParam* memcpyCallbackParam)
{
    memcpyCallbackParam->dst = config.dst;
    memcpyCallbackParam->destMax = config.destMax;
    memcpyCallbackParam->src = config.src;
    memcpyCallbackParam->cnt = config.cnt;
    memcpyCallbackParam->kind = config.kind;
    memcpyCallbackParam->checkKind = config.checkKind;
    memcpyCallbackParam->stm = config.curStm;
}

}
}