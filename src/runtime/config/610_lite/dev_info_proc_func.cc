/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "dev_info.h"
#include "dev_info_manage.h"
#include "soc_info.h"
#include "config/platform_res_fe_impl.h"
namespace {
constexpr int32_t MAX_REPORT_TIMEOUT_CNT_MDC = 1;
constexpr uint32_t BASE_AICPU_STREAM_ID = 1024U;
}  // namespace

namespace cce {
namespace runtime {
static void MacroInit610Lite(rtSocType_t socType, RtMacroValue &value)
{
    value.stubEventCount = 512U;
    value.maxAllocStreamNum = 112U;
    value.maxPersistTaskNum = 32760U;
    value.maxTaskNumPerStream = 1024U;
    value.maxSupportTaskNum = 2000000U;
    value.maxReportTimeoutCnt = MAX_REPORT_TIMEOUT_CNT_MDC;
    value.maxTaskNumPerHugeStream = 8192U;
    value.maxAllocHugeStreamNum = 16U;
    value.baseAicpuStreamId = BASE_AICPU_STREAM_ID;
    value.maxPhysicalStreamNum = value.maxAllocStreamNum;
    return;
}

static DevDynInfoProcFunc CHIP_610LITE_PROC_FUNC = {
    .macroInitFunc = &MacroInit610Lite,
    .initPlatformInfoFunc = &InitPlatformInfoFeImpl,
    .loadPlatformInfosFunc = &LoadPlatformInfosFeImpl,
    .getPlatformResFunc = &GetPlatformResFeImpl,
};

REGISTER_DEV_INFO_PROC_FUNC(CHIP_610LITE, CHIP_610LITE_PROC_FUNC);
}
}

static DevDynInfoProcFunc CHIP_610LITE_PROC_FUNC = {
    .macroInitFunc = &MacroInit610Lite,
    .initPlatformInfoFunc = nullptr,
    .getPlatformResFunc = nullptr,
};

REGISTER_DEV_INFO_PROC_FUNC(CHIP_610LITE, CHIP_610LITE_PROC_FUNC);
}
}