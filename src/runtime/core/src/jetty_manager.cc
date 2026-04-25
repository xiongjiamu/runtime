/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "jetty_manager.h"
#include "npu_driver.hpp"

namespace cce {
namespace runtime {

JettyManager &JettyManager::Instance()
{
    static JettyManager instance;
    return instance;
}

rtError_t JettyManager::Init(uint32_t deviceId)
{
    rtError_terror = JettyPool::Instance().Init(deviceId);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Init JettyPool failed, device_id=%u, ret=%d.", deviceId, error);
        return error;
    }
    RT_LOG(RT_LOG_INFO, "JettyManager initialized, device_id=%u.", deviceId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::AllocateJettyForStream(uint32_t streamId, JettyType type, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    if (type == JettyType::JETTY_TYPE_H2D) {
        auto it = h2dJettyMap_.find(streamId);
        if (it != h2dJettyMap_.end()) {
            jettyInfo = it->second;
            RT_LOG(RT_LOG_DEBUG, "H2D jetty already allocated, stream_id=%u, jetty_id=%u.",
                streamId, jettyInfo.jettyId);
            return RT_ERROR_NONE;
        }
    } else {
        auto it = d2dJettyMap_.find(streamId);
        if (it != d2dJettyMap_.end()) {
            jettyInfo = it->second;
            RT_LOG(RT_LOG_DEBUG, "D2D jetty already allocated, stream_id=%u, jetty_id=%u.",
                streamId, jettyInfo.jettyId);
            return RT_ERROR_NONE;
        }
    }

    rtError_t error = JettyPool::Instance().AllocateJetty(type, streamId, jettyInfo);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Allocate jetty from pool failed, stream_id=%u, type=%d, ret=%d.",
            streamId, static_cast<int32_t>(type), error);
        return error;
    }

    if (type == JettyType::JETTY_TYPE_H2D) {
        h2dJettyMap_[streamId] = jettyInfo;
    } else {
        d2dJettyMap_[streamId] = jettyInfo;
    }

    RT_LOG(RT_LOG_INFO, "Allocate jetty for stream success, stream_id=%u, type=%d, jetty_id=%u, die_id=%u, func_id=%u.",
        streamId, static_cast<int32_t>(type), jettyInfo.jettyId, jettyInfo.dieId, jettyInfo.functionId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::ReleaseJettyForStream(uint32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    rtError_t error = JettyPool::Instance().ReleaseJetty(type, streamId);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_WARNING, "Release jetty failed, stream_id=%u, type=%d, ret=%d.",
            streamId, static_cast<int32_t>(type), error);
        return error;
    }

    if (type == JettyType::JETTY_TYPE_H2D) {
        auto it = h2dJettyMap_.find(streamId);
        if (it != h2dJettyMap_.end()) {
            h2dJettyMap_.erase(it);
        }
    } else {
        auto it = d2dJettyMap_.find(streamId);
        if (it != d2dJettyMap_.end()) {
            d2dJettyMap_.erase(it);
        }
    }

    RT_LOG(RT_LOG_INFO, "Release jetty for stream success, stream_id=%u, type=%d.",
        streamId, static_cast<int32_t>(type));
    return RT_ERROR_NONE;
}

rtError_t JettyManager::GetJettyInfoForStream(uint32_t streamId, JettyType type, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    if (type == JettyType::JETTY_TYPE_H2D) {
        auto it = h2dJettyMap_.find(streamId);
        if (it == h2dJettyMap_.end()) {
            RT_LOG(RT_LOG_WARNING, "H2D jetty not found, stream_id=%u.", streamId);
            return RT_ERROR_INVALID_HANDLE;
        }
        jettyInfo = it->second;
    } else {
        auto it = d2dJettyMap_.find(streamId);
        if (it == d2dJettyMap_.end()) {
            RT_LOG(RT_LOG_WARNING, "D2D jetty not found, stream_id=%u.", streamId);
            return RT_ERROR_INVALID_HANDLE;
        }
        jettyInfo = it->second;
    }
    return RT_ERROR_NONE;
}

bool JettyManager::HasAllocatedJetty(uint32_t streamId) const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex &>(managerLock_));

    auto it = h2dJettyMap_.find(streamId);
    if (it != h2dJettyMap_.end()) {
        return true;
    }
    it = d2dJettyMap_.find(streamId);
    return (it != d2dJettyMap_.end());
}

void JettyManager::ReleaseAllJettysForStream(uint32_t streamId)
{
    (void)ReleaseJettyForStream(streamId, JettyType::JETTY_TYPE_H2D);
    (void)ReleaseJettyForStream(streamId, JettyType::JETTY_TYPE_D2D);
}

void JettyManager::Clear()
{
    std::lock_guard<std::mutex> lock(managerLock_);
    h2dJettyMap_.clear();
    d2dJettyMap_.clear();
    JettyPool::Instance().Clear();
}

}