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
namespace cce {
namespace runtime {

// ==================== 平台检测宏 ====================
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    #define RT_ARCH_X86 1
    #include <immintrin.h>
    #include <cpuid.h>
#elif defined(__arm__) || defined(__aarch64__) || defined(_M_ARM) || defined(_M_ARM64)
    #define RT_ARCH_ARM 1
    #include <arm_neon.h>
#endif

// ==================== 朴素实现（通用后备） ====================
static void Memset32_Naive(uint32_t* dst, uint32_t value, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        dst[i] = value;
    }
}

// ==================== x86 平台 SIMD 实现 ====================
#ifdef RT_ARCH_X86

/* AVX2：一次处理 8 个 uint32，编译时指定 target("avx2") */
__attribute__((target("avx2")))
static void Memset32_AVX2(uint32_t* dst, uint32_t value, size_t count) {
    __m256i val = _mm256_set1_epi32(static_cast<int>(value));
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), val);
    }
    for (; i < count; ++i) {
        dst[i] = value;
    }
}

/* AVX-512：一次处理 16 个 uint32，编译时指定 target("avx512f") */
__attribute__((target("avx512f")))
static void Memset32_AVX512(uint32_t* dst, uint32_t value, size_t count) {
    __m512i val = _mm512_set1_epi32(static_cast<int>(value));
    size_t i = 0;
    for (; i + 16 <= count; i += 16) {
        _mm512_storeu_si512(reinterpret_cast<__m512i*>(dst + i), val);
    }
    if (count - i >= 8) {
        // 剩余部分用 AVX2 处理，也需要对应的 target 属性
        __attribute__((target("avx2"))) 
        static void (*avx2_func)(uint32_t*, uint32_t, size_t) = Memset32_AVX2;
        avx2_func(dst + i, value, count - i);
        i = count;  // 已全部处理
    }
    for (; i < count; ++i) {
        dst[i] = value;
    }
}

/* 运行时检测 x86 CPU 特性（不需要 target 属性） */
static int CpuSupportsAVX2(void) {
    unsigned int eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    return (ebx & (1 << 5)) != 0;
}

static int CpuSupportsAVX512F(void) {
    unsigned int eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    return (ebx & (1 << 16)) != 0;
}

#endif  // RT_ARCH_X86

// ==================== ARM 平台 SIMD 实现（仅 NEON） ====================
#ifdef RT_ARCH_ARM

/* NEON：一次处理 4 个 uint32（无需特殊属性，默认即可） */
static void Memset32_NEON(uint32_t* dst, uint32_t value, size_t count) {
    uint32x4_t val = vdupq_n_u32(value);
    size_t i = 0;
    for (; i + 4 <= count; i += 4) {
        vst1q_u32(dst + i, val);
    }
    for (; i < count; ++i) {
        dst[i] = value;
    }
}

#endif  // RT_ARCH_ARM

// ==================== 运行时函数选择器 ====================
void (*GetOptimalMemset32Func())(uint32_t*, uint32_t, size_t) {
#ifdef RT_ARCH_X86
    if (CpuSupportsAVX512F()) {
        return Memset32_AVX512;
    } else if (CpuSupportsAVX2()) {
        return Memset32_AVX2;
    } else {
        return Memset32_Naive;
    }
#elif defined(RT_ARCH_ARM)
    // ARM 平台：直接使用 NEON（绝大多数 ARMv8 支持）
    return Memset32_NEON;
#else
    return Memset32_Naive;
#endif
}

// ==================== 对齐优化入口 ====================
void MemsetD32Optimized(uint32_t* dst, uint32_t value, size_t count) {
    if (count == 0) return;

    static auto optimal_func = GetOptimalMemset32Func();

    // 对齐到 32 字节（兼顾 AVX-512 / AVX2 / NEON 的最大对齐需求）
    const size_t kAlignBytes = 32;
    uintptr_t addr = reinterpret_cast<uintptr_t>(dst);
    size_t offset = 0;

    while (offset < count && (addr & (kAlignBytes - 1)) != 0) {
        dst[offset] = value;
        ++offset;
        addr += sizeof(uint32_t);
    }

    size_t remaining = count - offset;
    if (remaining > 0) {
        optimal_func(dst + offset, value, remaining);
    }
}

}  // namespace runtime
}  // namespace cce
