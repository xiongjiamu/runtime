# aclrtMemcpy C++ API 封装设计文档

## 一、背景

参考 Issue #428 的 C++ API 封装原则，对 `aclrtMemcpy` 接口进行整改。

## 二、封装原则

1. **函数重载 + 默认语义** - API 更简洁，隐藏底层复杂接口
2. **类型安全** - 模板封装避免手动 cast，减少类型错误
3. **inline 雈成本抽象** - 性能无损
4. **向后兼容 + 向前扩展** - 保持 C ABI 稳定

## 三、接口整改方案

### 3.1 原 C API

```c
aclError aclrtMemcpy(void *dst, size_t destMax, const void *src, size_t count, aclrtMemcpyKind kind);
aclError aclrtMemcpyAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtMemcpyKind kind, aclrtStream stream);
```

### 3.2 C++ 封装 API

| 封装类型 | API | 说明 |
|----------|-----|------|
| 简化函数 | `aclrtMemcpyH2D(dst, destMax, src, count)` | Host to Device |
| 简化函数 | `aclrtMemcpyD2H(dst, destMax, src, count)` | Device to Host |
| 简化函数 | `aclrtMemcpyH2H(dst, destMax, src, count)` | Host to Host |
| 简化函数 | `aclrtMemcpyD2D(dst, destMax, src, count)` | Device to Device |
| 模板函数 | `aclrtMemcpy<kind>(dst, destMax, src, count)` | 模板参数指定 kind |
| 类型安全模板 | `aclrtMemcpy<T>(dst, destMax, src, count, kind)` | 自动计算字节大小 |
| 类型安全简化 | `aclrtMemcpyH2D<T>(dst, destMax, src, count)` | 类型安全 Host to Device |

### 3.3 Async 版本

同样提供对应的 Async 版本：
- `aclrtMemcpyH2DAsync`
- `aclrtMemcpyD2HAsync`
- `aclrtMemcpyH2HAsync`
- `aclrtMemcpyD2DAsync`
- `aclrtMemcpyAsync<kind>`
- `aclrtMemcpyAsync<T>(dst, destMax, src, count, kind, stream)`
- `aclrtMemcpyH2DAsync<T>`, etc.

## 四、示例代码

### 4.1 基本使用

```cpp
// C API
aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_DEVICE);

// C++ 简化 API
acl::aclrtMemcpyH2D(dst, destMax, src, count);

// C++ 模板 API
acl::aclrtMemcpy<ACL_MEMCPY_HOST_TO_DEVICE>(dst, destMax, src, count);
```

### 4.2 类型安全使用

```cpp
// C API - 需手动计算字节大小
int data[100];
aclrtMemcpy(dst, destMax * sizeof(int), src, 100 * sizeof(int), ACL_MEMCPY_HOST_TO_DEVICE);

// C++ 模板 API - 自动计算字节大小
int data[100];
acl::aclrtMemcpyH2D(dst, destMax, src, 100);  // count 是元素个数，自动乘 sizeof(int)
```

### 4.3 Async 使用

```cpp
// C++ Async 简化 API
acl::aclrtMemcpyH2DAsync(dst, destMax, src, count, stream);

// C++ Async 模板 API
acl::aclrtMemcpyH2DAsync<int>(dst, destMax, src, 100, stream);
```

## 五、实现文件

封装实现在 `include/external/acl/acl_rt_cxx.h` 文件中，通过 `namespace acl` 和 `#if defined(__cplusplus)` 条件编译，确保：
- C 代码继续使用原 API
- C++ 代码通过 `acl::` 命名空间使用封装版本
- inline 函数零成本抽象
- ABI 完全兼容

## 六、单元测试

单元测试位于 `tests/ut/acl/testcase/acl_rt_memcpy_cxx_unittest.cpp`。

## 七、注意事项

1. 所有封装函数使用 `static __inline__` 确保零成本抽象
2. 模板版本 `count` 参数表示元素个数，自动乘 `sizeof(T)`
3. 非模板版本 `count` 参数仍为字节大小
4. 保持与原 C API 的 ABI 兼容性
5. 新增头文件不修改原有 C API 定义