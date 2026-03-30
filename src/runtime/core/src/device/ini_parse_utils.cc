/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ini_parse_utils.h"

#include <string>

#include "platform/platform_info.h"
#include "soc_info.h"

namespace cce {
namespace runtime {

uint32_t ReadIniUint32(fe::PlatFormInfos* platInfos, const char* fieldName)
{
    std::string strValue;
    uint32_t val = 0U;
    (void)platInfos->GetPlatformRes("SoCInfo", fieldName, strValue);
    try {
        const unsigned long ulVal = std::stoul(strValue);
        if (ulVal > UINT32_MAX) {
            RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%lu] exceeds uint32 max, ignore.", fieldName, ulVal);
            return 0U;
        }
        val = static_cast<uint32_t>(ulVal);
    } catch (...) {
        RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%s] is invalid.", fieldName, strValue.c_str());
    }
    return val;
}

void InitStreamInfo(RtIniAttributes& iniAttrs, fe::PlatFormInfos* platInfos)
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

    RT_LOG(
        RT_LOG_INFO, "iniAttrs: normalStreamNum=%u, normalStreamDepth=%u, hugeStreamNum=%u, hugeStreamDepth=%u.",
        iniAttrs.normalStreamNum, iniAttrs.normalStreamDepth, iniAttrs.hugeStreamNum, iniAttrs.hugeStreamDepth);
}

void ParseIniFile(rtSocType_t socType, RtIniAttributes& iniAttrs)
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

} // namespace runtime
} // namespace cce
