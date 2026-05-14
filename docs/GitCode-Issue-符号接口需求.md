# GitCode Issue: 对标 CUDA Runtime API 设备全局变量符号接口

## Issue 信息

| 字段 | 值 |
|------|-----|
| **Title** | [Requirement|需求建议]: 对标 CUDA Runtime API 设备全局变量符号接口 |
| **Labels** | requirement |

---

## Background（背景信息）

当前 CANN Runtime 缺少对标 CUDA 的设备全局变量符号接口，用户无法查询/操作设备端全局变量（对标 CUDA `__device__` 全局变量，使用 `__gm__` 修饰）。

CUDA 通过 `__cudaRegisterVar` 注册设备全局变量符号映射关系，用户可通过符号名操作设备端内存，无需手动管理地址。

### 功能缺口对比

| CUDA 接口 | CANN 对应接口 | 状态 | 说明 |
|----------|--------------|------|------|
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` | ✅ 已存在 | 加载二进制 |
| `__cudaRegisterFunction` | `rtFunctionRegister` | ✅ 已存在 | 核函数符号注册 |
| `__cudaRegisterVar` | `rtRegisterVariable` | ✅ 本次新增 | 设备全局变量符号注册 |
| `cudaGetSymbolAddress` | `aclrtGetSymbolAddress` | ✅ 本次新增 | 符号地址查询 |
| `cudaGetSymbolSize` | `aclrtGetSymbolSize` | ✅ 本次新增 | 符号大小查询 |
| `cudaMemcpyFromSymbol` | `aclrtMemcpyFromSymbol` | ✅ 本次新增 | 从符号拷贝（同步） |
| `cudaMemcpyFromSymbolAsync` | `aclrtMemcpyFromSymbolAsync` | ✅ 本次新增 | 从符号拷贝（异步） |
| `cudaMemcpyToSymbol` | `aclrtMemcpyToSymbol` | ✅ 本次新增 | 拷贝到符号（同步） |
| `cudaMemcpyToSymbolAsync` | `aclrtMemcpyToSymbolAsync` | ✅ 本次新增 | 拷贝到符号（异步） |

---

## 需求概述

对标 CUDA Runtime API，提供设备全局变量符号映射表注册、符号地址查询、符号大小查询、符号内存拷贝功能。

**符号分类**：
- **核函数符号**：已通过 `rtFunctionRegister` + `aclrtBinaryGetFunction` 支持
- **设备全局变量符号**：本次新增，通过 `rtRegisterVariable` + `aclrtGetSymbolAddress` 支持

### 新增接口

| 接口 | 功能 | 类型 |
|------|------|------|
| `aclrtGetSymbolAddress` | 获取符号设备地址 | ACL 对外 |
| `aclrtGetSymbolSize` | 获取符号大小 | ACL 对外 |
| `aclrtMemcpyFromSymbol` | 从符号拷贝数据（同步） | ACL 对外 |
| `aclrtMemcpyFromSymbolAsync` | 从符号拷贝数据（异步） | ACL 对外 |
| `aclrtMemcpyToSymbol` | 拷贝数据到符号（同步） | ACL 对外 |
| `aclrtMemcpyToSymbolAsync` | 拷贝数据到符号（异步） | ACL 对外 |
| `rtRegisterVariable` | 注册符号映射关系 | pkg_inc（编译器调用） |

### 接口定义

```c
// 1. 获取符号设备地址
aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr);

// 2. 获取符号大小
aclError aclrtGetSymbolSize(const void *symbol, size_t *size);

// 3. 从符号拷贝数据（同步）
aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol,
    size_t count, size_t offset, aclrtMemcpyKind kind);

// 4. 从符号拷贝数据（异步）
aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax,
    const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);

// 5. 拷贝数据到符号（同步）
aclError aclrtMemcpyToSymbol(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind);

// 6. 拷贝数据到符号（异步）
aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);

// 7. 注册符号映射（pkg_inc，编译器调用）
void rtRegisterVariable(void *binHandle, const void *hostVar,
    const char *deviceVarName, size_t size, uint32_t flags, void *reserve);
