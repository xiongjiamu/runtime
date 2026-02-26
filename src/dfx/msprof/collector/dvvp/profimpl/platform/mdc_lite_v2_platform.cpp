/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mdc_lite_v2_platform.h"

namespace Dvvp {
namespace Collect {
namespace Platform {
constexpr char LITE_V2_PIPEUTILIZATION[] = "0x500,0x301,0x1,0x701,0x202,0x203,0x34,0x35";
constexpr char LITE_V2_PIPELINEEXECUTEUTILIZATION[] = "0x500,0x301,0x1,0x701,0x202,0x203,0x714";
constexpr char LITE_V2_MEMORY[] = "0x404,0x406,0x566,0x567,0x707,0x709";
constexpr char LITE_V2_MEMORYL0[] = "0x304,0x702,0x306,0x703,0x712,0x30a,0x308";
constexpr char LITE_V2_MEMORYUB[] = "0x3,0x5,0x70c,0x206,0x204,0x57b,0x57c";
constexpr char LITE_V2_AIRTHMETICUTILIZATION[] = "0x302,0x303";
constexpr char LITE_V2_RESOURCECONFLICTRATIO[] = "0x54f,0x551,0x552,0x561,0x563,0x564,0x557";
constexpr char LITE_V2_L2CACHEEVENT[] = "0x78,0x79,0x77,0x71,0x6a,0x6c,0x74,0x62";

PLATFORM_REGISTER(CHIP_MDC_LITE_V2, MdcLiteV2Platform);
MdcLiteV2Platform::MdcLiteV2Platform()
{
    supportedFeature_ = {
        // TASK
        PLATFORM_TASK_ASCENDCL,
        PLATFORM_TASK_AIC_METRICS,
        PLATFORM_TASK_GE_API,
        PLATFORM_TASK_HCCL,
        PLATFORM_TASK_L2_CACHE_REG,
        PLATFORM_TASK_MSPROFTX,
        PLATFORM_TASK_RUNTIME_API,
        PLATFORM_TASK_SWITCH,
        PLATFORM_TASK_TRACE,
        PLATFORM_TASK_TSFW,
        PLATFORM_TASK_TS_MEMCPY,
        PLATFORM_TASK_TS_KEYPOINT,
        PLATFORM_TASK_TRAINING_TRACE,
        PLATFORM_TASK_METRICS,
        PLATFORM_TASK_MEMORY,
        // PMU
        PLATFORM_TASK_AU_PMU,
        PLATFORM_TASK_PU_PMU,
        PLATFORM_TASK_PEU_PMU,
        PLATFORM_TASK_MEMORY_PMU,
        PLATFORM_TASK_MEMORYL0_PMU,
        PLATFORM_TASK_MEMORYUB_PMU,
        PLATFORM_TASK_RCR_PMU,
        // Device
        PLATFORM_SYS_DEVICE_NPU_MODULE_MEM,
        PLATFORM_SYS_DEVICE_DVPP_EX,
        PLATFORM_SYS_DEVICE_DDR,
        PLATFORM_SYS_DEVICE_HBM,
        PLATFORM_SYS_DEVICE_LLC,
        PLATFORM_STARS_QOS
    };
}

std::string MdcLiteV2Platform::GetPipeUtilizationMetrics()
{
    return LITE_V2_PIPEUTILIZATION;
}

std::string MdcLiteV2Platform::GetPipelineExecuteUtilizationMetrics()
{
    return LITE_V2_PIPELINEEXECUTEUTILIZATION;
}

std::string MdcLiteV2Platform::GetMemoryMetrics()
{
    return LITE_V2_MEMORY;
}

std::string MdcLiteV2Platform::GetMemoryL0Metrics()
{
    return LITE_V2_MEMORYL0;
}

std::string MdcLiteV2Platform::GetMemoryUBMetrics()
{
    return LITE_V2_MEMORYUB;
}

std::string MdcLiteV2Platform::GetArithmeticUtilizationMetrics()
{
    return LITE_V2_AIRTHMETICUTILIZATION;
}

std::string MdcLiteV2Platform::GetResourceConflictRatioMetrics()
{
    return LITE_V2_RESOURCECONFLICTRATIO;
}

std::string MdcLiteV2Platform::GetL2CacheEvents()
{
    return LITE_V2_L2CACHEEVENT;
}
}
}
}