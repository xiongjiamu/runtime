# aclrtAtomicOperation

```cpp
typedef enum aclrtAtomicOperation {
    ACL_RT_ATOMIC_OPERATION_INTEGER_ADD = 0,         // 整数加法原子操作
    ACL_RT_ATOMIC_OPERATION_INTEGER_MIN = 1,         // 整数最小值原子操作
    ACL_RT_ATOMIC_OPERATION_INTEGER_MAX = 2,         // 整数最大值原子操作
    ACL_RT_ATOMIC_OPERATION_INTEGER_INCREMENT = 3,   // 整数自增原子操作
    ACL_RT_ATOMIC_OPERATION_INTEGER_DECREMENT = 4,   // 整数自减原子操作
    ACL_RT_ATOMIC_OPERATION_AND = 5,                 // 按位与原子操作
    ACL_RT_ATOMIC_OPERATION_OR = 6,                  // 按位或原子操作
    ACL_RT_ATOMIC_OPERATION_XOR = 7,                 // 按位异或原子操作
    ACL_RT_ATOMIC_OPERATION_EXCHANGE = 8,            // 交换原子操作
    ACL_RT_ATOMIC_OPERATION_CAS = 9,                 // 比较并交换(CAS)原子操作
    ACL_RT_ATOMIC_OPERATION_FLOAT_ADD = 10,          // 浮点型加法原子操作
    ACL_RT_ATOMIC_OPERATION_FLOAT_MIN = 11,          // 浮点型最小值原子操作
    ACL_RT_ATOMIC_OPERATION_FLOAT_MAX = 12,          // 浮点型最大值原子操作

    ACL_RT_ATOMIC_OPERATION_DMA_ADD = 30,            // DMA加法原子操作
    ACL_RT_ATOMIC_OPERATION_DMA_MIN = 31,            // DMA最小值原子操作
    ACL_RT_ATOMIC_OPERATION_DMA_MAX = 32,            // DMA最大值原子操作

    ACL_RT_ATOMIC_OPERATION_SIMD_SCALAR_ADD = 40,    // SIMD标量加法原子操作
    ACL_RT_ATOMIC_OPERATION_SIMD_SCALAR_MIN = 41,    // SIMD标量最小值原子操作
    ACL_RT_ATOMIC_OPERATION_SIMD_SCALAR_MAX = 42,    // SIMD标量最大值原子操作
    ACL_RT_ATOMIC_OPERATION_SIMD_SCALAR_CAS = 43,    // SIMD标量比较并交换原子操作
    ACL_RT_ATOMIC_OPERATION_SIMD_SCALAR_EXCH = 44,   // SIMD标量交换原子操作
} aclrtAtomicOperation;
```
