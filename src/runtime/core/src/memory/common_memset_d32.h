/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
                     
#ifndef COMMON_MEMSET_D32_H
#define COMMON_MEMSET_D32_H

#include <cstddef>
#include <cstdint>
#include "stream.hpp"
#include "stream_david.hpp"
#include "task_david.hpp"
#include "error_message_manage.hpp"
#include "profiler_c.hpp"

namespace cce {
namespace runtime {

/**
 * @brief 在 Host 内存上执行 32 位填充（使用 SIMD 加速）
 * @param dst         目标地址
 * @param destMax     缓冲区大小（字节），仅用于边界检查
 * @param value       32 位填充值
 * @param count       需要填充的 uint32_t 元素个数
 * @return rtError_t  执行结果
 */
rtError_t MemsetD32OnHost(void* dst, uint64_t destMax, uint32_t value, uint64_t count);

/**
 * @brief 在 Device 内存上执行 32 位填充（临时 Host 内存 + 异步拷贝）
 * @param dst         目标 Device 地址
 * @param destMax     目标缓冲区大小（字节）
 * @param value       32 位填充值
 * @param count       需要填充的 uint32_t 元素个数
 * @param stm         流句柄（异步时有效，同步时可为 nullptr）
 * @param isAsync     true: 异步拷贝；false: 同步拷贝
 * @return rtError_t  执行结果
 */
rtError_t MemsetD32OnDevice(void* dst, uint64_t destMax, uint32_t value,
                            uint64_t count, Stream* stm, bool isAsync);

}  // namespace runtime
}  // namespace cce

#endif  // COMMON_MEMSET_D32_H