```

### 返回值

- `ACL_SUCCESS`: 成功
- `ACL_ERROR_INVALID_PARAM`: 参数非法
- `ACL_ERROR_RT_INVALID_SYMBOL`: 符号未找到（错误码 107043）

---

## 产品支持范围

| 产品 | 是否支持 |
|------|----------|
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

---

## 约束条件

- **适用场景**：异构编译场景（Host & Device 代码混合编译，生成一个可执行文件）
- **支持变量类型**：`__gm__` 修饰的全局变量（对标 CUDA `__device__`）
- **不支持 AICPU 算子全局变量**
- **不支持 GE 入图**
- **不支持 static 修饰的全局变量**
- **多设备约束**：符号地址仅针对当前 Device 有效，不支持跨 Device 使用
- **异步接口约束**：需传入有效 Stream，返回后需流同步才能访问数据
- **Graph 支持**：支持在 aclGraph 中使用异步拷贝接口

---

## 验收标准

- 符号地址查询正确
- 符号大小查询正确
- 符号拷贝数据正确（写入/读取数据一致）
- 异步拷贝在 Stream 中正确执行
- 多符号并发操作不互相干扰
- Binary 销毁后符号自动清理
- ACL 错误码返回正确

---

## Benefit / Necessity（价值/作用）

- **对标 CUDA**：补齐设备全局变量符号接口功能缺口，与现有核函数符号接口互补
- **简化开发**：用户无需手动管理设备地址，直接使用符号名即可操作
- **支持异步**：提供异步拷贝接口，支持多流并行操作
- **自动管理**：符号表生命周期与 Binary 关联，自动清理

---

## Design（设计方案）

详见需求设计文档：`docs/2026-04-28-runtime-symbol-interface-需求设计.md`

### 核心数据结构

```cpp
struct SymbolEntry {
    void *binHandle;              // Binary 指针
    const void *hostVar;          // Host 端影子变量指针（查找键）
    const char *deviceVarName;    // 设备端符号名
    uint32_t deviceSymbolOffset;  // 符号偏移量
    uint32_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 属性标志
};
```

### 架构设计

采用装饰器模式分层实现：

```
Api（接口层） → ApiDecorator → ApiErrorDecorator → ApiImpl → SymbolTable
```

### 文件变更清单

| 文件路径 | 操作类型 | 说明 |
|---------|---------|------|
| `include/external/acl/acl_rt.h` | 修改 | 新增 6 个 ACL 接口声明 |
| `include/external/acl/error_codes/rt_error_codes.h` | 修改 | 新增 ACL_ERROR_RT_INVALID_SYMBOL (107041) |
| `src/acl/aclrt_impl/memory.cpp` | 修改 | 新增 6 个 ACL 符号接口实现 |
| `pkg_inc/runtime/runtime/kernel.h` | 修改 | 新增 rtRegisterVariable 接口声明 |
| `src/runtime/inc/runtime/inner_kernel.h` | 修改 | 新增 rtSymbolLookup 接口声明 |
| `src/runtime/core/inc/internal_error_define.hpp` | 修改 | 新增 RT_ERROR_INVALID_SYMBOL |
| `src/runtime/core/src/kernel/symbol_table.cpp` | 新增 | 符号表管理实现 |
| `src/runtime/core/inc/kernel/symbol_table.h` | 新增 | 符号表头文件 |
| `tests/ut/acl/testcase/acl_runtime_unittest.cpp` | 修改 | 新增 ACL UT 测试 |
| `tests/ut/runtime/runtime/test/rt_utest_symbol.cc` | 新增 | RT UT 测试 |
| `docs/03_api_ref/11-11_设备符号内存操作.md` | 新增 | API 参考文档 |

---

## Status

| 模块 | 状态 |
|------|------|
| 需求设计 | ✅ 完成 |
| 接口设计 | ✅ 完成 |
| 代码实现 | ✅ 完成 |
| UT 测试 | ✅ 完成 |
| API 文档 | ✅ 完成 |
| ST 测试 | 📝 待开发 |

---

## Related Links

- 需求设计文档：`docs/2026-04-28-runtime-symbol-interface-需求设计.md`
- API 参考文档：`docs/03_api_ref/11-11_设备符号内存操作.md`
- 代码分支：`feature/runtime-symbol-interface`