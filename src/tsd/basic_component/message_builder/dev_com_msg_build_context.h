/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef INNER_INC_DEV_COM_MSG_BUILD_CONTEXT_H
#define INNER_INC_DEV_COM_MSG_BUILD_CONTEXT_H

#include <string>

#include "inc/client_manager.h"
#include "driver/ascend_hal.h"

namespace tsd {
struct DevComMsgBuildContext {
    uint32_t logicDeviceId = 0U;
    uint32_t rankSize = 0U;
    uint32_t deviceMode = 0U;
    uint32_t tsdClientCapabilityLevel = 0U;
    uint64_t schedPolicy = 0UL;
    ProfilingMode profilingMode = ProfilingMode::PROFILING_CLOSE;
    SchedMode aicpuSchedMode = AICPU_SCHED_MODE_INTERRUPT;
    process_sign procSign = {};
    std::string logLevel;
    std::string ccecpuLogLevel;
    std::string aicpuLogLevel;
    std::string qsInitGrpName;
    std::string ascendInstallPath;
    std::string ascendAicpuPath;
    bool isStartedHccp = false;
    uint32_t packageCheckCode = 0U;
    uint32_t extendPackageCheckCode = 0U;
    uint32_t ascendcppPackageCheckCode = 0U;
};
}  // namespace tsd

#endif  // INNER_INC_DEV_COM_MSG_BUILD_CONTEXT_H