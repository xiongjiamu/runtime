/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api.hpp"
#include "api_c.h"
#include "rt_external_device.h"
using namespace cce::runtime;

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus
VISIBILITY_DEFAULT
rtError_t rtGetXpuDevCount(const rtXpuDevType devType, uint32_t *devCount)
{
    Api* const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);

    const rtError_t error = apiInstance->GetXpuDevCount(devType, devCount);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtSetXpuDevice(rtXpuDevType devType, const uint32_t devId)
{
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    MsprofRegisterCallback(RUNTIME, &rtXpuProfilingCommandHandle);
    const rtError_t error = apiInstance->SetXpuDevice(devType, devId);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtResetXpuDevice(rtXpuDevType devType, const uint32_t devId)
{
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    const rtError_t error = apiInstance->ResetXpuDevice(devType, devId);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtProfSetXpuProSwitch(void *data, uint32_t len)
{
    RT_LOG(RT_LOG_DEBUG, "len:%u.", len);
    PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(data, RT_ERROR_INVALID_VALUE);
 
    if (len != sizeof(rtProfCommandHandle_t)) {
        RT_LOG_OUTER_MSG_INVALID_PARAM(len, sizeof(rtProfCommandHandle_t));
        REPORT_FUNC_ERROR_REASON(RT_ERROR_INVALID_VALUE);
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_INVALID_VALUE);
    }

    rtProfCommandHandle_t * const profilerConfig = static_cast<rtProfCommandHandle_t *>(data);
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    if (profilerConfig->type == PROF_COMMANDHANDLE_TYPE_START) {
        const rtError_t error = apiInstance->ProfilerXpuStart();
        ERROR_RETURN_WITH_EXT_ERRCODE(error);
    } else if (profilerConfig->type == PROF_COMMANDHANDLE_TYPE_STOP) {
        const rtError_t error = apiInstance->ProfilerXpuStop();
        ERROR_RETURN_WITH_EXT_ERRCODE(error);
    } else {
        RT_LOG(RT_LOG_INFO, "runtime does not support type:%u", profilerConfig->type);
    }

    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtXpuProfilingCommandHandle(uint32_t type, void *data, uint32_t len)
{
    if (type == PROF_CTRL_SWITCH) {
        RT_LOG(RT_LOG_INFO, "Profiling type: %u", type);
        return rtProfSetXpuProSwitch(data, len);
    } else {
        RT_LOG(RT_LOG_WARNING, "Not support the type: %u", type);
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_FEATURE_NOT_SUPPORT);
    }
}

#ifdef __cplusplus
}
#endif // __cplusplus
