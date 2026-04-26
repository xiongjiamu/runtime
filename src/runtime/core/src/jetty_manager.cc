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
#include "common/internal_error_define.hpp"

namespace cce {
namespace runtime {

JettyManager &JettyManager::Instance()
{
    static JettyManager instance;
    return instance;
}

rtError_t JettyManager::Init(uint32_t deviceId)
{
    rtError_t error = JettyPool::Instance().Init(deviceId);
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

    rtError_t error = JettyPool::Instance().AllocateJetty(type, streamId, INVALID_MODEL_ID, jettyInfo);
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

rtError_t JettyManager::ReserveJettyForStream(uint32_t streamId, JettyType type, uint32_t modelId, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    rtError_t error = JettyPool::Instance().ReserveJetty(type, streamId, modelId, jettyInfo);
    if (error == RT_ERROR_JETTY_POOL_EXHAUSTED) {
        RT_LOG(RT_LOG_INFO, "Jetty pool exhausted, try LRU recycle, stream_id=%u, type=%d, model_id=%u.",
            streamId, static_cast<int32_t>(type), modelId);
        error = JettyPool::Instance().RecycleJettyByLru(modelId, type, jettyInfo);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "LRU recycle jetty failed, stream_id=%u, type=%d, model_id=%u, ret=%d.",
                streamId, static_cast<int32_t>(type), modelId, error);
            return error;
        }
        // After recycle, the jetty is FREE. Now reserve it.
        error = JettyPool::Instance().ReserveJetty(type, streamId, modelId, jettyInfo);
    }

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Reserve jetty for stream failed, stream_id=%u, type=%d, model_id=%u, ret=%d.",
            streamId, static_cast<int32_t>(type), modelId, error);
        return error;
    }

    if (type == JettyType::JETTY_TYPE_H2D) {
        h2dJettyMap_[streamId] = jettyInfo;
    } else {
        d2dJettyMap_[streamId] = jettyInfo;
    }

    RT_LOG(RT_LOG_INFO, "Reserve jetty for stream success, stream_id=%u, type=%d, model_id=%u, jetty_id=%u.",
        streamId, static_cast<int32_t>(type), modelId, jettyInfo.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::BindJettyForStream(uint32_t streamId, JettyType type, uint32_t modelId)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    JettyInfo jettyInfo;
    rtError_t error = RT_ERROR_NONE;

    // Check if already bound
    if (type == JettyType::JETTY_TYPE_H2D) {
        auto it = h2dJettyMap_.find(streamId);
        if (it != h2dJettyMap_.end()) {
            jettyInfo = it->second;
            if (jettyInfo.state == JettyState::BOUND) {
                return RT_ERROR_NONE;
            }
        }
    } else {
        auto it = d2dJettyMap_.find(streamId);
        if (it != d2dJettyMap_.end()) {
            jettyInfo = it->second;
            if (jettyInfo.state == JettyState::BOUND) {
                return RT_ERROR_NONE;
            }
        }
    }

    if (jettyInfo.handle == 0) {
        RT_LOG(RT_LOG_ERROR, "No reserved jetty for stream, stream_id=%u, type=%d.",
            streamId, static_cast<int32_t>(type));
        return RT_ERROR_INVALID_HANDLE;
    }

    error = JettyPool::Instance().BindJettyToStream(jettyInfo.handle, streamId, modelId);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    // Update local map
    jettyInfo.state = JettyState::BOUND;
    jettyInfo.modelId = modelId;
    if (type == JettyType::JETTY_TYPE_H2D) {
        h2dJettyMap_[streamId] = jettyInfo;
    } else {
        d2dJettyMap_[streamId] = jettyInfo;
    }

    RT_LOG(RT_LOG_INFO, "Bind jetty for stream success, stream_id=%u, type=%d, model_id=%u, jetty_id=%u.",
        streamId, static_cast<int32_t>(type), modelId, jettyInfo.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::UnbindJettyForStream(uint32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    JettyInfo jettyInfo;
    if (type == JettyType::JETTY_TYPE_H2D) {
        auto it = h2dJettyMap_.find(streamId);
        if (it == h2dJettyMap_.end()) {
            return RT_ERROR_INVALID_HANDLE;
        }
        jettyInfo = it->second;
    } else {
        auto it = d2dJettyMap_.find(streamId);
        if (it == d2dJettyMap_.end()) {
            return RT_ERROR_INVALID_HANDLE;
        }
        jettyInfo = it->second;
    }

    rtError_t error = JettyPool::Instance().UnbindJettyFromStream(jettyInfo.handle);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    jettyInfo.state = JettyState::FREE;
    jettyInfo.modelId = INVALID_MODEL_ID;
    jettyInfo.streamId = INVALID_STREAM_ID;
    if (type == JettyType::JETTY_TYPE_H2D) {
        h2dJettyMap_[streamId] = jettyInfo;
    } else {
        d2dJettyMap_[streamId] = jettyInfo;
    }

    RT_LOG(RT_LOG_INFO, "Unbind jetty for stream success, stream_id=%u, type=%d, jetty_id=%u.",
        streamId, static_cast<int32_t>(type), jettyInfo.jettyId);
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

StreamCaptureJettyContext *JettyManager::GetOrCreateCaptureContext(uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    auto it = streamCaptureContexts_.find(streamId);
    if (it != streamCaptureContexts_.end()) {
        return it->second.get();
    }

    auto context = std::make_unique<StreamCaptureJettyContext>();
    StreamCaptureJettyContext *ctxPtr = context.get();
    streamCaptureContexts_[streamId] = std::move(context);
    return ctxPtr;
}

StreamCaptureJettyContext *JettyManager::GetCaptureContext(uint32_t streamId) const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex &>(managerLock_));

    auto it = streamCaptureContexts_.find(streamId);
    if (it != streamCaptureContexts_.end()) {
        return it->second.get();
    }
    return nullptr;
}

void JettyManager::DestroyCaptureContext(uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    auto it = streamCaptureContexts_.find(streamId);
    if (it != streamCaptureContexts_.end()) {
        streamCaptureContexts_.erase(it);
    }
}

void JettyManager::Clear()
{
    std::lock_guard<std::mutex> lock(managerLock_);
    h2dJettyMap_.clear();
    d2dJettyMap_.clear();
    streamCaptureContexts_.clear();
    JettyPool::Instance().Clear();
}

} // namespace runtime
} // namespace cce
