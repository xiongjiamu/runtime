/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "driver.hpp"
#include "driver/ascend_hal.h"
#include "npu_driver_base.hpp"
#include "errcode_manage.hpp"

namespace cce {
namespace runtime {
rtError_t GetConnectUbFlagFromDrv(const uint32_t deviceId, bool &connectUbFlag)
{
    drvError_t drvRet = DRV_ERROR_NONE;
    int64_t hdConnectType = 0;
    drvRet = halGetDeviceInfo(deviceId, MODULE_TYPE_SYSTEM, INFO_TYPE_HD_CONNECT_TYPE, &hdConnectType);
    if (drvRet != DRV_ERROR_NONE) {
        DRV_ERROR_PROCESS(drvRet, "Call halGetDeviceInfo failed: drvRetCode=%u, module type=%d, info type=%d.",
            static_cast<uint32_t>(drvRet), static_cast<int32_t>(MODULE_TYPE_SYSTEM),
            static_cast<int32_t>(INFO_TYPE_HD_CONNECT_TYPE));
        return RT_GET_DRV_ERRCODE(drvRet);
    }
    connectUbFlag = (hdConnectType == 2 ? true : false); // 2: ub, 0: pcie, 1: hccs
    RT_LOG(RT_LOG_DEBUG, "hdConnectType = %lld, connectUbFlag = %d.", hdConnectType,
        static_cast<int32_t>(connectUbFlag));
    return RT_GET_DRV_ERRCODE(drvRet);
}

rtError_t InitDrvEventThread(const uint32_t deviceId)
{
    UNUSED(deviceId);
    return RT_ERROR_NONE;
}

rtError_t GetDrvSentinelMode(void)
{
    return RT_ERROR_NONE;
}

bool IsOfflineNotSupportMemType(const rtMemType_t &type)
{
    UNUSED(type);
    return false;
}

rtError_t GetIpcNotifyVa(const uint32_t notifyId, Driver * const curDrv, const uint32_t deviceId, const uint32_t phyId,
    uint64_t &Va)
{
    COND_RETURN_WARN(&halResAddrMap == nullptr, RT_ERROR_DRV_NOT_SUPPORT, "[drv api] halResAddrMap does not exist");
    uint32_t phyDeviceId = 0U;
    rtError_t error = curDrv->GetDevicePhyIdByIndex(deviceId, &phyDeviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);
    struct res_addr_info devResInfo;
    (void)memset_s(&devResInfo, sizeof(devResInfo), 0U, sizeof(devResInfo));
    devResInfo.id = 0U;   // tsid
    devResInfo.target_proc_type = PROCESS_CP1;
    devResInfo.res_type = RES_ADDR_TYPE_STARS_NOTIFY_RECORD;
    devResInfo.res_id = notifyId;
    devResInfo.flag = (phyDeviceId == phyId) ? 0U : RTS_MAP_REMOTE_FLAG;
    devResInfo.rudevid = phyId;   // 创建notify的device对应的物理id
    uint64_t addr = 0UL;
    uint32_t len = 0U;
    const drvError_t drvRet = halResAddrMap(deviceId, &devResInfo, &addr, &len);
    COND_RETURN_WARN(drvRet == DRV_ERROR_NOT_SUPPORT, RT_GET_DRV_ERRCODE(drvRet),
        "[drv api] halResAddrMap does not support");
    if (drvRet != DRV_ERROR_NONE) {
        DRV_ERROR_PROCESS(drvRet,
            "[drv api] halResAddrMap notify addr failed: device_id=%u, notifyId=%u, drvRetCode=%d.",
            deviceId, notifyId, static_cast<int32_t>(drvRet));
        return RT_GET_DRV_ERRCODE(drvRet);
    }
    RT_LOG(RT_LOG_INFO, "device_id=%u, notifyId=%u, phyId=%u, flag=0x%x.", deviceId, notifyId, phyId, RTS_MAP_REMOTE_FLAG);
    Va = addr;
    return RT_ERROR_NONE;
}
}  // namespace runtime
}  // namespace cce
