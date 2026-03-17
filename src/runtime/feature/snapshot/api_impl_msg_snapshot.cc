/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl.hpp"
#include "api_impl_david.hpp"
#include "runtime.hpp"
#include "device_msg_handler.hpp"
#include "stub_task.hpp"

namespace cce {
namespace runtime {
rtError_t ApiImpl::GetDevRunningStreamSnapshotMsg(const rtGetMsgCallback callback)
{
    const std::function<rtError_t(Device * const dev)> getDevHangMsgForDev =
        [callback, this](Device * const dev) -> rtError_t {
        const bool isSupport = IsDevSupportGetDevMsg(dev);
        COND_RETURN_ERROR_MSG_INNER(!isSupport, RT_ERROR_FEATURE_NOT_SUPPORT,
                                    "Device does not support get device msg, deviceId=%u.", dev->Id_());

        DeviceStreamSnapshotHandler devStreamSnapshotHandler(dev, callback);
        rtError_t error = devStreamSnapshotHandler.Init();
        ERROR_RETURN(error, "Init device stream snapshot msg handler failed, retCode=%#x.", static_cast<uint32_t>(error));

        error = SyncGetDevMsg(dev, devStreamSnapshotHandler.GetDevMemAddr(),
            devStreamSnapshotHandler.GetDevMemSize(), RT_GET_DEV_RUNNING_STREAM_SNAPSHOT_MSG);
        ERROR_RETURN(error, "Sync get device msg failed, retCode=%#x.", static_cast<uint32_t>(error));

        error = devStreamSnapshotHandler.HandleMsg();
        ERROR_RETURN_MSG_INNER(error, "Failed to handle get stream snapshot msg, retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    return Runtime::Instance()->ProcessForAllOpenDevice(getDevHangMsgForDev, false);
}

rtError_t ApiImplDavid::GetDevRunningStreamSnapshotMsg(const rtGetMsgCallback callback)
{
    const std::function<rtError_t(Device * const dev)> getDevHangMsgForDev =
        [callback, this](Device * const dev) -> rtError_t {
        DeviceStreamSnapshotHandler devStreamSnapshotHandler(dev, callback);
        rtError_t error = devStreamSnapshotHandler.Init();
        ERROR_RETURN(error, "Init device stream snapshot msg handler failed, retCode=%#x.", static_cast<uint32_t>(error));

        error = SyncGetDeviceMsg(dev, devStreamSnapshotHandler.GetDevMemAddr(),
            devStreamSnapshotHandler.GetDevMemSize(), RT_GET_DEV_RUNNING_STREAM_SNAPSHOT_MSG);

        ERROR_RETURN(error, "Sync get device msg failed, retCode=%#x.", static_cast<uint32_t>(error));

        error = devStreamSnapshotHandler.HandleMsg();
        ERROR_RETURN_MSG_INNER(error, "Failed to handle get stream snapshot msg, retCode=%#x.",
            static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    return Runtime::Instance()->ProcessForAllOpenDevice(getDevHangMsgForDev, false);
}
}  // namespace runtime
}  // namespace cce
