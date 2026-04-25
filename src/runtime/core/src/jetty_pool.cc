/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "jetty_pool.h"
#include "runtime.h"
#include "npu_driver.hpp"

namespace cce {
namespace runtime {

static JettyPool *g_jettyPool = nullptr;

constexpr uint32_t INVALID_DEVICE_ID = 0xFFFFFFFF;

JettyPool::JettyPool() : deviceId_(INVALID_DEVICE_ID)
{
    h2dJettyPool_.reserve(JETTY_POOL_MAX_SIZE);
    d2dJettyPool_.reserve(JETTY_POOL_MAX_SIZE);
}

JettyPool::~JettyPool()
{
    Clear();
}

JettyPool &JettyPool::Instance()
{
    static JettyPool instance;
    g_jettyPool = &instance;
    return instance;
}

rtError_t JettyPool::Init(uint32_t deviceId)
{
    deviceId_ = deviceId;
    RT_LOG(RT_LOG_INFO, "Jetty pool initialized, device_id=%u.", deviceId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::CreateJetty(JettyType type, JettyInfo &jettyInfo)
{
    NpuDriver *driver = NpuDriver::GetInstance();
    if (driver == nullptr) {
        return RT_ERROR_DRIVER_NOT_INIT;
    }

    uint32_t dir = (type == JettyType::JETTY_TYPE_H2D) ? 0 : 1;
    uint64_t handle = 0;

    rtError_t error = driver->AsyncDmaJettyCreate(deviceId_, 0, JETTY_DEPTH_STANDARD, dir, &handle);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Create jetty failed, device_id=%u, type=%d, ret=%d.",
            deviceId_, static_cast<int32_t>(type), error);
        return error;
    }

    uint32_t dieId = 0;
    uint32_t functionId = 0;
    uint32_t jettyId = 0;
    error = driver->AsyncDmaJettyQuery(deviceId_, handle, dieId, functionId, jettyId);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Query jetty failed, device_id=%u, handle=%lu, ret=%d.",
            deviceId_, handle, error);
        (void)driver->AsyncDmaJettyDestroy(deviceId_, handle);
        return error;
    }

    jettyInfo.handle = handle;
    jettyInfo.dieId = dieId;
    jettyInfo.functionId = functionId;
    jettyInfo.jettyId = jettyId;
    jettyInfo.depth = JETTY_DEPTH_STANDARD;
    jettyInfo.type = type;
    jettyInfo.streamId = INVALID_STREAM_ID;
    jettyInfo.isInUse = true;

    if (type == JettyType::JETTY_TYPE_H2D) {
        h2dJettyPool_.push_back(jettyInfo);
    } else {
        d2dJettyPool_.push_back(jettyInfo);
    }

