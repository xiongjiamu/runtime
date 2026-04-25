/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_JETTY_MANAGER_H__
#define __CCE_RUNTIME_JETTY_MANAGER_H__

#include <map>
#include <mutex>
#include "jetty_pool.h"

namespace cce {
namespace runtime {

class JettyManager {
public:
    /**
     * @brief 获取 JettyManager 单例实例
     * @return JettyManager& 单例实例引用
     */
    static JettyManager &Instance();

    /**
     * @brief 初始化 JettyManager
     * @param deviceId 设备 ID
     * @return rtError_t 错误码
     */
    rtError_t Init(uint32_t deviceId);

    /**
     * @brief 为流分配 Jetty
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回分配的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AllocateJettyForStream(uint32_t streamId, JettyType type, JettyInfo &jettyInfo);

    /**
     * @brief 释放流的 Jetty
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @return rtError_t 错误码
     */
    rtError_t ReleaseJettyForStream(uint32_t streamId, JettyType type);

    /**
     * @brief 获取流的 Jetty 信息
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t GetJettyInfoForStream(uint32_t streamId, JettyType type, JettyInfo &jettyInfo);

    /**
     * @brief 检查流是否已分配 Jetty
     * @param streamId 流 ID
     * @return bool 是否已分配
     */
    bool HasAllocatedJetty(uint32_t streamId) const;

    /**
     * @brief 释放流的所有 Jetty
     * @param streamId 流 ID
     */
    void ReleaseAllJettysForStream(uint32_t streamId);

    /**
     * @brief 清空所有 Jetty
     */
    void Clear();

private:
    JettyManager() = default;
    ~JettyManager() = default;

    JettyManager(const JettyManager &) = delete;
    JettyManager &operator=(const JettyManager &) = delete;

    std::map<uint32_t, JettyInfo> h2dJettyMap_;
    std::map<uint32_t, JettyInfo> d2dJettyMap_;
    std::mutex managerLock_;
};

}
}

#endif