/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "rt_simd_utils.h"
#include <cstring>
#include <immintrin.h>

namespace cce {
namespace runtime {

// ==================== 朴素实现（后备） ====================
static void MemsetD32_Naive(uint32_t* dst, uint32_t value, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        dst[i] = value;
    }
}

// ==================== AVX2实现（一次处理8个uint32） ====================
#ifdef __AVX2__
static void MemsetD32_AVX2(uint32_t* dst, uint32_t value, size_t count) {
    __m256i val = _mm256_set1_epi32(static_cast<int>(value));
    size_t i = 0;

    // 处理对齐部分：一次处理8个uint32（32字节）
    for (; i + 8 <= count; i += 8) {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), val);
    }

    // 处理尾部剩余元素
    for (; i < count; ++i) {
        dst[i] = value;
    }
}
#endif // __AVX2__

// ==================== AVX-512实现（一次处理16个uint32） ====================
#ifdef __AVX512F__
static void MemsetD32_AVX512(uint32_t* dst, uint32_t value, size_t count) {
    __m512i val = _mm512_set1_epi32(static_cast<int>(value));
    size_t i = 0;

    // 处理对齐部分：一次处理16个uint32（64字节）
    for (; i + 16 <= count; i += 16) {
        _mm512_storeu_si512(reinterpret_cast<__m512i*>(dst + i), val);
    }

    // 剩余部分使用AVX2或朴素实现处理
    if (i < count) {
#ifdef __AVX2__
        if (count - i >= 8) {
            __m256i val256 = _mm256_set1_epi32(static_cast<int>(value));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), val256);
            i += 8;
        }
#endif
        for (; i < count; ++i) {
            dst[i] = value;
        }
    }
}
#endif // __AVX512F__

// ==================== CPU特性检测与函数分发 ====================
// 注意：实际实现中应使用cpuid指令进行运行时检测
// 这里简化为编译期检测，实际项目应使用更完善的运行时检测机制

MemsetD32Func GetOptimalMemsetD32Func() {
#if defined(__AVX512F__)
    return MemsetD32_AVX512;
#elif defined(__AVX2__)
    return MemsetD32_AVX2;
#else
    return MemsetD32_Naive;
#endif
}

// ==================== 对齐优化入口函数 ====================
void MemsetD32Optimized(uint32_t* dst, uint32_t value, size_t count) {
    if (count == 0) {
        return;
    }

    // 获取最优实现（实际应使用运行时检测）
    static MemsetD32Func s_optimalFunc = GetOptimalMemsetD32Func();

    // 处理非对齐前缀（32字节对齐）
    uintptr_t addr = reinterpret_cast<uintptr_t>(dst);
    size_t offset = 0;
    while (offset < count && (addr & 0x1F) != 0) {
        dst[offset] = value;
        ++offset;
        addr += sizeof(uint32_t);
    }

    // 调用SIMD实现处理对齐部分
    size_t remaining = count - offset;
    if (remaining > 0) {
        s_optimalFunc(dst + offset, value, remaining);
    }
}

}  // namespace runtime
}  // namespace cce
