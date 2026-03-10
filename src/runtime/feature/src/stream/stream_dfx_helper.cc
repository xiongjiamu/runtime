/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream_dfx_helper.hpp"
#include "base.hpp"
#include "device.hpp"

namespace cce {
namespace runtime {

StreamDfxHelper::StreamDfxHelper()
    : onProfDeviceAddr_(nullptr),
      onProfHostRtAddr_(nullptr),
      onProfHostTsAddr_(nullptr),
      isDebugRegister_(false),
      isOverflowSwitchOn_(false),
      streamGeOpTag_(UINT32_MAX),
      syncMdlId_(-1)
{
}

void StreamDfxHelper::AddTaskTag(const uint16_t taskId, const std::string &taskTag)
{
    const std::unique_lock<std::mutex> lk(taskIdToTaskTagMapMutex_);
    taskIdToTaskTagMap_[taskId] = taskTag;
}

void StreamDfxHelper::DelTaskTag(const uint16_t taskId)
{
    const std::unique_lock<std::mutex> lk(taskIdToTaskTagMapMutex_);
    (void)taskIdToTaskTagMap_.erase(taskId);
}

const std::string StreamDfxHelper::GetTaskTag(const uint16_t taskId)
{
    const std::unique_lock<std::mutex> lk(taskIdToTaskTagMapMutex_);
    auto iter = taskIdToTaskTagMap_.find(taskId);
    if (iter != taskIdToTaskTagMap_.end()) {
        return iter->second;
    }

    return "";
}

void StreamDfxHelper::ClearTaskTags()
{
    taskIdToTaskTagMap_.clear();
}

void StreamDfxHelper::FreeOnlineProf(Device *device) const
{
    rtError_t error;
    (void)device->DevSetOnlineProfStart(false);
    if (onProfDeviceAddr_ != nullptr) {
        error = device->Driver_()->DevMemFree(onProfDeviceAddr_, device->Id_());
        COND_LOG(error != RT_ERROR_NONE, "Free online profiling memory deviceMem failed, retCode=%#x",
            static_cast<uint32_t>(error));
    }
    if (onProfHostRtAddr_ != nullptr) {
        error = device->Driver_()->HostMemFree(onProfHostRtAddr_);
        COND_LOG(error != RT_ERROR_NONE, "Free online profiling memory hostRtMem failed, retCode=%#x",
            static_cast<uint32_t>(error));
    }
    if (onProfHostTsAddr_ != nullptr) {
        error = device->Driver_()->HostMemFree(onProfHostTsAddr_);
        COND_LOG(error != RT_ERROR_NONE, "Free online profiling memory hostTsMem failed, retCode=%#x",
            static_cast<uint32_t>(error));
    }
}

void StreamDfxHelper::ResetProfAddrs()
{
    onProfDeviceAddr_ = nullptr;
    onProfHostRtAddr_ = nullptr;
    onProfHostTsAddr_ = nullptr;
}

}  // namespace runtime
}  // namespace cce
