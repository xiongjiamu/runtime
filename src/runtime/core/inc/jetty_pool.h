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

constexpr uint32_t JETTY_POOL_MAX_SIZE = 2048U;
constexpr uint32_t JETTY_DEPTH_STANDARD = 2048U;
constexpr uint32_t JETTY_DEPTH_MIN = 2048U;

enum class JettyType : uint8_t {
    JETTY_TYPE_H2D = 0,
    JETTY_TYPE_D2D = 1,
    JETTY_TYPE_MAX
};

enum class JettyState : uint8_t {
    FREE = 0,
    RESERVED,
    BOUND
};

constexpr int32_t INVALID_STREAM_ID = -1;
constexpr uint32_t INVALID_MODEL_ID = 0xFFFFFFFFU;

struct JettyInfo {
    uint64_t handle;
    uint32_t dieId;
    uint32_t functionId;
    uint32_t jettyId;
    uint32_t depth;
    JettyType type;
    uint32_t streamId;
    bool isInUse;
    JettyState state;
    uint64_t lastUsedTime;
    uint32_t modelId;

    void Reset()
    {
        handle = 0;
        dieId = 0;
        functionId = 0;
        jettyId = 0;
        depth = JETTY_DEPTH_STANDARD;
        type = JettyType::JETTY_TYPE_MAX;
        streamId = INVALID_STREAM_ID;
        isInUse = false;
        state = JettyState::FREE;
        lastUsedTime = 0;
        modelId = INVALID_MODEL_ID;
    }
};

class JettyPool {
public:
    /**
     * @brief 获取 JettyPool 单例实例
     * @return JettyPool& 单例实例引用
     */
    static JettyPool &Instance();

    /**
     * @brief 初始化 JettyPool
     * @param deviceId 设备 ID
     * @return rtError_t 错误码
     */
    rtError_t Init(uint32_t deviceId);

    /**
     * @brief 分配 Jetty（优先从空闲池获取，否则创建新 Jetty，若达上限则返回错误）
     * @param type Jetty 类型
     * @param streamId 流 ID
     * @param modelId 模型 ID
     * @param jettyInfo 输出参数，返回分配的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AllocateJetty(JettyType type, uint32_t streamId, uint32_t modelId, JettyInfo &jettyInfo);

    /**
     * @brief 预留 Jetty（用于 Capture 阶段预留，状态变为 RESERVED）
     * @param type Jetty 类型
     * @param streamId 流 ID
     * @param modelId 模型 ID
     * @param jettyInfo 输出参数，返回预留的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t ReserveJetty(JettyType type, uint32_t streamId, uint32_t modelId, JettyInfo &jettyInfo);

    /**
     * @brief 释放 Jetty
     * @param type Jetty 类型
     * @param streamId 流 ID
     * @return rtError_t 错误码
     */
    rtError_t ReleaseJetty(JettyType type, uint32_t streamId);

    /**
     * @brief 将流绑定到 Jetty（状态变为 BOUND）
     * @param jettyHandle Jetty 句柄
     * @param streamId 流 ID
     * @param modelId 模型 ID
     * @return rtError_t 错误码
     */
    rtError_t BindJettyToStream(uint64_t jettyHandle, uint32_t streamId, uint32_t modelId);

    /**
     * @brief 从 Jetty 解绑流（状态变为 FREE）
     * @param jettyHandle Jetty 句柄
     * @return rtError_t 错误码
     */
    rtError_t UnbindJettyFromStream(uint64_t jettyHandle);

    /**
     * @brief 根据 LRU 策略回收 Jetty（从其他已执行完成的 graph 解绑）
     * @param modelId 请求回收的模型 ID
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回回收的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t RecycleJettyByLru(uint32_t modelId, JettyType type, JettyInfo &jettyInfo);

    /**
     * @brief 创建大深度 Jetty（深度 > 2k，不走标准池）
     * @param type Jetty 类型
     * @param depth Jetty 深度（必须是 2k 的整数倍）
     * @param jettyInfo 输出参数，返回创建的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t CreateLargeDepthJetty(JettyType type, uint32_t depth, JettyInfo &jettyInfo);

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
    rtError_t QueryJettyInfo(uint64_t handle, uint32_t &dieId, uint32_t &functionId, uint32_t &jettyId);

    /**
     * @brief 获取可用 Jetty 数量
     * @param type Jetty 类型
     * @return uint32_t 可用数量
     */
    uint32_t GetAvailableCount(JettyType type) const;

    /**
     * @brief 获取总 Jetty 数量（标准池）
     * @param type Jetty 类型
     * @return uint32_t 总数量
     */
    uint32_t GetTotalCount(JettyType type) const;

    /**
     * @brief 获取指定模型所需的 Jetty 数量（RESERVED + BOUND）
     * @param modelId 模型 ID
     * @return uint32_t 数量
     */
    uint32_t GetRequiredJettyCount(uint32_t modelId) const;

    /**
     * @brief 清空 JettyPool
     */
    void Clear();

private:
    JettyPool();
    ~JettyPool();

    JettyPool(const JettyPool &) = delete;
    JettyPool &operator=(const JettyPool &) = delete;

    rtError_t CreateJetty(JettyType type, uint32_t depth, JettyInfo &jettyInfo);
    bool FindJettyByStream(JettyType type, uint32_t streamId, JettyInfo *&jettyInfo);
    bool FindFreeJetty(JettyType type, JettyInfo *&jettyInfo);
    bool FindJettyByHandle(uint64_t handle, JettyInfo *&jettyInfo);
    void UpdateLastUsedTime(JettyInfo &jettyInfo);
    uint64_t GetCurrentTime() const;

    uint32_t deviceId_;
    std::vector<JettyInfo> h2dJettyPool_;
    std::vector<JettyInfo> d2dJettyPool_;
    std::vector<JettyInfo> largeDepthJettys_;
    std::mutex poolLock_;
};

/**
 * @brief 获取 JettyPool 实例
 * @param jettyPool 输出参数，返回 JettyPool 实例指针
 * @return rtError_t 错误码
 */
rtError_t GetJettyPool(JettyPool *&jettyPool);

}
}

#endif
