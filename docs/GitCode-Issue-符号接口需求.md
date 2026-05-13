# GitCode Issue: 对标 CUDA Runtime API GM全局变量符号接口

## Issue 信息

| 字段 | 值 |
|------|-----|
| **Title** | [Requirement|需求建议]: 对标 CUDA Runtime API GM全局变量符号接口 |
| **Labels** | requirement |

---

### Backgroud（背景信息）

## 需求概述

对标 CUDA Runtime API，提供 GM全局变量符号映射表注册、符号地址查询、符号大小查询、符号内存拷贝功能。

**符号分类**：
- **核函数符号**：已通过 `rtFunctionRegister` + `aclrtBinaryGetFunction` 支持
- **GM全局变量符号**：本次新增，通过 `rtRegisterVariable` + `aclrtGetSymbolAddress` 支持

## 需求背景

当前 CANN Runtime 缺少对标 CUDA 的 GM全局变量符号接口，用户无法查询/操作设备端全局变量（对标 CUDA `__device__` 全局变量，使用 `__gm__` 修饰）。

CUDA 通过 `__cudaRegisterVar` 注册 GM全局变量符号映射关系，用户可通过符号名操作设备端内存，无需手动管理地址。

**功能缺口对比**：

| CUDA 接口 | CANN 对应接口 | 状态 | 说明 |
|----------|--------------|------|------|
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` | ✅ 已存在 | 加载二进制 |
| `__cudaRegisterFunction` | `rtFunctionRegister` | ✅ 已存在 | 核函数符号注册 |
| `__cudaRegisterVar` | `rtRegisterVariable` | ❌ 本次新增 | GM全局变量符号注册 |
| `cudaGetSymbolAddress` | `aclrtGetSymbolAddress` | ❌ 本次新增 | GM全局变量符号地址查询 |
| `cudaGetSymbolSize` | `aclrtGetSymbolSize` | ❌ 本次新增 | GM全局变量符号大小查询 |
| `cudaMemcpyFromSymbol` | `aclrtMemcpyFromSymbol` | ❌ 本次新增 | 从GM全局变量符号拷贝 |
| `cudaMemcpyFromSymbolAsync` | `aclrtMemcpyFromSymbolAsync` | ❌ 本次新增 | 从GM全局变量符号异步拷贝 |
| `cudaMemcpyToSymbol` | `aclrtMemcpyToSymbol` | ❌ 本次新增 | 拷贝到GM全局变量符号 |
| `cudaMemcpyToSymbolAsync` | `aclrtMemcpyToSymbolAsync` | ❌ 本次新增 | 拷贝到GM全局变量符号异步 |

### 新增接口

| 接口 | 功能 | 类型 |
|------|------|------|
| `aclrtGetSymbolAddress` | 获取符号设备地址 | ACL 对外 |
| `aclrtGetSymbolSize` | 获取符号大小 | ACL 对外 |
| `aclrtMemcpyFromSymbol` | 从符号拷贝数据（同步） | ACL 对外 |
| `aclrtMemcpyFromSymbolAsync` | 从符号拷贝数据（异步） | ACL 对外 |
| `aclrtMemcpyToSymbol` | 拷贝数据到GM全局变量符号（同步） | ACL 对外 |
| `aclrtMemcpyToSymbolAsync` | 拷贝数据到GM全局变量符号（异步） | ACL 对外 |
| `rtRegisterVariable` | 注册GM全局变量符号映射关系 | pkg_inc（编译器调用） |

### 接口定义

```c
// 1. 获取GM全局变量符号设备地址
aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr);

// 2. 获取GM全局变量符号大小
aclError aclrtGetSymbolSize(const void *symbol, size_t *size);

// 3. 从GM全局变量符号拷贝数据（同步）
aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol,
    size_t count, size_t offset, aclrtMemcpyKind kind);

// 4. 从GM全局变量符号拷贝数据（异步）
aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax,
    const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);

// 5. 拷贝数据到GM全局变量符号（同步）
aclError aclrtMemcpyToSymbol(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind);

// 6. 拷贝数据到GM全局变量符号（异步）
aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);

// 7. 注册GM全局变量符号映射（pkg_inc，编译器调用）
void rtRegisterVariable(void *binHandle, const void *hostVar,
    const char *deviceVarName, size_t size, uint32_t flags, void *reserve);
