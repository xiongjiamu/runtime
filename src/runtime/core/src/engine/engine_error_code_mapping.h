/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ENGINE_ERROR_CODE_MAPPING_H
#define ENGINE_ERROR_CODE_MAPPING_H

#include "../../../inc/base.hpp"

namespace cce {
namespace runtime {
namespace engine {

inline const char* MapEngineErrorCode(rtError_t rtError) {
    switch (rtError) {
        case RT_ERROR_INVALID_VALUE:
            return "EE1000";  // 参数值无效（用户错误）
        case RT_ERROR_MEMORY_ALLOCATION:
            return "EE1001";  // 内存分配失败（系统资源不足，用户错误）
        case RT_ERROR_DRV_MALLOC_FAIL:
            return "EE9999";  // 共享内存分配失败（内部错误，保持原有处理）
        default:
            return "EE9999";  // 内部错误（统一使用EE9999）
    }
}

} // namespace engine
} // namespace runtime
} // namespace cce

#endif // ENGINE_ERROR_CODE_MAPPING_H