/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "notify.hpp"
#include "device.hpp"
#include "runtime.hpp"
#include "api.hpp"

namespace cce {
namespace runtime {
rtError_t Notify::OpenIpcNotify(const char_t * const ipcNotifyName, uint32_t flag)
{
    COND_RETURN_ERROR_MSG_INNER(isIpcNotify_, RT_ERROR_NOTIFY_TYPE,
        "Open ipc notify failed, flag can not be true, name is %s.",
        (ipcNotifyName == nullptr) ? "(null)" : ipcNotifyName);

    Runtime* runtime = Runtime::Instance();
    NULL_PTR_RETURN_MSG(runtime, RT_ERROR_INSTANCE_NULL);
    Context * const curCtx = runtime->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    Device *dev = curCtx->Device_();
    if (driver_ == nullptr) {
        driver_ = dev->Driver_();
    }

    uint32_t curTsId = 0U;
    uint32_t curNotifyId = 0U;
    localDevId_ = dev->Id_();
    uint32_t isPod = 0U;

    IpcNotifyOpenPara openPara = {ipcNotifyName, flag, localDevId_, dev->DevGetTsId()};
    rtError_t error = driver_->OpenIpcNotify(openPara, &phyId_, &curNotifyId, &curTsId, &isPod, &adcDieId_);
    ERROR_RETURN_MSG_INNER(error, "Failed to OpenIpcNotify, retCode=%#x!", static_cast<uint32_t>(error));

    isIpcNotify_ = true;
    (void)ipcName_.assign(ipcNotifyName);
    notifyid_ = curNotifyId;
    tsId_ = curTsId;
    return error;
}
}
}
