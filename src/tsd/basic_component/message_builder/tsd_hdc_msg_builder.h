/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef INNER_INC_TSD_HDC_MSG_BUILDER_H
#define INNER_INC_TSD_HDC_MSG_BUILDER_H

#include "basic_component/message_builder/dev_com_msg_build_context.h"

namespace tsd {
struct TsdStartStatusInfo;

class TsdHdcMsgBuilder {
public:
    static TSD_StatusT BuildOpenMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx,
                                    const TsdStartStatusInfo &startInfo);

    static TSD_StatusT BuildQsOpenMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx,
                                      const TsdStartStatusInfo &startInfo);

    static TSD_StatusT BuildCloseMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx);

    static TSD_StatusT BuildUpdateProfilingMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx,
                                               const uint32_t flag);

    static TSD_StatusT BuildCapabilityMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx,
                                          const int32_t type);

    static TSD_StatusT BuildSubProcOpenMsg(HDCMessage &msg, const DevComMsgBuildContext &ctx,
                                           const ProcOpenArgs *procArgs);

    static void SetCapabilityMsgType(HDCMessage &msg, const int32_t type);

    static bool SetSubProcParams(HDCMessage &msg, const ProcOpenArgs *procArgs);

private:
    static void FillDeviceIds(HDCMessage &msg, const DevComMsgBuildContext &ctx);

    static void FillLogLevels(HDCMessage &msg, const DevComMsgBuildContext &ctx);

    static TSD_StatusT FillProcessPid(HDCMessage &msg, const process_sign &procSign);

    static TSD_StatusT FillProcessSign(HDCMessage &msg, const process_sign &procSign);
};
}  // namespace tsd

#endif  // INNER_INC_TSD_HDC_MSG_BUILDER_H