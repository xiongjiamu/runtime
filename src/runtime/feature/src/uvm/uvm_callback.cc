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
#include "inner_thread_local.hpp"

namespace cce {
namespace runtime {

rtError_t UvmCallback::MemCopySyncStatic(void * const dst, const uint64_t destMax, const void * const src, const uint64_t cnt,
    const rtMemcpyKind_t kind, Stream * const stm, const uint32_t checkKind)
{
    RT_LOG(RT_LOG_DEBUG, "memcpy sync, cnt=%" PRIu64 ", kind=%d.", cnt, kind);
    NULL_STREAM_PTR_RETURN_MSG(stm);
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = stm->Context_();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device* device = stm->Device_();
    NULL_PTR_RETURN_MSG_OUTER(device, RT_ERROR_INVALID_VALUE);
    const rtError_t error = device->GetDeviceStatus();
    COND_PROC((error == RT_ERROR_DEVICE_TASK_ABORT), return error);

    COND_RETURN_ERROR(!(curCtx->IsCaptureModeSupport()), RT_ERROR_STREAM_CAPTURE_MODE_NOT_SUPPORT,
        "The current capture mode:threadCaptureMode=%d, exchangeCaptureMode=%d, contextCaptureMode=%d",
        InnerThreadLocalContainer::GetThreadCaptureMode(),
        InnerThreadLocalContainer::GetThreadExchangeCaptureMode(), curCtx->GetContextCaptureMode());

    Driver* driver = device->Driver_();
    NULL_PTR_RETURN_MSG_OUTER(driver, RT_ERROR_INVALID_VALUE);
    rtMemcpyKind_t curKind = kind;
    if (device->IsSPM(dst)) {
        curKind = (driver->GetRunMode() == static_cast<uint32_t>(RT_RUN_MODE_ONLINE)) ?
            RT_MEMCPY_HOST_TO_DEVICE : RT_MEMCPY_DEVICE_TO_DEVICE;
    }

    const rtChipType_t chipType = Runtime::Instance()->GetChipType();
    if (((checkKind == WITHOUT_CHECK_KIND) || (checkKind == NOT_CHECK_KIND_BUT_CHECK_PINNED)) &&
        IS_SUPPORT_CHIP_FEATURE(chipType, RtOptionalFeatureType::RT_FEATURE_MEM_MBUF_COPY)) {
            /* on cloudv2, mbuff memcpy */
            return driver->MemCopySync(dst, destMax, src, cnt, curKind, true, device->Id_());
    }
    return driver->MemCopySync(dst, destMax, src, cnt, curKind);
}

void UvmCallback::MemcpyAsyncCallback(void *userData)
{
    RT_LOG(RT_LOG_DEBUG, "MemcpyAsync start callback.");
    if (userData == nullptr) {
        RT_LOG(RT_LOG_ERROR, "UserData nullptr.");
        return;
    }
    auto* params = static_cast<rtMemcpyCallbackParam*>(userData);
    rtMemcpyKind_t kindCov = static_cast<rtMemcpyKind_t>(params->kind);
    rtError_t error = MemCopySyncStatic(params->dst, params->destMax, params->src, params->cnt, kindCov, params->stm);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Memcopy sync failed with code %u %p %u %p %u %u %u", static_cast<uint32_t>(error), 
            params->dst, params->destMax, params->src, params->cnt, static_cast<uint32_t>(kindCov), params->checkKind);
    }
    return;
}

}
}