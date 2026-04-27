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
#include "runtime.hpp"
#include "npu_driver.hpp"
#include "common/internal_error_define.hpp"
#include <chrono>

namespace cce {
namespace runtime {

static JettyPool *g_jettyPool = nullptr;

constexpr uint32_t INVALID_DEVICE_ID = 0xFFFFFFFF;

JettyPool::JettyPool() : deviceId_(INVALID_DEVICE_ID)
{
    h2dJettyPool_.reserve(JETTY_POOL_TOTAL_MAX_SIZE / 2U);
    d2dJettyPool_.reserve(JETTY_POOL_TOTAL_MAX_SIZE / 2U);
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

rtError_t JettyPool::CreateJetty(JettyType type, uint32_t depth, JettyInfo &jettyInfo)
{
    Driver* const driver = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    if (driver == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    uint32_t dir = (type == JettyType::JETTY_TYPE_H2D) ? 0 : 1;
    uint64_t handle = 0;

    rtError_t error = driver->AsyncDmaJettyCreate(deviceId_, 0, depth, dir, &handle);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Create jetty failed, device_id=%u, type=%d, depth=%u, ret=%d.",
            deviceId_, static_cast<int32_t>(type), depth, error);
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
    jettyInfo.depth = depth;
    jettyInfo.type = type;
    jettyInfo.isInUse = false;
    jettyInfo.state = JettyState::FREE;

    RT_LOG(RT_LOG_INFO, "Create jetty success, device_id=%u, type=%d, depth=%u, jetty_id=%u, die_id=%u, func_id=%u.",
        deviceId_, static_cast<int32_t>(type), depth, jettyId, dieId, functionId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::AllocateJetty(JettyType type, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    std::vector<JettyInfo> &pool = (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_ : d2dJettyPool_;

    // 1. Try to find a free jetty
    JettyInfo *freeJetty = nullptr;
    if (FindFreeJetty(type, freeJetty)) {
        freeJetty->state = JettyState::RESERVED;
        jettyInfo = *freeJetty;
        RT_LOG(RT_LOG_INFO, "Allocate jetty from pool, device_id=%u, type=%d, jetty_id=%u.",
            deviceId_, static_cast<int32_t>(type), freeJetty->jettyId);
        return RT_ERROR_NONE;
    }

    // 2. If pool not full, create new jetty
    uint32_t totalSize = h2dJettyPool_.size() + d2dJettyPool_.size();
    if (totalSize < JETTY_POOL_TOTAL_MAX_SIZE) {
        JettyInfo newJetty;
        rtError_t error = CreateJetty(type, JETTY_DEPTH_STANDARD, newJetty);
        if (error != RT_ERROR_NONE) {
            return error;
        }
        newJetty.state = JettyState::RESERVED;
        pool.push_back(newJetty);
        jettyInfo = newJetty;
        RT_LOG(RT_LOG_INFO, "Allocate jetty by create, device_id=%u, type=%d, jetty_id=%u.",
            deviceId_, static_cast<int32_t>(type), newJetty.jettyId);
        return RT_ERROR_NONE;
    }

    // 3. Pool exhausted
    RT_LOG(RT_LOG_ERROR, "Jetty pool exhausted, device_id=%u, type=%d.",
        deviceId_, static_cast<int32_t>(type));
    return RT_ERROR_JETTY_POOL_EXHAUSTED;
}

rtError_t JettyPool::ReserveJetty(JettyType type, JettyInfo &jettyInfo)
{
    // Reserve is the same as Allocate in our design: get a free jetty or create one
    return AllocateJetty(type, jettyInfo);
}

rtError_t JettyPool::ReleaseJetty(int32_t streamId, JettyType type)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    Driver* const driver = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    if (driver == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    std::vector<JettyInfo> &pool = (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_ : d2dJettyPool_;
    for (auto it = pool.begin(); it != pool.end(); ++it) {
        if (it->streamId == streamId) {
            (void)driver->AsyncDmaJettyDestroy(deviceId_, it->handle);
            RT_LOG(RT_LOG_INFO, "Release jetty success, device_id=%u, type=%d, stream_id=%d, jetty_id=%u.",
                deviceId_, static_cast<int32_t>(type), streamId, it->jettyId);
            pool.erase(it);
            return RT_ERROR_NONE;
        }
    }

    return RT_ERROR_INVALID_VALUE;
}

rtError_t JettyPool::AcquireJetty(JettyType type, JettyInfo &jettyInfo)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    std::vector<JettyInfo> &pool = (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_ : d2dJettyPool_;

    for (auto &jetty : pool) {
        if ((jetty.state == JettyState::FREE || jetty.state == JettyState::RESERVED) && !jetty.isInUse) {
            jetty.isInUse = true;
            jetty.state = JettyState::BOUND;
            jettyInfo = jetty;
            RT_LOG(RT_LOG_INFO, "Acquire jetty success, device_id=%u, type=%d, jetty_id=%u, handle=%lu.",
                deviceId_, static_cast<int32_t>(type), jetty.jettyId, jetty.handle);
            return RT_ERROR_NONE;
        }
    }

    RT_LOG(RT_LOG_WARNING, "No available jetty to acquire, device_id=%u, type=%d.", deviceId_, static_cast<int32_t>(type));
    return RT_ERROR_JETTY_POOL_EXHAUSTED;
}

rtError_t JettyPool::MarkFree(uint64_t handle)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    JettyInfo *jetty = nullptr;
    if (!FindJettyByHandle(handle, jetty)) {
        RT_LOG(RT_LOG_WARNING, "Jetty not found for MarkFree, device_id=%u, handle=%lu.",
            deviceId_, handle);
        return RT_ERROR_INVALID_VALUE;
    }

    jetty->isInUse = false;
    jetty->state = JettyState::FREE;
    RT_LOG(RT_LOG_INFO, "MarkFree jetty success, device_id=%u, jetty_id=%u.",
        deviceId_, jetty->jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::CreateLargeDepthJetty(JettyType type, uint32_t depth, JettyInfo &jettyInfo)
{
    if (depth < JETTY_DEPTH_MIN || (depth % JETTY_DEPTH_MIN) != 0) {
        RT_LOG(RT_LOG_ERROR, "Invalid large depth jetty depth=%u, must be multiple of %u.",
            depth, JETTY_DEPTH_MIN);
        return RT_ERROR_INVALID_VALUE;
    }

    std::lock_guard<std::mutex> lock(poolLock_);

    JettyInfo newJetty;
    rtError_t error = CreateJetty(type, depth, newJetty);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    newJetty.depth = depth;
    newJetty.state = JettyState::BOUND;
    largeJettyPool_.push_back(newJetty);
    jettyInfo = newJetty;

    RT_LOG(RT_LOG_INFO, "Create large depth jetty success, device_id=%u, type=%d, depth=%u, jetty_id=%u.",
        deviceId_, static_cast<int32_t>(type), depth, newJetty.jettyId);
    return RT_ERROR_NONE;
}

rtError_t JettyPool::DestroyLargeDepthJetty(uint64_t handle)
{
    std::lock_guard<std::mutex> lock(poolLock_);

    Driver* const driver = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    if (driver == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    for (auto it = largeJettyPool_.begin(); it != largeJettyPool_.end(); ++it) {
        if (it->handle == handle) {
            (void)driver->AsyncDmaJettyDestroy(deviceId_, it->handle);
            RT_LOG(RT_LOG_INFO, "Destroy large depth jetty success, device_id=%u, handle=%lu, jetty_id=%u.",
                deviceId_, handle, it->jettyId);
            largeJettyPool_.erase(it);
            return RT_ERROR_NONE;
        }
    }

    return RT_ERROR_INVALID_VALUE;
}

rtError_t JettyPool::QueryJettyInfo(uint64_t handle, uint32_t &dieId, uint32_t &functionId, uint32_t &jettyId)
{
    Driver* const driver = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
    if (driver == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    return driver->AsyncDmaJettyQuery(deviceId_, handle, dieId, functionId, jettyId);
}

void JettyPool::Clear()
{
    std::lock_guard<std::mutex> lock(poolLock_);

    Driver* const driver = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER);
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
        for (auto &jetty : largeJettyPool_) {
            if (jetty.handle != 0) {
                (void)driver->AsyncDmaJettyDestroy(deviceId_, jetty.handle);
            }
        }
    }

    h2dJettyPool_.clear();
    d2dJettyPool_.clear();
    largeJettyPool_.clear();
    RT_LOG(RT_LOG_INFO, "Jetty pool cleared, device_id=%u.", deviceId_);
}

bool JettyPool::FindFreeJetty(JettyType type, JettyInfo *&jettyInfo)
{
    std::vector<JettyInfo> &pool = (type == JettyType::JETTY_TYPE_H2D) ? h2dJettyPool_ : d2dJettyPool_;
    for (auto &jetty : pool) {
        if (jetty.state == JettyState::FREE) {
            jettyInfo = &jetty;
            return true;
        }
    }
    return false;
}

bool JettyPool::FindJettyByHandle(uint64_t handle, JettyInfo *&jettyInfo)
{
    for (auto &jetty : h2dJettyPool_) {
        if (jetty.handle == handle) {
            jettyInfo = &jetty;
            return true;
        }
    }
    for (auto &jetty : d2dJettyPool_) {
        if (jetty.handle == handle) {
            jettyInfo = &jetty;
            return true;
        }
    }
    for (auto &jetty : largeJettyPool_) {
        if (jetty.handle == handle) {
            jettyInfo = &jetty;
            return true;
        }
    }
    return false;
}

rtError_t GetJettyPool(JettyPool *&jettyPool)
{
    jettyPool = &JettyPool::Instance();
    return RT_ERROR_NONE;
}

} // namespace runtime
} // namespace cce
