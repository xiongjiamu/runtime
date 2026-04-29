/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_JETTY_POOL_H__
#define __CCE_RUNTIME_JETTY_POOL_H__

#include <cstdint>
#include <memory>
#include <vector>
#include <queue>
#include <mutex>
#include "base.hpp"
#include "drv/driver.hpp"

namespace cce {
namespace runtime {

constexpr uint32_t JETTY_POOL_TOTAL_MAX_SIZE = 2048U;
constexpr uint32_t JETTY_DEPTH_STANDARD = 2048U;
constexpr uint32_t JETTY_DEPTH_MIN = 2048U;
constexpr uint32_t INVALID_MODEL_ID = 0xFFFFFFFFU;

enum class JettyType : uint8_t { JETTY_TYPE_H2D = 0, JETTY_TYPE_D2D = 1, JETTY_TYPE_MAX };

enum class JettyState : uint8_t { FREE = 0, RESERVED, BOUND };

struct JettyInfo {
    uint64_t handle;
    uint32_t dieId;
    uint32_t functionId;
    uint32_t jettyId;
    uint32_t depth;
    JettyType type;
    JettyState state;

    void Reset()
    {
        handle = 0;
        dieId = 0;
        functionId = 0;
        jettyId = 0;
        depth = JETTY_DEPTH_STANDARD;
        type = JettyType::JETTY_TYPE_MAX;
        state = JettyState::FREE;
    }
};

class JettyPool {
public:
    /**
     * @brief 获取 JettyPool 单例实例
     * @return JettyPool& 单例实例引用
     */
    static JettyPool& Instance();

    /**
     * @brief 初始化 JettyPool
     * @param deviceId 设备 ID
     * @return rtError_t 错误码
     */
    rtError_t Init(uint32_t deviceId);

    /**
     * @brief 分配 Jetty（优先从空闲池获取，否则创建新 Jetty，若达上限则返回错误）
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回分配的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AllocateJetty(JettyType type, JettyInfo& jettyInfo);

    /**
     * @brief 预留 Jetty（用于 Capture 阶段预留，状态变为 RESERVED）
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回预留的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t ReserveJetty(JettyType type, JettyInfo& jettyInfo);

    /**
     * @brief 释放 Jetty
     * @param handle 流 ID
     * @param type Jetty 类型
     * @return rtError_t 错误码
     */
    rtError_t ReleaseJetty(uint64_t handle, JettyType type);

    /**
     * @brief 获取 Jetty 并标记为使用中（状态变为 BOUND）
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AcquireJetty(JettyType type, JettyInfo& jettyInfo);

    /**
     * @brief 标记 Jetty 为空闲（状态变为 FREE）
     * @param handle Jetty 句柄
     * @return rtError_t 错误码
     */
    rtError_t MarkFree(uint64_t handle);

    /**
     * @brief 创建大深度 Jetty（深度 > 2k，不走标准池）
     * @param type Jetty 类型
     * @param depth Jetty 深度（必须是 2k 的整数倍）
     * @param jettyInfo 输出参数，返回创建的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t CreateLargeDepthJetty(JettyType type, uint32_t depth, JettyInfo& jettyInfo);

    /**
     * @brief 销毁大深度 Jetty
     * @param handle Jetty 句柄
     * @return rtError_t 错误码
     */
    rtError_t DestroyLargeDepthJetty(uint64_t handle);

    /**
     * @brief 查询 Jetty 信息
     * @param handle Jetty 句柄
     * @param dieId 输出参数，返回 DIE ID
     * @param functionId 输出参数，返回函数 ID
     * @param jettyId 输出参数，返回 Jetty ID
     * @return rtError_t 错误码
     */
    rtError_t QueryJettyInfo(uint64_t handle, uint32_t& dieId, uint32_t& functionId, uint32_t& jettyId);

    /**
     * @brief 根据句柄查找 Jetty 信息（JettyManager 需要调用）
     * @param handle Jetty 句柄
     * @param jettyInfo 输出参数，返回 Jetty 信息指针
     * @return bool 是否找到
     */
    bool FindJettyByHandle(uint64_t handle, JettyInfo*& jettyInfo);

    /**
     * @brief 清空 JettyPool
     */
    void Clear();

private:
    JettyPool();
    ~JettyPool();

    JettyPool(const JettyPool&) = delete;
    JettyPool& operator=(const JettyPool&) = delete;

    rtError_t CreateJetty(JettyType type, uint32_t depth, JettyInfo& jettyInfo);
    bool FindFreeJetty(JettyType type, JettyInfo*& jettyInfo);

    uint32_t deviceId_;
    std::vector<JettyInfo> h2dJettyPool_;
    std::vector<JettyInfo> d2dJettyPool_;
    std::vector<JettyInfo> largeJettyPool_;
    std::mutex poolLock_;
};

/**
 * @brief 获取 JettyPool 实例
 * @param jettyPool 输出参数，返回 JettyPool 实例指针
 * @return rtError_t 错误码
 */
rtError_t GetJettyPool(JettyPool*& jettyPool);

} // namespace runtime
} // namespace cce

#endif
