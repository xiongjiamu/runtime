/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "soc_info.h"
#include "platform_manager_v2.h"

#include <cstddef>
#include <cstdint>

namespace cce {
namespace runtime {
namespace {
constexpr const char* kVersionLabel = "version";
constexpr const char* kChipTypeKey = "Chip_type";
constexpr const char* kNpuArchKey = "NpuArch";
} // namespace

rtError_t GetChipTypeFromPlatform(const std::string& socName, rtChipType_t& chipType)
{
    std::string result;
    const int32_t ret = PlatformManagerV2::Instance().GetSocSpec(socName, kVersionLabel, kChipTypeKey, result);
    if (ret != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Get chip type from platform failed, socName=%s, ret=%d.", socName.c_str(), ret);
        return RT_ERROR_INVALID_VALUE;
    }

    try {
        size_t parsePos = 0U;
        const int64_t chipTypeValue = std::stoll(result, &parsePos, 10);
        if ((parsePos != result.size()) || (chipTypeValue < static_cast<int64_t>(CHIP_BEGIN)) ||
            (chipTypeValue >= static_cast<int64_t>(CHIP_END))) {
            RT_LOG(RT_LOG_ERROR, "Chip_type [%s] of socName=%s is invalid.", result.c_str(), socName.c_str());
            return RT_ERROR_INVALID_VALUE;
        }
        chipType = static_cast<rtChipType_t>(chipTypeValue);
    } catch (...) {
        RT_LOG(RT_LOG_ERROR, "Chip_type [%s] of socName=%s is invalid.", result.c_str(), socName.c_str());
        return RT_ERROR_INVALID_VALUE;
    }

    return RT_ERROR_NONE;
}

rtError_t GetChipTypeFromPlatform(const char_t* const socName, rtChipType_t& chipType)
{
    if (socName == nullptr) {
        RT_LOG(RT_LOG_ERROR, "socName is null.");
        return RT_ERROR_INVALID_VALUE;
    }
    return GetChipTypeFromPlatform(std::string(socName), chipType);
}

rtError_t GetNpuArchByName(const char_t* const socName, int32_t* hardwareNpuArch)
{
    if (socName == nullptr) {
        RT_LOG(RT_LOG_ERROR, "socName is null.");
        return RT_ERROR_INVALID_VALUE;
    }
    if (hardwareNpuArch == nullptr) {
        RT_LOG(RT_LOG_ERROR, "hardwareNpuArch is null.");
        return RT_ERROR_INVALID_VALUE;
    }
    std::string result = "";
    const int32_t ret =
        PlatformManagerV2::Instance().GetSocSpec(std::string(socName), kVersionLabel, kNpuArchKey, result);
    if (ret != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Get soc spec failed, ret = %u, please check.", ret);
        return RT_ERROR_INVALID_VALUE;
    }
    try {
        *hardwareNpuArch = std::stoi(result);
    } catch (...) {
        *hardwareNpuArch = MAX_INT32_NUM;
        RT_LOG(RT_LOG_ERROR, "NpuArch [%s] is inValid.", result.c_str());
        return RT_ERROR_INVALID_VALUE;
    }
    return RT_ERROR_NONE;
}

}
}
