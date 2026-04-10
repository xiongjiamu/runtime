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

#include <cinttypes>
#include <string>

#include "platform/platform_info.h"

namespace cce {
namespace runtime {

static uint32_t ReadIniUint32(fe::PlatFormInfos* platInfos, const char* fieldName)
{
    std::string strValue;
    if (!platInfos->GetPlatformRes("SoCInfo", fieldName, strValue)) {
        return 0U;
    }
    try {
        const uint64_t val64 = std::stoull(strValue);
        if (val64 > UINT32_MAX) {
            RT_LOG(RT_LOG_WARNING, "ini field[%s] value[%" PRIu64 "] exceeds uint32 max, keep default value.",
                fieldName, val64);
            return 0U;
        }
        return static_cast<uint32_t>(val64);
    } catch (...) {
        RT_LOG(RT_LOG_WARNING, "ini field[%s] value[%s] is invalid, keep default value.", fieldName,
            strValue.c_str());
    }
    return 0U;
}

static void InitStreamInfo(RtIniAttributes& iniAttrs, fe::PlatFormInfos* platInfos)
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

void ParseIniFile(const std::string& socVersion, RtIniAttributes& iniAttrs)
{
    if (socVersion.empty()) {
        RT_LOG(RT_LOG_WARNING, "socVersion is empty, skip ini parse.");
        return;
    }

    if (fe::PlatformInfoManager::Instance().InitializePlatformInfo() != 0U) {
        RT_LOG(RT_LOG_WARNING, "InitializePlatformInfo failed, skip ini parse.");
        return;
    }

    fe::OptionalInfos optInfos;
    fe::PlatFormInfos platInfos;
    if (fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos) != 0U) {
        RT_LOG(RT_LOG_WARNING, "GetPlatformInfos failed for socVersion[%s], skip ini parse.", socVersion.c_str());
        return;
    }

    InitStreamInfo(iniAttrs, &platInfos);
}

} // namespace runtime
} // namespace cce
