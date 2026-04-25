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

constexpr int32_t INVALID_STREAM_ID = -1;

struct JettyInfo {
    uint64_t handle;
    uint32_t dieId;
    uint32_t functionId;
    uint32_t jettyId;
    uint32_t depth;
    JettyType type;
    uint32_t streamId;
    bool isInUse;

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
     * @brief 分配 Jetty
     * @param type Jetty 类型
     * @param streamId 流 ID
     * @param jettyInfo 输出参数，返回分配的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AllocateJetty(JettyType type, uint32_t streamId, JettyInfo &jettyInfo);

    /**
     * @brief 释放 Jetty
     * @param type Jetty 类型
     * @param streamId 流 ID
     * @return rtError_t 错误码
     */
    rtError_t ReleaseJetty(JettyType type, uint32_t streamId);

    /**
     * @brief 将流绑定到 Jetty
     * @param jettyHandle Jetty 句柄
     * @param streamId 流 ID
     * @return rtError_t 错误码
     */
    rtError_t BindStreamToJetty(uint64_t jettyHandle, uint32_t streamId);

    /**
     * @brief 从 Jetty 解绑流
     * @param jettyHandle Jetty 句柄
     * @return rtError_t 错误码
     */
    rtError_t UnbindStreamFromJetty(uint64_t jettyHandle);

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
     * @brief 获取总 Jetty 数量
     * @param type Jetty 类型
     * @return uint32_t 总数量
     */
    uint32_t GetTotalCount(JettyType type) const;

    /**
     * @brief 清空 JettyPool
     */
    void Clear();

private:
    JettyPool();
    ~JettyPool();

    JettyPool(const JettyPool &) = delete;
    JettyPool &operator=(const JettyPool &) = delete;

    rtError_t CreateJetty(JettyType type, JettyInfo &jettyInfo);

    uint32_t deviceId_;
    std::vector<JettyInfo> h2dJettyPool_;
    std::vector<JettyInfo> d2dJettyPool_;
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