```

### 参数说明

**aclrtGetSymbolAddress**：

| 参数名 | 输入/输出 | 说明 |
|--------|-----------|------|
| symbol | 输入 | 设备符号引用（host端影子变量指针） |
| devPtr | 输出 | 设备符号地址 |

**aclrtMemcpyToSymbol**：

| 参数名 | 输入/输出 | 说明 |
|--------|-----------|------|
| symbol | 输入 | 设备符号引用 |
| src | 输入 | 源数据地址 |
| count | 输入 | 拷贝字节数 |
| offset | 输入 | 符号偏移量 |
| kind | 输入 | 拷贝类型（仅支持 HOST_TO_DEVICE） |
| stream | 输入 | 异步流（仅异步接口） |

### 返回值

- `ACL_SUCCESS`: 成功
- `ACL_ERROR_INVALID_PARAM`: 参数非法
- `ACL_ERROR_RT_INVALID_SYMBOL`: 符号未找到（新增错误码 107041）
- `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`: 当前设备不支持

**对外用户错误码**（复用现有 EE1011）：

符号未找到场景复用 EE1011，使用 `COND_RETURN_AND_MSG_OUTER` 输出，通过 Reason 字段区分具体错误原因。

EE1011 输出示例：
```
EE1011: aclrtGetSymbolAddress failed. Value 0x00401000 for parameter symbol is invalid. Reason: symbol not found in registered table.
Possible Cause: N/A
Solution: 1.Check the input parameter range of the function. 2.Check the function invocation relationship.
```

### 产品支持范围

- Ascend 310P（910B）
- Ascend A2（910B）
- Ascend A3（910C）
- Ascend A5（910D）

## 约束条件

- **适用场景**：异构编译&单体程序（Host & Device 混合编译，生成一个 .o 文件）
- **支持变量类型**：`__gm__` 修饰的全局变量（对标 CUDA `__device__`），包括基础类型、数组、结构体、函数指针
- **不支持 AICPU 算子全局变量**
- **不支持 GE 入图**
- **不支持 static 修饰的全局变量**
- **多设备约束**：符号地址查询和拷贝仅针对当前 device，不支持跨 device 使用
- **异步接口约束**：需传入有效 stream，返回后需流同步才能访问数据
- **Graph 支持**：支持在 aclgraph 中使用异步拷贝接口

## 验收标准

- 符号地址查询正确：`devPtr == baseAddr + offset`
- 符号大小查询正确：返回注册时的 size
- 符号拷贝数据正确：写入/读取数据一致
- 异步拷贝在 Stream 中正确执行
- 多 GM全局变量符号并发操作不互相干扰
- Binary 销毁后 GM全局变量符号自动清理
- ACL 错误码返回正确：`ACL_ERROR_RT_INVALID_SYMBOL == 107041`
- 对外用户错误码输出正确：GM全局变量符号未找到输出 EE1011，Reason 包含 "symbol not found"

### Origin（信息来源）

runtime

### Benefit / Necessity （价值/作用）

- **对标 CUDA**：补齐 GM全局变量符号接口功能缺口，与现有核函数符号接口互补
- **简化开发**：用户无需手动管理设备地址，直接使用 GM全局变量符号名即可操作
- **支持异步**：提供异步拷贝接口，支持多流并行操作
- **自动管理**：GM全局变量符号表生命周期与 Binary 关联，自动清理

### Design（设计方案）

详见需求设计文档：`docs/2026-04-28-runtime-symbol-interface-需求设计.md`

#### 核心数据结构

```cpp
struct SymbolEntry {
    void *binHandle;              // Program 指针
    const void *hostVar;          // host端 GM全局变量符号指针（查找键）
    const char *deviceVarName;    // 设备端 GM全局变量符号名
    uint32_t deviceSymbolOffset;  // GM全局变量符号偏移量
    uint32_t deviceSymbolSize;    // GM全局变量符号大小
    uint32_t flags;               // 属性标志
};
```

#### 关键流程

1. **注册**：编译器调用 `rtRegisterVariable`，建立 `hostVar → GM全局变量符号offset` 映射
2. **查询**：`Lookup(hostVar)` → `GetBinAlignBaseAddr(deviceId)` → 计算 GM全局变量符号 `devAddr`
3. **拷贝**：查询 GM全局变量符号地址 + `rtMemcpy`（同步）或 `rtMemcpyAsync`（异步）
4. **清理**：`Program::~Program()` 调用 `RemoveByBinHandle` 清理 GM全局变量符号表

#### 文件变更清单

| 文件路径 | 操作类型 | 说明 |
|---------|---------|------|
| `include/external/acl/acl_rt.h` | 修改 | 新增 6 个 ACL 接口声明 |
| `include/external/acl/error_codes/rt_error_codes.h` | 修改 | 新增 ACL_ERROR_RT_INVALID_SYMBOL (107041) |
| `src/acl/aclrt_impl/memory.cpp` | 修改 | 新增 6 个 ACL 符号接口实现 |
| `pkg_inc/runtime/runtime/kernel.h` | 修改 | 新增 rtRegisterVariable 接口声明（pkg_inc） |
| `src/inc/runtime/inner_kernel.h` | 修改 | 新增 rtSymbolLookup 接口声明（内部接口） |
| `src/runtime/core/inc/internal_error_define.hpp` | 修改 | 新增 RT_ERROR_INVALID_SYMBOL (0x07090008) |
| `src/runtime/api/api_c.cc` | 修改 | 新增 rtRegisterVariable 和 rtSymbolLookup 实现 |
| `src/runtime/core/src/api_impl/errcode_manage.cc` | 修改 | 添加错误码映射 |
| `src/runtime/core/src/symbol/symbol_table.cpp` | 新增 | GM全局变量符号表管理 |
| `src/runtime/core/src/kernel/program.cc` | 修改 | 析构时清理 GM全局变量符号表 |

---

## Status

| 模块 | 状态 |
|------|------|
| 需求设计 | ✅ 完成 |
| 接口设计 | ✅ 完成 |
| 代码实现 | 📝 待开发 |
| UT 测试 | 📝 待开发 |
| ST 测试 | 📝 待开发 |