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
#include "api.hpp"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "errcode_manage.hpp"
#include "error_code.h"
#include "runtime.hpp"
#include "thread_local_container.hpp"
#include "heterogenous.h"
#include "soc_info.h"
#include "dev_info_manage.h"

using namespace cce::runtime;

namespace {
const std::string GetSocVersionStr(const int32_t isHeterogenous)
{
    if ((isHeterogenous == 0) && (halGetSocVersion != nullptr)) {
        char_t socVersion[SOC_VERSION_LEN] = {0};
        uint32_t deviceCnt = 1U;
        drvError_t drvRet = drvGetDevNum(&deviceCnt);
        RT_LOG(RT_LOG_DEBUG, "[drv api] drvGetDevNum=%u ret=%#x", deviceCnt, drvRet);
        for (uint32_t i = 0U; i < deviceCnt; i++) {
            drvRet = halGetSocVersion(i, socVersion, SOC_VERSION_LEN);
            RT_LOG(RT_LOG_DEBUG, "[drv api] halGetSocVersion device_id=%u drv ret=%#x", i, drvRet);
            std::string socVer(socVersion);
            if ((drvRet == DRV_ERROR_NONE) && (!socVer.empty())) {
                return socVer;
            }
        }
    }

    const Runtime * const rtInstance = Runtime::Instance();
    return (isHeterogenous == 1) ? GlobalContainer::GetSocVersion() : rtInstance->GetSocVersion();
}
}

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

VISIBILITY_DEFAULT
rtError_t rtGetSocVersion(char_t *ver, const uint32_t maxLen)
{
    errno_t rc;
    const Runtime * const rtInstance = Runtime::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(rtInstance);
    PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(ver, RT_ERROR_INVALID_VALUE);
    COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM(maxLen == 0U, RT_ERROR_INVALID_VALUE, maxLen, "not equal to 0");

    const int32_t isHetero = RtGetHeterogenous();
    // if helper condition, recheck ge option
    const std::string socName = GetSocVersionStr(isHetero);
    if (socName.empty()) {
        rc = memcpy_s(ver, static_cast<size_t>(maxLen), "UnknowSocType", sizeof("UnknowSocType"));
        // 4.内部错误修改为外部错误-memcpy_s 已修改：修改打屏信息，外部错误，memcpy_s
        COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER((rc != EOK), RT_ERROR_SEC_HANDLE,
            ErrorCode::EE1020, "rtGetSocVersion", "memcpy_s", std::to_string(rc), strerror(rc),
            "src=%p, dest=%p, dest_max=%zu, count=%zu.", "UnknowSocType", ver,
            static_cast<size_t>(maxLen), sizeof("UnknowSocType"));
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_INSTANCE_VERSION);
    }

    RT_LOG(RT_LOG_DEBUG, "soc version: %s", socName.c_str());
    rc = memcpy_s(ver, static_cast<size_t>(maxLen), socName.c_str(), socName.length() + 1U);
    // 4.内部错误修改为外部错误-memcpy_s 已修改：修改打屏信息，外部错误，memcpy_s
    COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER((rc != EOK), RT_ERROR_SEC_HANDLE,
        ErrorCode::EE1020, "rtGetSocVersion", "memcpy_s", std::to_string(rc), strerror(rc),
        "src=%p, dest=%p, dest_max=%zu, count=%zu.", socName.c_str(), ver,
        static_cast<size_t>(maxLen), socName.length() + 1U);
    RT_LOG(RT_LOG_INFO, "soc version is %s", ver);
    return ACL_RT_SUCCESS;
}

VISIBILITY_DEFAULT
rtError_t rtSetSocVersion(const char_t *ver)
{
    PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(ver, RT_ERROR_INVALID_VALUE);
    rtSocInfo_t socInfo = {CHIP_END, nullptr};
    const rtError_t ret = GetSocInfoFromRuntimeByName(ver, socInfo);
    if (ret != RT_ERROR_NONE) {
        // 12.整改EE1001 待评审
        // 改成EE1011？
        // reason怎么写？
        // RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1011, "rtSetSocVersion", ver, "ver", "");
        RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "SoC version [%s] is invalid.", ver);
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_INVALID_VALUE);
    }
    if (!GlobalContainer::GetHardwareSocVersion().empty() &&
        (strcmp(GlobalContainer::GetHardwareSocVersion().c_str(), socInfo.socName)) != 0) {
        // 12.整改EE1001 待评审
        // 还是ver参数无效？用EE1003？期望值就是real soc version？
        RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "The device has been set to real soc version %s, "
            "and a different soc version %s cannot be set."
            "The currently input SoC version (%s) does not match the NPU type.",
            GlobalContainer::GetHardwareSocVersion().c_str(), socInfo.socName, ver);
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_INVALID_VALUE);
    }
    GlobalContainer::SetRtChipType(socInfo.chipType);
    const std::string inputSocVersion = std::string(ver);
    GlobalContainer::SetUserSocVersion(inputSocVersion);
    GlobalContainer::SetSocVersion(inputSocVersion);
    const auto rtInstance = Runtime::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(rtInstance);
    rtInstance->SetIsUserSetSocVersion(true);
    rtInstance->UpdateDevProperties(socInfo.chipType, inputSocVersion);
    RT_LOG(RT_LOG_INFO, "soc version is %s, type=%d", ver, socInfo.chipType);
    return ACL_RT_SUCCESS;
}

#ifdef __cplusplus
}
#endif // __cplusplus
