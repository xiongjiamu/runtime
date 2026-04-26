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
#include <memory>
#include "jetty_pool.h"
#include "stream_capture_jetty_context.hpp"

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
     * @brief 为流分配 Jetty（旧接口，保留兼容）
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @param jettyInfo 输出参数，返回分配的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t AllocateJettyForStream(uint32_t streamId, JettyType type, JettyInfo &jettyInfo);

    /**
     * @brief 为流预留 Jetty（Capture 阶段使用）
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @param modelId 模型 ID
     * @param jettyInfo 输出参数，返回预留的 Jetty 信息
     * @return rtError_t 错误码
     */
    rtError_t ReserveJettyForStream(uint32_t streamId, JettyType type, uint32_t modelId, JettyInfo &jettyInfo);

    /**
     * @brief 绑定 Jetty 到流（Graph Reply 阶段使用）
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @param modelId 模型 ID
     * @return rtError_t 错误码
     */
    rtError_t BindJettyForStream(uint32_t streamId, JettyType type, uint32_t modelId);

    /**
     * @brief 解绑 Jetty 从流
     * @param streamId 流 ID
     * @param type Jetty 类型
     * @return rtError_t 错误码
     */
    rtError_t UnbindJettyForStream(uint32_t streamId, JettyType type);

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
     * @brief 获取或创建流的 Capture Jetty 上下文
     * @param streamId 流 ID
     * @return StreamCaptureJettyContext* 上下文指针
     */
    StreamCaptureJettyContext *GetOrCreateCaptureContext(uint32_t streamId);

    /**
     * @brief 获取流的 Capture Jetty 上下文（只读，不创建）
     * @param streamId 流 ID
     * @return StreamCaptureJettyContext* 上下文指针，不存在返回 nullptr
     */
    StreamCaptureJettyContext *GetCaptureContext(uint32_t streamId) const;

    /**
     * @brief 销毁流的 Capture Jetty 上下文
     * @param streamId 流 ID
     */
    void DestroyCaptureContext(uint32_t streamId);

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
    std::map<uint32_t, std::unique_ptr<StreamCaptureJettyContext>> streamCaptureContexts_;
    std::mutex managerLock_;
};

}
}

#endif
