/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_CONFIG_INI_PARSE_UTILS_H
#define CCE_RUNTIME_CONFIG_INI_PARSE_UTILS_H

#include "dev_info.h"
#include "platform/platform_info.h"
#include "soc_info.h"

namespace cce {
namespace runtime {

inline uint32_t ReadIniUint32(fe::PlatFormInfos *platInfos, const char *fieldName)
{
    std::string strValue;
    uint32_t val = 0U;
    (void)platInfos->GetPlatformRes("SoCInfo", fieldName, strValue);
    try {
        const int intVal = std::stoi(strValue);
        if (intVal < 0) {
            RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%d] is negative, ignore.", fieldName, intVal);
            return 0U;
        }
        val = static_cast<uint32_t>(intVal);
    } catch (...) {
        RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%s] is invalid.", fieldName, strValue.c_str());
    }
    return val;
}

inline void InitStreamInfo(RtIniAttributes &iniAttrs, fe::PlatFormInfos *platInfos)
{
    const uint32_t normalNum = ReadIniUint32(platInfos, "normal_stream_num");
    const uint32_t normalDepth = ReadIniUint32(platInfos, "normal_stream_depth");
    const uint32_t hugeNum = ReadIniUint32(platInfos, "huge_stream_num");
    const uint32_t hugeDepth = ReadIniUint32(platInfos, "huge_stream_depth");

    if (normalNum != 0U) {
        iniAttrs.normalStreamNum = normalNum;
    }
    if (normalDepth != 0U) {
        iniAttrs.normalStreamDepth = normalDepth;
    }
    if (hugeNum != 0U) {
        iniAttrs.hugeStreamNum = hugeNum;
    }
    if (hugeDepth != 0U) {
        iniAttrs.hugeStreamDepth = hugeDepth;
    }

    RT_LOG(RT_LOG_INFO, "iniAttrs: normalStreamNum=%u, normalStreamDepth=%u, hugeStreamNum=%u, hugeStreamDepth=%u.",
        iniAttrs.normalStreamNum, iniAttrs.normalStreamDepth, iniAttrs.hugeStreamNum, iniAttrs.hugeStreamDepth);
}

inline void ParseIniFile(rtSocType_t socType, RtIniAttributes &iniAttrs)
{
    const std::string socVersion = GetSocVersionStrByType(socType);
    if (socVersion.empty()) {
        RT_LOG(RT_LOG_WARNING, "Get socversion failed.");
        return;
    }

    if (fe::PlatformInfoManager::Instance().InitializePlatformInfo() != 0U) {
        RT_LOG(RT_LOG_WARNING, "init failed.");
        return;
    }

    fe::OptionalInfos optInfos;
    fe::PlatFormInfos platInfos;
    if (fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos) != 0U) {
        RT_LOG(RT_LOG_WARNING, "Get infos failed.");
        return;
    }

    InitStreamInfo(iniAttrs, &platInfos);
}

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_CONFIG_INI_PARSE_UTILS_H
