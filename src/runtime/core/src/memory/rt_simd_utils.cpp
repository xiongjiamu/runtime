/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
// rt_simd_utils.cpp
#include "rt_simd_utils.h"
#include <cstring>

// 平台检测与 SIMD 头文件包含
#if defined(__x86_64__) || defined(_M_X64)
    #include <immintrin.h>
    #include <cpuid.h>
#elif defined(__aarch64__) || defined(__ARM_NEON)
    #include <arm_neon.h>
    #ifdef __ARM_FEATURE_SVE
        #include <arm_sve.h>
    #endif
    #include <sys/auxv.h>
    #include <asm/hwcap.h>
#endif

namespace cce {
namespace runtime {

// ==================== 朴素实现（后备） ====================
static void MemsetD32_Naive(uint32_t* dst, uint32_t value, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        dst[i] = value;
    }
}

// ==================== x86 平台实现 ====================
#if defined(__x86_64__) || defined(_M_X64)

/* AVX2 实现（一次处理 8 个 uint32） */
static void MemsetD32_AVX2(uint32_t* dst, uint32_t value, size_t count) {
    __m256i val = _mm256_set1_epi32(static_cast<int>(value));
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), val);
    }
    for (; i < count; ++i) {
        dst[i] = value;
    }
}

/* AVX-512 实现（一次处理 16 个 uint32） */
static void MemsetD32_AVX512(uint32_t* dst, uint32_t value, size_t count) {
    __m512i val = _mm512_set1_epi32(static_cast<int>(value));
    size_t i = 0;
    for (; i + 16 <= count; i += 16) {
        _mm512_storeu_si512(reinterpret_cast<__m512i*>(dst + i), val);
    }
    if (i < count) {
        // 剩余部分使用 AVX2 处理
        MemsetD32_AVX2(dst + i, value, count - i);
    }
}

/* 运行时检测 x86 CPU 特性 */
static int CpuSupportsAVX2(void) {
    unsigned int eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    return (ebx & (1 << 5)) ? 1 : 0; // AVX2
}
static int CpuSupportsAVX512F(void) {
    unsigned int eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    return (ebx & (1 << 16)) ? 1 : 0; // AVX-512F
}

#endif // __x86_64__

// ==================== ARM 平台实现 ====================
#if defined(__aarch64__) || defined(__ARM_NEON)

/* NEON 实现（一次处理 4 个 uint32） */
static void MemsetD32_NEON(uint32_t* dst, uint32_t value, size_t count) {
    uint32x4_t val = vdupq_n_u32(value);
    size_t i = 0;
    for (; i + 4 <= count; i += 4) {
        vst1q_u32(dst + i, val);
    }
    for (; i < count; ++i) {
        dst[i] = value;
    }
}

#ifdef __ARM_FEATURE_SVE
/* SVE 实现（可变向量长度，至少 4 个 uint32，例如鲲鹏 920F 为 8 个） */
static void MemsetD32_SVE(uint32_t* dst, uint32_t value, size_t count) {
    size_t vl = svcntw();                // 向量长度（以 uint32_t 为单位）
    svuint32_t val = svdup_n_u32(value);
    size_t i = 0;
    svbool_t pg = svwhilelt_b32(i, count);
    while (svptest_any(svptrue_b32(), pg)) {
        svst1_u32(pg, dst + i, val);
        i += vl;
        pg = svwhilelt_b32(i, count);
    }
}
#endif // __ARM_FEATURE_SVE

/* 运行时检测 ARM CPU 特性 */
static int CpuSupportsSVE(void) {
#ifdef __ARM_FEATURE_SVE
    // 使用 getauxval 检测硬件是否支持 SVE
    unsigned long hwcap = getauxval(AT_HWCAP);
    return (hwcap & HWCAP_SVE) ? 1 : 0;
#else
    return 0;
#endif
}

#endif // __aarch64__

// ==================== 运行时函数选择器 ====================
MemsetD32Func GetOptimalMemsetD32Func() {
#if defined(__x86_64__) || defined(_M_X64)
    // 运行时检测优先
    if (CpuSupportsAVX512F()) {
        return MemsetD32_AVX512;
    } else if (CpuSupportsAVX2()) {
        return MemsetD32_AVX2;
    } else {
        return MemsetD32_Naive;
    }
#elif defined(__aarch64__) || defined(__ARM_NEON)
    // ARM 平台：优先 SVE（如果硬件支持且编译器启用了 SVE 宏）
    if (CpuSupportsSVE()) {
#ifdef __ARM_FEATURE_SVE
        return MemsetD32_SVE;
#else
        // 硬件支持但编译器未启用 SVE 宏，仍回退 NEON
        return MemsetD32_NEON;
#endif
    } else {
        return MemsetD32_NEON;
    }
#else
    // 其他架构回退朴素实现
    return MemsetD32_Naive;
#endif
}

// ==================== 对齐优化入口函数 ====================
void MemsetD32Optimized(uint32_t* dst, uint32_t value, size_t count) {
    if (count == 0) {
        return;
    }

    // 获取最优实现（首次调用时初始化，线程安全由静态局部变量保证）
    static MemsetD32Func s_optimalFunc = GetOptimalMemsetD32Func();

    // 处理非对齐前缀（32字节对齐，适配 AVX-512 和 SVE 的最大对齐要求）
    uintptr_t addr = reinterpret_cast<uintptr_t>(dst);
    size_t offset = 0;
    const size_t align_bytes = 32; // 最严格对齐要求
    while (offset < count && (addr & (align_bytes - 1)) != 0) {
        dst[offset] = value;
        ++offset;
        addr += sizeof(uint32_t);
    }

    // 调用 SIMD 实现处理对齐部分及剩余元素
    size_t remaining = count - offset;
    if (remaining > 0) {
        s_optimalFunc(dst + offset, value, remaining);
    }
}

}  // namespace runtime
}  // namespace cce
