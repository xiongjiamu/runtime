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
#include "error_message_manage.hpp"
#include "runtime.hpp"
#include "context.hpp"
namespace cce {
namespace runtime {

JettyManager& JettyManager::Instance()
{
    static JettyManager instance;
    return instance;
}

rtError_t JettyManager::Init(uint32_t deviceId)
{
    rtError_t error = JettyPool::Instance().Init(deviceId);
    ERROR_RETURN_MSG_INNER(error, "Init JettyPool failed, device_id=%u, ret=%d.", deviceId, error);

    RT_LOG(RT_LOG_INFO, "JettyManager initialized, device_id=%u.", deviceId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::ReserveJetty(JettyType type, JettyInfo& jettyInfo)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    rtError_t error = JettyPool::Instance().ReserveJetty(type, jettyInfo);
    if (error == RT_ERROR_JETTY_POOL_EXHAUSTED) {
        RT_LOG(RT_LOG_INFO, "Jetty pool exhausted, try recycle, type=%d.", static_cast<int32_t>(type));
        Context* curCtx = Runtime::Instance()->CurrentContext();
        CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL)
        error = curCtx->TryRecycleCaptureModelJettyResource(nullptr);
        ERROR_RETURN_MSG_INNER(error, "recycle jetty failed, type=%d, ret=%d.", static_cast<int32_t>(type), error);
        // After recycle, the jetty is FREE. Now reserve it.
        error = JettyPool::Instance().ReserveJetty(type, jettyInfo);
    }
    ERROR_RETURN_MSG_INNER(
        error, "Reserve jetty for stream failed, type=%d, ret=%d.", static_cast<int32_t>(type), error);

    RT_LOG(
        RT_LOG_INFO, "Reserve jetty for stream success, type=%d, jetty_id=%u.", static_cast<int32_t>(type),
        jettyInfo.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::BindJettyForStream(int32_t streamId, JettyType type, uint32_t /*modelId*/)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    JettyInfo jettyInfo;
    rtError_t error = RT_ERROR_NONE;

    // Check if already bound via context
    auto key = std::make_pair(static_cast<uint32_t>(streamId), type);
    auto it = streamCaptureContexts_.find(key);
    if (it != streamCaptureContexts_.end() && it->second->jettyHandle != 0) {
        return RT_ERROR_NONE;
    }

    StreamCaptureJettyContext* ctx = GetCaptureJettyContext(streamId, type);
    if (ctx == nullptr) {
        RT_LOG(
            RT_LOG_ERROR, "GetCaptureJettyContext failed, stream_id=%u, type=%d.", streamId,
            static_cast<int32_t>(type));
        return RT_ERROR_INVALID_VALUE;
    }

    // check if large depth
    if (ctx->isLargeDepth) {
        error = JettyPool::Instance().CreateLargeDepthJetty(type, ctx->capacity, jettyInfo);
    } else {
        // find free or reserved jetty in pool
        error = JettyPool::Instance().AcquireJetty(type, jettyInfo);
        if (error == RT_ERROR_JETTY_POOL_EXHAUSTED) {
            RT_LOG(RT_LOG_INFO, "Jetty pool exhausted, try recycle, type=%d.", static_cast<int32_t>(type));
            Context* curCtx = Runtime::Instance()->CurrentContext();
            CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL)
            error = curCtx->TryRecycleCaptureModelJettyResource(nullptr);
            ERROR_RETURN_MSG_INNER(error, "recycle jetty failed, type=%d, ret=%d.", static_cast<int32_t>(type), error);
            // After recycle, the jetty is FREE. Now reserve it.
            error = JettyPool::Instance().AcquireJetty(type, jettyInfo);
        }
    }

    ERROR_RETURN_MSG_INNER(
        error, "acquire jetty for stream failed, stream_id=%u, type=%d, ret=%d.", streamId, static_cast<int32_t>(type),
        error);

    ctx->jettyHandle = jettyInfo.handle;
    RT_LOG(
        RT_LOG_INFO, "Bind jetty for stream success, stream_id=%u, type=%d, jetty_id=%u.", streamId,
        static_cast<int32_t>(type), jettyInfo.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyManager::UnbindJettyForStream(int32_t streamId, JettyType type, bool& isReleased)
{
    std::lock_guard<std::mutex> lock(managerLock_);
    isReleased = false;

    StreamCaptureJettyContext* ctx = GetCaptureJettyContext(streamId, type);
    if (ctx == nullptr || ctx->jettyHandle == 0) {
        return RT_ERROR_NONE;
    }

    rtError_t error = RT_ERROR_NONE;
    if (ctx->isLargeDepth) {
        error = JettyPool::Instance().DestroyLargeDepthJetty(ctx->jettyHandle);
    } else {
        error = JettyPool::Instance().MarkFree(ctx->jettyHandle);
    }
    ERROR_RETURN_MSG_INNER(
        error, "Unbind jetty for stream failed, stream_id=%u, type=%d, ret=%d.", streamId, static_cast<int32_t>(type),
        error);

    isReleased = true;
    ctx->jettyHandle = 0;

    RT_LOG(
        RT_LOG_INFO, "Unbind jetty for stream success, stream_id=%u, type=%d.", streamId, static_cast<int32_t>(type));
    return RT_ERROR_NONE;
}

rtError_t JettyManager::ReleaseJettyForStream(int32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    StreamCaptureJettyContext* ctx = GetCaptureJettyContext(streamId, type);
    if (ctx == nullptr || ctx->jettyHandle == 0) {
        RT_LOG(RT_LOG_INFO, "No jetty to release, stream_id=%u, type=%d.", streamId, static_cast<int32_t>(type));
        return RT_ERROR_NONE;
    }

    rtError_t error = JettyPool::Instance().ReleaseJetty(ctx->jettyHandle, type);
    ERROR_RETURN_MSG_INNER(
        error, "Release jetty failed, stream_id=%u, type=%d, ret=%d.", streamId, static_cast<int32_t>(type), error);

    ctx->jettyHandle = 0;

    RT_LOG(
        RT_LOG_INFO, "Release jetty for stream success, stream_id=%u, type=%d.", streamId, static_cast<int32_t>(type));
    return RT_ERROR_NONE;
}

rtError_t JettyManager::GetJettyInfoForStream(int32_t streamId, JettyType type, JettyInfo& jettyInfo)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    auto key = std::make_pair(static_cast<uint32_t>(streamId), type);
    auto it = streamCaptureContexts_.find(key);
    if (it == streamCaptureContexts_.end() || it->second->jettyHandle == 0) {
        RT_LOG(RT_LOG_WARNING, "Jetty not found, stream_id=%u, type=%d.", streamId, static_cast<int32_t>(type));
        return RT_ERROR_INVALID_VALUE;
    }

    // Query full jetty info from JettyPool (single source of truth)
    JettyInfo* jetty = nullptr;
    if (!JettyPool::Instance().FindJettyByHandle(it->second->jettyHandle, jetty) || jetty == nullptr) {
        RT_LOG(
            RT_LOG_WARNING, "Jetty info not found in pool, stream_id=%u, type=%d.", streamId,
            static_cast<int32_t>(type));
        return RT_ERROR_INVALID_VALUE;
    }
    jettyInfo = *jetty;
    return RT_ERROR_NONE;
}

bool JettyManager::HasAllocatedJetty(int32_t streamId) const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(managerLock_));

