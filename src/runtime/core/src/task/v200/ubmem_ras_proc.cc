/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "runtime.hpp"
#include "context_manage.hpp"
#include "device.hpp"
#include "drv/driver.hpp"
#include "device_error_proc.hpp"

namespace cce {
namespace runtime {

void Runtime::ReportUBMemRasProc()
{
    constexpr uint32_t maxFaultNum = 128U;
    rtDmsFaultEvent *faultEventInfo = new (std::nothrow)rtDmsFaultEvent[maxFaultNum];
    COND_RETURN_VOID((faultEventInfo == nullptr), "new rtDmsFaultEvent failed.");
    const size_t totalSize = maxFaultNum * sizeof(rtDmsFaultEvent);
    (void)memset_s(faultEventInfo, totalSize, 0, totalSize);

    const std::function<void()> releaseFunc = [&faultEventInfo]() { DELETE_A(faultEventInfo); };
    ScopeGuard faultEventInfoRelease(releaseFunc);

    for (uint32_t devId = 0U; devId < RT_MAX_DEV_NUM; devId++) {
        Device *dev = GetDevice(devId, 0U, false);
        if (dev == nullptr || dev->IsDeviceRelease()) {
            continue;
        }
        uint32_t eventCount = 0U;
        rtError_t error = GetDeviceFaultEvents(devId, faultEventInfo, eventCount, maxFaultNum);
        if (error != RT_ERROR_NONE) {
            continue;
        }
        ProcUBMemNetworkException(devId, faultEventInfo, eventCount);
    }
}

void Runtime::ProcUBMemNetworkException(const uint32_t devId, const rtDmsFaultEvent *faultEventInfo, uint32_t eventCount)
{
    for (uint32_t faultIndex = 0U; faultIndex < eventCount; faultIndex++) {
        if (faultEventInfo[faultIndex].eventId == UB_MEM_NETWORK_EXCEPTION_EVENT_ID) {
            if (ContextManage::DeviceSetFaultTypeIfNoError(devId, DeviceFaultType::L3_PORT_ERROR)) {
                ContextManage::SetGlobalFailureErr(devId, RT_ERROR_L3_PORT_ERROR);
                RT_LOG(RT_LOG_INFO, "set fault type for ub mem, device id=%u, event id=0x%x.",
                    devId, faultEventInfo[faultIndex].eventId);
            }
            break;
        }
    }
}

}  // namespace runtime
}  // namespace cce