    RT_LOG(RT_LOG_INFO, "Create jetty success, device_id=%u, type=%d, jetty_id=%u, die_id=%u, func_id=%u.",
        deviceId_, static_cast<int32_t>(type), jettyId, dieId, functionId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::AllocateJetty(JettyType type, uint32_t streamId, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    std::vector<JettyInfo> &pool = (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_ : d2dJettyPool_;

    JettyInfo newJetty;
    rtError_t error = CreateJetty(type, newJetty);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    newJetty.streamId = streamId;
    pool.back().streamId = streamId;
    jettyInfo = pool.back();

    RT_LOG(RT_LOG_INFO, "Allocate jetty success, device_id=%u, type=%d, stream_id=%u, jetty_id=%u.",
        deviceId_, static_cast<int32_t>(type), streamId, newJetty.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::ReleaseJetty(JettyType type, uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    NpuDriver *driver = NpuDriver::GetInstance();
    if (driver == nullptr) {
        return RT_ERROR_DRIVER_NOT_INIT;
    }

    if (type == JettyType::JETTY_TYPE_H2D) {
        for (auto it = h2dJettyPool_.begin(); it != h2dJettyPool_.end(); ++it) {
            if (it->streamId == streamId) {
                (void)driver->AsyncDmaJettyDestroy(deviceId_, it->handle);
                h2dJettyPool_.erase(it);
                RT_LOG(RT_LOG_INFO, "Release jetty success, device_id=%u, type=%d, stream_id=%u.",
                    deviceId_, static_cast<int32_t>(type), streamId);
                return RT_ERROR_NONE;
            }
        }
    } else {
        for (auto it = d2dJettyPool_.begin(); it != d2dJettyPool_.end(); ++it) {
            if (it->streamId == streamId) {
                (void)driver->AsyncDmaJettyDestroy(deviceId_, it->handle);
                d2dJettyPool_.erase(it);
                RT_LOG(RT_LOG_INFO, "Release jetty success, device_id=%u, type=%d, stream_id=%u.",
                    deviceId_, static_cast<int32_t>(type), streamId);
                return RT_ERROR_NONE;
            }
        }
    }

    return RT_ERROR_INVALID_HANDLE;
}

rtError_t JettyPool::BindStreamToJetty(uint64_t jettyHandle, uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    for (auto &jetty : h2dJettyPool_) {
        if (jetty.handle == jettyHandle) {
            jetty.streamId = streamId;
            jetty.isInUse = true;
            RT_LOG(RT_LOG_INFO, "Bind stream to jetty success, device_id=%u, stream_id=%u, jetty_id=%u.",
                deviceId_, streamId, jetty.jettyId);
            return RT_ERROR_NONE;
        }
    }
    for (auto &jetty : d2dJettyPool_) {
        if (jetty.handle == jettyHandle) {
            jetty.streamId = streamId;
            jetty.isInUse = true;
            RT_LOG(RT_LOG_INFO, "Bind stream to jetty success, device_id=%u, stream_id=%u, jetty_id=%u.",
                deviceId_, streamId, jetty.jettyId);
            return RT_ERROR_NONE;
        }
    }

    RT_LOG(RT_LOG_WARNING, "Jetty not found for bind, device_id=%u, handle=%lu.",
        deviceId_, jettyHandle);
    return RT_ERROR_INVALID_HANDLE;
}

rtError_t JettyPool::UnbindStreamFromJetty(uint64_t jettyHandle)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    for (auto &jetty : h2dJettyPool_) {
        if (jetty.handle == jettyHandle) {
            jetty.streamId = INVALID_STREAM_ID;
            jetty.isInUse = false;
            RT_LOG(RT_LOG_INFO, "Unbind stream from jetty success, device_id=%u, jetty_id=%u.",
                deviceId_, jetty.jettyId);
            return RT_ERROR_NONE;
        }
    }
    for (auto &jetty : d2dJettyPool_) {
        if (jetty.handle == jettyHandle) {
            jetty.streamId = INVALID_STREAM_ID;
            jetty.isInUse = false;
            RT_LOG(RT_LOG_INFO, "Unbind stream from jetty success, device_id=%u, jetty_id=%u.",
                deviceId_, jetty.jettyId);
            return RT_ERROR_NONE;
        }
    }

    RT_LOG(RT_LOG_WARNING, "Jetty not found for unbind, device_id=%u, handle=%lu.",
        deviceId_, jettyHandle);
    return RT_ERROR_INVALID_HANDLE;
}

rtError_t JettyPool::QueryJettyInfo(uint64_t handle, uint32_t &dieId, uint32_t &functionId, uint32_t &jettyId)
{
    NpuDriver *driver = NpuDriver::GetInstance();
    if (driver == nullptr) {
        return RT_ERROR_DRIVER_NOT_INIT;
    }

    return driver->AsyncDmaJettyQuery(deviceId_, handle, dieId, functionId, jettyId);
}

uint32_t JettyPool::GetAvailableCount(JettyType type) const
{
    uint32_t count = 0;
    if (type == JettyType::JETTY_TYPE_H2D) {
        for (const auto &jetty : h2dJettyPool_) {
            if (!jetty.isInUse) {
                count++;
            }
        }
    } else {
        for (const auto &jetty : d2dJettyPool_) {
            if (!jetty.isInUse) {
                count++;
            }
        }
    }
    return count;
}

uint32_t JettyPool::GetTotalCount(JettyType type) const
{
    return (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_.size() : d2dJettyPool_.size();
}

void JettyPool::Clear()
{
    std::lock_guard<std::mutex> lock(poolLock_);

    NpuDriver *driver = NpuDriver::GetInstance();
    if (driver != nullptr) {
        for (auto &jetty : h2dJettyPool_) {
            if (jetty.handle != 0) {
                (void)driver->AsyncDmaJettyDestroy(deviceId_, jetty.handle);
            }
        }
        for (auto &jetty : d2dJettyPool_) {
            if (jetty.handle != 0) {
                (void)driver->AsyncDmaJettyDestroy(deviceId_, jetty.handle);
            }
        }
    }

    h2dJettyPool_.clear();
    d2dJettyPool_.clear();
    RT_LOG(RT_LOG_INFO, "Jetty pool cleared, device_id=%u.", deviceId_);
}

bool JettyPool::FindJettyByStream(JettyType type, uint32_t streamId, JettyInfo *&jettyInfo)
{
    if (type == JettyType::JETTY_TYPE_H2D) {
        for (auto &jetty : h2dJettyPool_) {
            if (jetty.streamId == streamId) {
                jettyInfo = &jetty;
                return true;
            }
        }
    } else {
        for (auto &jetty : d2dJettyPool_) {
            if (jetty.streamId == streamId) {
                jettyInfo = &jetty;
                return true;
            }
        }
    }
    return false;
}

bool JettyPool::FindFreeJetty(JettyType type, JettyInfo *&jettyInfo)
{
    if (type == JettyType::JETTY_TYPE_H2D) {
        for (auto &jetty : h2dJettyPool_) {
            if (!jetty.isInUse) {
                jettyInfo = &jetty;
                return true;
            }
        }
    } else {
        for (auto &jetty : d2dJettyPool_) {
            if (!jetty.isInUse) {
                jettyInfo = &jetty;
                return true;
            }
        }
    }
    return false;
}

rtError_t GetJettyPool(JettyPool *&jettyPool)
{
    jettyPool = &JettyPool::Instance();
    return RT_ERROR_NONE;
}

}