// rt_simd_utils.h
#ifndef RT_SIMD_UTILS_H
#define RT_SIMD_UTILS_H

#include <cstddef>
#include <cstdint>

namespace rt {
namespace simd {

// SIMD填充函数指针类型
using MemsetD32Func = void (*)(uint32_t*, uint32_t, size_t);

/**
 * @brief 获取当前CPU支持的最优memset32函数
 * @return 函数指针，指向最优实现的memset32函数
 */
MemsetD32Func GetOptimalMemsetD32Func();

/**
 * @brief 优化的32位内存填充函数（自动处理对齐和SIMD选择）
 * @param dst 目标内存地址（按uint32_t*解释）
 * @param value 要填充的32位值
 * @param count 要填充的32位元素数量
 */
void MemsetD32Optimized(uint32_t* dst, uint32_t value, size_t count);

} // namespace simd
} // namespace rt

#endif // RT_SIMD_UTILS_H