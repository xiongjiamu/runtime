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

    if (isPod == 0U) {
        isPod_ = false;
        int64_t val;
        error = driver_->GetDevInfo(localDevId_, MODULE_TYPE_SYSTEM, INFO_TYPE_SERVER_ID, &val);
        if (error != RT_ERROR_NONE) {
            val = RT_NOTIFY_INVALID_SRV_ID;
        }
        srvId_ = static_cast<uint32_t>(val);
        if (NpuDriver::CheckIsSupportFeature(localDevId_, FEATURE_DMS_QUERY_CHIP_DIE_ID)) {
            RT_LOG(RT_LOG_INFO, "name=%s phyId=%u", ipcNotifyName, phyId_);
            return RT_ERROR_NONE;
        }
        error = driver_->GetDeviceIndexByPhyId(phyId_, &deviceId_);
        ERROR_RETURN_MSG_INNER(error, "Failed to get devId, retCode=%#x, PhyId=%u",
            static_cast<uint32_t>(error), phyId_);
        RT_LOG(RT_LOG_INFO, "name=%s, phyId=%u, deviceId=%u, srvId=%u", ipcNotifyName, phyId_, deviceId_, srvId_);
    } else {
        error = driver_->ParseSDID(phyId_, &srvId_, &chipId_, &dieId_, &deviceId_);
        ERROR_RETURN_MSG_INNER(error, "phyId=%u", phyId_);
        RT_LOG(RT_LOG_INFO, "sdid=%#x, srvId=%u, chipId=%u, dieId=%u, adcDieId=%u, deviceId=%u",
            phyId_, srvId_, chipId_, dieId_, adcDieId_, deviceId_);
        isPod_ = true;
    }
    COND_RETURN_ERROR(((isPod_ == true) && (srvId_ > RT_NOTIFY_MAX_SRV_ID)), RT_ERROR_INVALID_VALUE,
        "phyId_=%#x, srvId=%u, chipId=%u, dieId=%u, adcDieId=%u",
        phyId_, srvId_, chipId_, dieId_, adcDieId_);
    return error;
}
}
}
