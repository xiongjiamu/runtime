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
#include "direct_hwts_engine.hpp"
#include "async_hwts_engine.hpp"
#include "engine.hpp"
#include "stars_engine.hpp"

namespace cce {
namespace runtime {
Engine *EngineFactory::CreateEngine(const rtChipType_t chipType, Device *dev)
{
    // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - dev为nullptr是用户传入参数为null
    // 原代码使用: COND_RETURN_ERROR (仅日志，不上报结构化错误)
    // 应改为: COND_RETURN_AND_MSG_OUTER (用户错误)
    // 错误码: ErrorCode::EE1004 (空指针)
    // Arglist匹配: func, param
    // 语法检查:
    // - 当前消息: "Create engine failed, device is null."
    //   问题1: "Create engine failed" 应为 "Failed to create engine"
    //   问题2: 使用内部日志句式，但这是用户错误，应上报结构化错误
    // 整改示例:
    // COND_RETURN_AND_MSG_OUTER((dev == nullptr), nullptr, ErrorCode::EE1004, __func__, "device");
    // zxx 待分析
    COND_RETURN_ERROR((dev == nullptr), nullptr, "Create engine failed, device is null.");
    Engine *newEngine = nullptr;
    DevProperties props;
    rtError_t error = GET_DEV_PROPERTIES(chipType, props);
    // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - 获取设备属性失败是内部调用
    // 原因: GET_DEV_PROPERTIES是内部函数调用，失败不应由用户感知
    // 使用方式: COND_RETURN_ERROR (仅日志，不上报结构化错误) - 正确
    // 错误码: 内部错误码（不上报结构化错误）
    // zxx 接受
    COND_RETURN_ERROR((error != RT_ERROR_NONE), nullptr,
        "Failed to get dev properties, chipType = %u, error = %u", chipType, error);

    if (dev->IsStarsPlatform()) {
        newEngine = new (std::nothrow) StarsEngine(dev);
        RT_LOG(RT_LOG_INFO, "new StarsEngine, Runtime_alloc_size %zu", sizeof(StarsEngine));
    } else if (props.taskEngineType == EngineCreateType::DIRECT_HWTS_ENGINE) {
        newEngine = new (std::nothrow) DirectHwtsEngine(dev);
        RT_LOG(RT_LOG_INFO, "new DirectHwtsEngine, Runtime_alloc_size %zu", sizeof(DirectHwtsEngine));
    } else {
        newEngine = new (std::nothrow) AsyncHwtsEngine(dev);
        RT_LOG(RT_LOG_INFO, "new Engine, Runtime_alloc_size %zu", sizeof(AsyncHwtsEngine));
    }
    // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - new失败是内存分配失败（资源不足）
    // 原代码使用: COND_RETURN_ERROR (仅日志，不上报结构化错误)
    // 应改为: COND_RETURN_AND_MSG_OUTER (用户错误)
    // 错误码: ErrorCode::EE1013 (内存分配失败)
    // Arglist匹配: func, buf_size (内存大小)
    // 语法检查:
    // - 当前消息: "Create engine failed, engine is null."
    //   问题1: "Create engine failed" 应为 "Failed to create engine"
    //   问题2: 使用内部日志句式，但这是用户错误，应上报结构化错误
    // 整改示例:
    // COND_RETURN_AND_MSG_OUTER((newEngine == nullptr), nullptr, ErrorCode::EE1013, __func__,
    //     std::to_string(sizeof(StarsEngine)).c_str()); // 或其他engine大小
    // zxx 接受
    COND_RETURN_ERROR((newEngine == nullptr), nullptr, "Create engine failed, engine is null.");
    error = newEngine->Init();
    COND_RETURN_INFO((error == RT_ERROR_NONE), newEngine, "Engine init success.");

    // 如果是RT_ERROR_DRV_INPUT失败，可能是sharedcq资源创建失败，退化到默认引擎
    // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Engine init失败是内部逻辑错误
    // 原因: Engine::Init是内部初始化逻辑，失败不应由用户感知（已有fallback机制）
    // 使用方式: COND_PROC_RETURN_ERROR (仅日志，不上报结构化错误) - 正确
    // 错误码: 内部错误码（不上报结构化错误）
    // zxx 接受
    COND_PROC_RETURN_ERROR((error != RT_ERROR_DRV_INPUT), nullptr, DELETE_O(newEngine), "Engine init failed.");
    delete newEngine;
    newEngine = new (std::nothrow) AsyncHwtsEngine(dev);
    // [ENGINE_ERROR_RECTIFICATION] 整改建议：用户错误 - new失败（同Line 37）
    // 错误码: ErrorCode::EE1013 (内存分配失败)
    // zxx 接受
    COND_RETURN_ERROR((newEngine == nullptr), nullptr, "Create engine failed, engine is null.");
    RT_LOG(RT_LOG_INFO, "New Engine, Runtime_alloc_size %zu", sizeof(AsyncHwtsEngine));
    error = newEngine->Init();
    // [ENGINE_ERROR_RECTIFICATION] 保持不变：内部错误 - Engine init失败（同Line 42）
    // 错误码: 内部错误码（不上报结构化错误）
    // zxx 接受
    COND_PROC_RETURN_ERROR((error != RT_ERROR_NONE), nullptr, DELETE_O(newEngine), "Engine init failed.");

    RT_LOG(RT_LOG_INFO, "Engine init success.");
    return newEngine;
}
}  // namespace runtime
}  // namespace cce