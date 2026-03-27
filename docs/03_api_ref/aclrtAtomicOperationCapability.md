# aclrtAtomicOperationCapability

```cpp
typedef enum aclrtAtomicOperationCapability {
    ACL_RT_ATOMIC_CAPABILITY_SIGNED = 1U << 0,      // 支持带符号整数原子操作
    ACL_RT_ATOMIC_CAPABILITY_UNSIGNED = 1U << 1,    // 支持无符号整数原子操作
    ACL_RT_ATOMIC_CAPABILITY_REDUCATION = 1U << 2,  // 支持Reduction原子操作
    ACL_RT_ATOMIC_CAPABILITY_SCALAR8 = 1U << 3,     // 支持8位标量原子操作
    ACL_RT_ATOMIC_CAPABILITY_SCALAR16 = 1U << 4,    // 支持16位标量原子操作
    ACL_RT_ATOMIC_CAPABILITY_SCALAR32 = 1U << 5,    // 支持32位标量原子操作
    ACL_RT_ATOMIC_CAPABILITY_SCALAR64 = 1U << 6,    // 支持64位标量原子操作
    ACL_RT_ATOMIC_CAPABILITY_SCALAR128 = 1U << 7,   // 支持128位标量原子操作
    ACL_RT_ATOMIC_CAPABILITY_VECTOR32X4 = 1U << 8,  // 支持32位x4向量原子操作
} aclrtAtomicOperationCapability;
```