    auto key = std::make_pair(static_cast<uint32_t>(streamId), JettyType::JETTY_TYPE_H2D);
    if (streamCaptureContexts_.find(key) != streamCaptureContexts_.end()) {
        return true;
    }
    key = std::make_pair(static_cast<uint32_t>(streamId), JettyType::JETTY_TYPE_D2D);
    return (streamCaptureContexts_.find(key) != streamCaptureContexts_.end());
}

void JettyManager::ReleaseAllJettysForStream(int32_t streamId)
{
    (void)ReleaseJettyForStream(streamId, JettyType::JETTY_TYPE_H2D);
    (void)ReleaseJettyForStream(streamId, JettyType::JETTY_TYPE_D2D);
}

StreamCaptureJettyContext* JettyManager::GetOrCreateCaptureJettyContext(int32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    auto key = std::make_pair(static_cast<uint32_t>(streamId), type);
    auto it = streamCaptureContexts_.find(key);
    if (it != streamCaptureContexts_.end()) {
        return it->second.get();
    }

    auto context = std::make_unique<StreamCaptureJettyContext>();
    context->jettyType = type;
    StreamCaptureJettyContext* ctxPtr = context.get();
    streamCaptureContexts_[key] = std::move(context);

    JettyInfo jettyInfo;
    rtError_t error = ReserveJetty(type, jettyInfo);

    COND_RETURN_ERROR_MSG_INNER(
        error != RT_ERROR_NONE, nullptr, "ReserveJetty failed, stream_id=%u, type=%d, ret=%d", streamId,
        static_cast<int32_t>(type), error);
    return ctxPtr;
}

StreamCaptureJettyContext* JettyManager::GetCaptureJettyContext(int32_t streamId, JettyType type) const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(managerLock_));

    auto key = std::make_pair(static_cast<uint32_t>(streamId), type);
    auto it = streamCaptureContexts_.find(key);
    if (it != streamCaptureContexts_.end()) {
        return it->second.get();
    }
    return nullptr;
}

void JettyManager::DestroyCaptureJettyContext(int32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(managerLock_);

    auto key = std::make_pair(static_cast<uint32_t>(streamId), type);
    auto it = streamCaptureContexts_.find(key);
    if (it != streamCaptureContexts_.end()) {
        streamCaptureContexts_.erase(it);
    }
}

void JettyManager::Clear()
{
    std::lock_guard<std::mutex> lock(managerLock_);
    // 只清除 context，JettyPool 负责清除 jetty 信息
    streamCaptureContexts_.clear();
    JettyPool::Instance().Clear();
}

} // namespace runtime
} // namespace cce
