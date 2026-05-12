/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#define private public
#include "kernel.hpp"
#include "program.hpp"
#include "uma_arg_loader.hpp"
#include "raw_device.hpp"
#undef private
#include "runtime.hpp"
#include "api.hpp"
#include "cmodel_driver.h"
#include "thread_local_container.hpp"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "rt_simd_memsetd32.h"

using namespace testing;
using namespace cce::runtime;

// ==================== 朴素实现测试 ====================
TEST(SimdUtilsTest, NaiveImpl) {
    const size_t count = 1024;
    uint32_t* buf = new uint32_t[count];
    uint32_t value = 0xDEADBEEF;
    Memset32_Naive(buf, value, count);
    for (size_t i = 0; i < count; ++i) {
        EXPECT_EQ(buf[i], value);
    }
    delete[] buf;
}

// ==================== AVX2 实现测试（仅在编译器支持且 CPU 支持时运行） ====================
#ifdef __AVX2__
__attribute__((target("avx2")))
static void testAVX2() {
    const size_t count = 1024;
    uint32_t* buf = (uint32_t*)aligned_alloc(32, count * sizeof(uint32_t));
    ASSERT_NE(buf, nullptr);
    uint32_t value = 0x12345678;
    Memset32_AVX2(buf, value, count);
    for (size_t i = 0; i < count; ++i) {
        EXPECT_EQ(buf[i], value);
    }
    free(buf);
}

TEST(SimdUtilsTest, AVX2Impl) {
    testAVX2();
}
#endif

// ==================== AVX-512 实现测试（仅在编译器支持时，CPU 不一定支持，但函数本身有 target 属性） ====================
#ifdef __AVX512F__
__attribute__((target("avx512f")))
static void testAVX512() {
    const size_t count = 1024;
    uint32_t* buf = (uint32_t*)aligned_alloc(64, count * sizeof(uint32_t));
    ASSERT_NE(buf, nullptr);
    uint32_t value = 0xAABBCCDD;
    Memset32_AVX512(buf, value, count);
    for (size_t i = 0; i < count; ++i) {
        EXPECT_EQ(buf[i], value);
    }
    free(buf);
}

TEST(SimdUtilsTest, AVX512Impl) {
    testAVX512();
}
#endif

// ==================== NEON 实现测试（ARM） ====================
#ifdef __ARM_NEON
TEST(SimdUtilsTest, NEONImpl) {
    const size_t count = 1024;
    uint32_t* buf = new uint32_t[count];
    uint32_t value = 0x87654321;
    Memset32_NEON(buf, value, count);
    for (size_t i = 0; i < count; ++i) {
        EXPECT_EQ(buf[i], value);
    }
    delete[] buf;
}
#endif

// ==================== GetOptimalMemset32Func 运行时选择器测试 ====================
// 注意：此测试在支持 AVX-512 的 CPU 上会返回 AVX512 函数指针，在 AVX2 上返回 AVX2，否则返回 Naive
TEST(SimdUtilsTest, GetOptimalMemset32Func) {
    auto func = GetOptimalMemset32Func();
    EXPECT_NE(func, nullptr);
    // 简单调用验证不崩溃
    uint32_t testBuf[8] = {0};
    func(testBuf, 0x5555AAAA, 8);
    for (int i = 0; i < 8; ++i) {
        EXPECT_EQ(testBuf[i], 0x5555AAAA);
    }
}

// ==================== MemsetD32Optimized 对齐与边界测试 ====================
TEST(SimdUtilsTest, OptimizedZeroCount) {
    uint32_t buf[16] = {0};
    MemsetD32Optimized(buf, 0xDEADBEEF, 0);
    EXPECT_EQ(buf[0], 0);
}

TEST(SimdUtilsTest, OptimizedAlignedAddress) {
    const size_t count = 1024;
    uint32_t* buf = (uint32_t*)aligned_alloc(32, count * sizeof(uint32_t));
    ASSERT_NE(buf, nullptr);
    uint32_t value = 0xCAFEBABE;
    MemsetD32Optimized(buf, value, count);
    for (size_t i = 0; i < count; ++i) {
        EXPECT_EQ(buf[i], value);
    }
    free(buf);
}

TEST(SimdUtilsTest, OptimizedUnalignedAddress) {
    const size_t count = 1024;
    size_t extra = 2; // 偏移 2 字节，使地址非 4 字节？注意 4 字节对齐检查是在上层 ACL 层做的，但底层 SIMD 函数也支持非对齐。
    // 但为了测试对齐前缀逻辑，我们故意让地址非 32 字节对齐（但保持 4 字节对齐以满足 ACL 要求）。
    uint32_t* alignedBuf = (uint32_t*)aligned_alloc(32, (count + 2) * sizeof(uint32_t));
    ASSERT_NE(alignedBuf, nullptr);
    // 偏移 1 个 uint32_t 使地址成为 2*4=8 字节对齐偏移，不是 32 的倍数
    uint32_t* unaligned = alignedBuf + 1;
    // 确保剩余空间足够
    size_t usableCount = count;
    if (reinterpret_cast<uintptr_t>(unaligned) % 32 != 0) {
        usableCount = count;
    }
    uint32_t value = 0x12345678;
    MemsetD32Optimized(unaligned, value, usableCount);
    for (size_t i = 0; i < usableCount; ++i) {
        EXPECT_EQ(unaligned[i], value);
    }
    free(alignedBuf);
}

TEST(SimdUtilsTest, OptimizedVariousCounts) {
    // 测试各种 count，包括小于 8、介于 8 和 16 之间等，确保尾部逻辑正确
    std::vector<size_t> testCounts = {1, 3, 4, 5, 7, 8, 9, 12, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 1023, 1024};
    uint32_t* buf = (uint32_t*)aligned_alloc(32, 2048 * sizeof(uint32_t));
    ASSERT_NE(buf, nullptr);
    for (size_t count : testCounts) {
        uint32_t value = static_cast<uint32_t>(count) | 0xAAAA0000;
        MemsetD32Optimized(buf, value, count);
        for (size_t i = 0; i < count; ++i) {
            EXPECT_EQ(buf[i], value) << "Failed at count=" << count << ", index=" << i;
        }
    }
    free(buf);
}

// ==================== CPU 特性检测函数调用测试 ====================
TEST(SimdUtilsTest, CpuSupportsAVX2) {
    int ret = CpuSupportsAVX2();
    EXPECT_TRUE(ret == 0 || ret == 1);
}

#ifdef __x86_64__
TEST(SimdUtilsTest, CpuSupportsAVX512F) {
    int ret = CpuSupportsAVX512F();
    EXPECT_TRUE(ret == 0 || ret == 1);
}
#endif



