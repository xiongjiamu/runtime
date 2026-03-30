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
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <thread>
#include "dev_info_manage.h"
#include "platform/platform_info.h"
#include "platform_manager_v2.h"
namespace cce {
namespace runtime {
namespace {
bool IsInitVerifyProbeEnabled()
{
    static const bool enabled = []() {
        const char *val = std::getenv("CANN_INIT_VERIFY_PROBE");
        if (val == nullptr) {
            return true;
        }
        return std::string(val) != "0";
    }();
    return enabled;
}

uint64_t NowUs()
{
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

std::atomic<uint64_t> g_soc_info_call_count{0U};
std::atomic<uint64_t> g_soc_info_cache_miss_count{0U};
std::atomic<uint64_t> g_soc_info_init_cost_us{0U};
std::atomic<uint64_t> g_soc_info_query_cost_us{0U};
}  // namespace

std::string GetSocVersionStrByType(const rtSocType_t socType)
{
    rtSocInfo_t socInfo = {SOC_END, CHIP_END, ARCH_END, nullptr};
    const rtError_t ret = DevInfoManage::Instance().GetSocInfo(socType, socInfo);
    if ((ret != RT_ERROR_NONE) || (socInfo.socName == nullptr)) {
        return std::string();
    }
    // socInfo.socName is registered as a constant string
    return std::string(socInfo.socName);
}

static rtError_t GetSocInfoFromRuntimeByName(const char_t * const socName, rtSocInfo_t &info)
{
    if ((strncmp(socName, "Ascend910_9391", strlen("Ascend910_9391")) == 0 ||
        strncmp(socName, "Ascend910_9381", strlen("Ascend910_9381")) == 0 ||
        strncmp(socName, "Ascend910_9392", strlen("Ascend910_9392")) == 0 ||
        strncmp(socName, "Ascend910_9382", strlen("Ascend910_9382")) == 0 ||
        strncmp(socName, "Ascend910_9372", strlen("Ascend910_9372")) == 0 ||
        strncmp(socName, "Ascend910_9362", strlen("Ascend910_9362")) == 0) &&
        (strlen(socName) == strlen("Ascend910_9391"))) {
        info.socName = "Ascend910_B4";
        info.archType = ARCH_C220;
        info.chipType = CHIP_910_B_93;
        info.socType = SOC_ASCEND910B4;
        return RT_ERROR_NONE;
    }
    return DevInfoManage::Instance().GetSocInfo(socName, info);
}

static rtError_t GetSocInfoFromRuntimeByChipArchType(rtChipType_t chipType, rtArchType_t archType, rtSocInfo_t& info)
{
    return DevInfoManage::Instance().GetSocInfo(chipType, archType, info);
}

rtError_t GetSocInfoByName(const char_t* const socName, rtSocInfo_t& info)
{
    static thread_local int32_t archTypeCache = -1;
    static thread_local int32_t chipTypeCache = -1;
    static thread_local std::string cachedSocName;

    int32_t archType = -1;
    int32_t chipType = -1;
    const bool probe_enabled = IsInitVerifyProbeEnabled();
    const uint64_t call_idx = probe_enabled ? (g_soc_info_call_count.fetch_add(1U, std::memory_order_relaxed) + 1U) : 0U;
    const uint64_t begin_us = probe_enabled ? NowUs() : 0U;
    if (cachedSocName != std::string(socName)) {
        if (probe_enabled) {
            (void)g_soc_info_cache_miss_count.fetch_add(1U, std::memory_order_relaxed);
        }
        const uint64_t init_begin_us = probe_enabled ? NowUs() : 0U;
        if (fe::PlatformInfoManager::Instance().InitializePlatformInfo() != 0U) {
            RT_LOG(RT_LOG_WARNING, "Unable to initialize platform info.");
            return GetSocInfoFromRuntimeByName(socName, info);
        }
        if (probe_enabled) {
            (void)g_soc_info_init_cost_us.fetch_add(NowUs() - init_begin_us, std::memory_order_relaxed);
        }
        const std::string socVersion(socName);
        fe::OptionalInfo optInfo;
        fe::PlatformInfo platInfo;
        const uint64_t query_begin_us = probe_enabled ? NowUs() : 0U;
        if (fe::PlatformInfoManager::Instance().GetPlatformInfo(socVersion, platInfo, optInfo) != 0U) {
            RT_LOG(RT_LOG_WARNING, "Unable to get platform info.");
            return GetSocInfoFromRuntimeByName(socName, info);
        }
        if (probe_enabled) {
            (void)g_soc_info_query_cost_us.fetch_add(NowUs() - query_begin_us, std::memory_order_relaxed);
        }
        archType = platInfo.soc_info.arch_type;
        chipType = platInfo.soc_info.chip_type;
        /* cache platform query result */
        archTypeCache = platInfo.soc_info.arch_type;
        chipTypeCache = platInfo.soc_info.chip_type;
        cachedSocName = socVersion;
    } else {
        archType = archTypeCache;
        chipType = chipTypeCache;
    }

    if (probe_enabled && ((call_idx % 100U) == 0U)) {
        const uint64_t total_us = NowUs() - begin_us;
        const uint64_t call_cnt = g_soc_info_call_count.load(std::memory_order_relaxed);
        const uint64_t miss_cnt = g_soc_info_cache_miss_count.load(std::memory_order_relaxed);
        const uint64_t avg_init_us = (miss_cnt == 0U) ? 0U :
            (g_soc_info_init_cost_us.load(std::memory_order_relaxed) / miss_cnt);
        const uint64_t avg_query_us = (miss_cnt == 0U) ? 0U :
            (g_soc_info_query_cost_us.load(std::memory_order_relaxed) / miss_cnt);
        const uint64_t tid = static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
        RT_LOG(RT_LOG_INFO,
               "[InitVerify][SocInfo] call_idx=%llu, call_cnt=%llu, miss_cnt=%llu, avg_init_us=%llu, "
               "avg_query_us=%llu, cur_call_us=%llu, tid_hash=%llu, soc=%s",
               static_cast<unsigned long long>(call_idx),
               static_cast<unsigned long long>(call_cnt),
               static_cast<unsigned long long>(miss_cnt),
               static_cast<unsigned long long>(avg_init_us),
               static_cast<unsigned long long>(avg_query_us),
               static_cast<unsigned long long>(total_us),
               static_cast<unsigned long long>(tid), socName);
    }

    RT_LOG(RT_LOG_DEBUG, "archType=%d, chipType=%d, socName=%s.", archType, chipType, socName);
    if (((archType >= ARCH_BEGIN) && (archType < ARCH_END)) && ((chipType >= CHIP_BEGIN) && (chipType < CHIP_END))) {
        return GetSocInfoFromRuntimeByChipArchType(
            static_cast<rtChipType_t>(chipType), static_cast<rtArchType_t>(archType), info);
    } else {
        return GetSocInfoFromRuntimeByName(socName, info);
    }
}

rtError_t GetNpuArchByName(const char_t* const socName, int32_t* hardwareNpuArch)
{
    std::string result = "";
    const std::string label = "version";
    const std::string key = "NpuArch";
    const int32_t ret = PlatformManagerV2::Instance().GetSocSpec(std::string(socName), label,
        key, result);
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