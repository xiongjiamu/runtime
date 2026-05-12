/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef INNER_INC_TSD_MESSAGE_BUILDER_H
#define INNER_INC_TSD_MESSAGE_BUILDER_H

#include <string>
#include "inc/client_manager.h"
#include "driver/ascend_hal.h"

namespace tsd {
struct TsdStartStatusInfo;

struct ProcessModeMessageBuildContext {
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

class TsdMessageBuilder {
public:
    static TSD_StatusT BuildOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                    const TsdStartStatusInfo &startInfo);

    static TSD_StatusT BuildQsOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                      const TsdStartStatusInfo &startInfo);

    static TSD_StatusT BuildCloseMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx);

    static TSD_StatusT BuildUpdateProfilingMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                               const uint32_t flag);

    static TSD_StatusT BuildCapabilityMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                          const int32_t type);

    static TSD_StatusT BuildSubProcOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                           const ProcOpenArgs *procArgs);

    static void SetCapabilityMsgType(HDCMessage &msg, const int32_t type);

    static bool SetSubProcParams(HDCMessage &msg, const ProcOpenArgs *procArgs);

private:
    static void FillDeviceIds(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx);

    static void FillLogLevels(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx);

    static TSD_StatusT FillProcessPid(HDCMessage &msg, const process_sign &procSign);

    static TSD_StatusT FillProcessSign(HDCMessage &msg, const process_sign &procSign);
};
}  // namespace tsd

#endif  // INNER_INC_TSD_MESSAGE_BUILDER_H
