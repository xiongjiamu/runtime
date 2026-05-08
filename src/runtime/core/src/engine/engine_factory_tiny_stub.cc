/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "engine_factory.hpp"
#include "stars_engine.hpp"

namespace cce {
namespace runtime {
Engine *EngineFactory::CreateEngine(const rtChipType_t chipType, Device *dev)
{
    UNUSED(chipType);
    // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - dev为nullptr是用户传入参数为null
    // 原代码使用: COND_RETURN_ERROR (仅日志，不上报结构化错误)
    // 应改为: COND_RETURN_AND_MSG_OUTER (用户错误)
    // 错误码: ErrorCode::EE1004 (空指针)
    // Arglist匹配: func, param
    // 整改示例:
    // COND_RETURN_AND_MSG_OUTER((dev == nullptr), nullptr, ErrorCode::EE1004, __func__, "device");
    // zxx 属于防御性编程 不修改
    COND_RETURN_ERROR((dev == nullptr), nullptr, "Create engine failed, device is null.");
    Engine *newEngine = nullptr;

    newEngine = new (std::nothrow) StarsEngine(dev);
    RT_LOG(RT_LOG_INFO, "new StarsEngine, Runtime_alloc_size %zu", sizeof(StarsEngine));
    // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - new失败是内存分配失败（资源不足）
    // 原代码使用: COND_RETURN_ERROR (仅日志，不上报结构化错误)
    // 应改为: COND_RETURN_AND_MSG_OUTER (用户错误)
    // 错误码: ErrorCode::EE1013 (内存分配失败)
    // Arglist匹配: func, buf_size
    // 整改示例:
    // COND_RETURN_AND_MSG_OUTER((newEngine == nullptr), nullptr, ErrorCode::EE1013, __func__,
    //     std::to_string(sizeof(StarsEngine)).c_str());
    // zxx 接受
    COND_RETURN_ERROR((newEngine == nullptr), nullptr, "Create engine failed, engine is null.");

    rtError_t error = newEngine->Init();
    // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Engine init失败是内部初始化逻辑错误
    // 原因: Engine::Init是内部初始化逻辑，失败不应由用户感知
    // 使用方式: COND_PROC_RETURN_ERROR (仅日志，不上报结构化错误) - 正确
    // 错误码: 内部错误码（不上报结构化错误）
    // zxx 接受
    COND_PROC_RETURN_ERROR((error != RT_ERROR_NONE), nullptr, DELETE_O(newEngine), "Engine init failed.");

    RT_LOG(RT_LOG_INFO, "Engine init success.");
    return newEngine;
}
}  // namespace runtime
}  // namespace cce