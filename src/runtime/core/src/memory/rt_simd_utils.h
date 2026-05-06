/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef RT_SIMD_UTILS_H
#define RT_SIMD_UTILS_H

#include <cstddef>
#include <cstdint>

namespace cce {
namespace runtime {

/**
 * @brief 获取当前CPU支持的最优memset32函数指针
 * @return 函数指针
 */
void (*GetOptimalMemset32Func())(uint32_t*, uint32_t, size_t);

/**
 * @brief 优化的32位内存填充（自动处理对齐和SIMD选择）
 * @param dst   目标地址
 * @param value 填充值
 * @param count 元素个数
 */
void MemsetD32Optimized(uint32_t* dst, uint32_t value, size_t count);

}  // namespace runtime
}  // namespace cce

#endif  // RT_SIMD_UTILS_H
