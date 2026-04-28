# 对标 CUDA Runtime API 符号接口设计方案

## 1. 需求背景与相关功能总结

### 1.1 需求背景

对标 CUDA Runtime API，提供符号地址查询、符号大小查询、符号内存拷贝功能。CUDA 通过 `__cudaRegisterFatBinary` 和 `__cudaRegisterVar` 注册符号映射关系，用户可通过 `cudaGetSymbolAddress`、`cudaGetSymbolSize`、`cudaMemcpyFromSymbol`、`cudaMemcpyToSymbol` 等接口操作设备端符号。

### 1.2 新增接口列表

| 接口名称 | 功能描述 | 对标 CUDA 接口 |
|---------|---------|---------------|
| `aclrtGetSymbolAddress` | 获取符号设备地址 | `cudaGetSymbolAddress` |
| `aclrtGetSymbolSize` | 获取符号大小 | `cudaGetSymbolSize` |
| `aclrtMemcpyFromSymbol` | 从符号拷贝数据 | `cudaMemcpyFromSymbol` |
| `aclrtMemcpyFromSymbolAsync` | 异步从符号拷贝数据 | `cudaMemcpyFromSymbolAsync` |
| `aclrtMemcpyToSymbol` | 拷贝数据到符号 | `cudaMemcpyToSymbol` |
| `aclrtMemcpyToSymbolAsync` | 异步拷贝数据到符号 | `cudaMemcpyToSymbolAsync` |
| `rtRegisterVariable` | 注册符号映射关系（pkg_inc） | `__cudaRegisterVar` |

## 2. ACL 对外接口与 RT 内部接口设计

### 2.1 ACL 对外接口声明

```c
// include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 获取设备符号地址
 * @param symbol [IN] host 符号指针（host侧影子变量指针）
 * @param devPtr [OUT] 设备符号地址指针
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr);

/**
 * @ingroup AscendCL
 * @brief 获取设备符号大小
 * @param symbol [IN] host 符号指针
 * @param size [OUT] 符号大小
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolSize(const void *symbol, size_t *size);

/**
 * @ingroup AscendCL
 * @brief 从设备符号拷贝数据到目标地址
 * @param dst [IN] 目标地址
 * @param dstMax [IN] 目标内存最大大小
 * @param symbol [IN] host 符号指针
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型，复用 aclrtMemcpyKind
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol,
                                                    size_t count, size_t offset, aclrtMemcpyKind kind);

/**
 * @ingroup AscendCL
 * @brief 异步从设备符号拷贝数据到目标地址
 * @param dst [IN] 目标地址
 * @param dstMax [IN] 目标内存最大大小
 * @param symbol [IN] host 符号指针
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @param stream [IN] 流
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax, const void *symbol,
                                                         size_t count, size_t offset, aclrtMemcpyKind kind,
                                                         aclrtStream stream);

/**
 * @ingroup AscendCL
 * @brief 拷贝数据到设备符号
 * @param symbol [IN] host 符号指针
 * @param src [IN] 源地址
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbol(const void *symbol, const void *src,
                                                  size_t count, size_t offset, aclrtMemcpyKind kind);

/**
 * @ingroup AscendCL
 * @brief 异步拷贝数据到设备符号
 * @param symbol [IN] host 符号指针
 * @param src [IN] 源地址
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @param stream [IN] 流
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src,
                                                       size_t count, size_t offset, aclrtMemcpyKind kind,
                                                       aclrtStream stream);
```

### 2.2 RT 内部接口声明（pkg_inc）

```c
// src/runtime/inc/runtime/rt_inner_symbols.h（新增文件）

/**
 * @brief 注册变量符号映射关系
 * @param binHandle [IN] binary handle（Program 指针）
 * @param hostVar [IN] host 符号指针
 * @param deviceVarName [IN] 设备符号名称
 * @param size [IN] 符号大小
 * @param flags [IN] 符号属性标志
 * @param reserve [IN] 保留参数
 */
void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
                        size_t size, uint32_t flags, void *reserve);

// flags 定义
#define RT_VAR_FLAG_EXT    0x01U  // bit0: external symbol
#define RT_VAR_FLAG_GLOBAL 0x02U  // bit1: global symbol
```

### 2.3 RT 内部符号查询接口

```c
// src/runtime/inc/runtime/rt_inner_symbols.h

/**
 * @brief 根据 host 符号指针查找符号信息
 * @param hostVar [IN] host 符号指针
 * @param symbolInfo [OUT] 符号信息结构体
 * @retval RT_ERROR_NONE 成功
 * @retval RT_ERROR_SYMBOL_NOT_FOUND 符号未找到
 */
rtError_t rtSymbolLookup(const void *hostVar, rtSymbolInfo_t *symbolInfo);

/**
 * @brief 符号信息结构体
 */
typedef struct rtSymbolInfo {
    void *binHandle;        // binary handle
    const char *deviceVarName;  // 设备符号名称
    uint64_t deviceSymbolOffset; // 设备符号偏移量
    uint64_t deviceSymbolSize;   // 设备符号大小
    uint32_t flags;         // 符号属性标志
} rtSymbolInfo_t;
```

## 3. 分层实现设计

### 3.1 架构分层

```
┌─────────────────────────────────────────────────────────┐
│                    ACL 对外接口层                         │
│  aclrtGetSymbolAddress / aclrtMemcpyFromSymbol 等        │
├─────────────────────────────────────────────────────────┤
│                    ACL impl 实现层                        │
│  aclrtGetSymbolAddressImpl / aclrtMemcpyFromSymbolImpl   │
│  (参数校验 + profiling + RT 调用)                         │
├─────────────────────────────────────────────────────────┤
│                    RT 符号管理层                          │
│  SymbolTable / rtRegisterVariable / rtSymbolLookup       │
├─────────────────────────────────────────────────────────┤
│                    RT 核心实现层                          │
│  Program::baseAddrAlign_[deviceId] + SymbolOffset        │
│  MemCopySync / MemcpyAsync                               │
└─────────────────────────────────────────────────────────┘
```

### 3.2 符号表数据结构

```cpp
// src/runtime/core/inc/symbol/symbol_table.hpp（新增文件）

namespace cce {
namespace runtime {

// 符号注册信息
struct SymbolEntry {
    void *binHandle;              // Program 指针
    const void *hostVar;          // host 符号指针（键）
    std::string deviceVarName;    // 设备符号名称
    uint64_t deviceSymbolOffset;  // 设备符号偏移量（从 Program::SymbolOffset 获取）
    uint64_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 符号属性标志
};

// 符号表管理类（单例）
class SymbolTable : public NoCopy {
public:
    static SymbolTable *Instance();

    // 注册符号
    rtError_t Register(void *binHandle, const void *hostVar, const char *deviceVarName,
                       size_t size, uint32_t flags);

    // 查找符号
    rtError_t Lookup(const void *hostVar, SymbolEntry **entry);

    // 获取符号设备地址
    rtError_t GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr);

    // 获取符号大小
    rtError_t GetSize(const void *hostVar, size_t *size);

    // 移除符号（Program 销毁时调用）
    void RemoveByBinHandle(void *binHandle);

private:
    SymbolTable() = default;
    ~SymbolTable() = default;

    std::map<const void *, SymbolEntry> symbolMap_;  // hostVar -> SymbolEntry
    std::mutex mutex_;
};

} // namespace runtime
} // namespace cce
```

### 3.3 数据流程

#### 3.3.1 符号注册流程

```
编译器生成注册代码
    │
    ▼
rtRegisterVariable(binHandle, hostVar, deviceVarName, size, flags, reserve)
    │
    ▼
SymbolTable::Register()
    │
    ├─► 根据 binHandle 获取 Program
    ├─► Program::SymbolOffset(deviceVarName, length) 获取偏移量
    ├─► 创建 SymbolEntry 存入 symbolMap_
    │
    ▼
返回
```

#### 3.3.2 符号地址查询流程

```
aclrtGetSymbolAddress(symbol, &devPtr)
    │
    ▼
aclrtGetSymbolAddressImpl(symbol, &devPtr)
    │
    ├─► ACL_REQUIRES_NOT_NULL(symbol)
    ├─► ACL_REQUIRES_NOT_NULL(devPtr)
    ├─► ACL_PROFILING_REG(AclrtGetSymbolAddress)
    │
    ▼
rtSymbolLookup(hostVar, &symbolInfo)
    │
    ▼
SymbolTable::Lookup(hostVar, &entry)
    │
    ├─► 从 symbolMap_ 查找 entry
    ├─► 获取当前 deviceId
    ├─► Program *prog = (Program *)entry->binHandle
    ├─► void *baseAddr = prog->GetBinAlignBaseAddr(deviceId)
    ├─► *devPtr = baseAddr + entry->deviceSymbolOffset
    │
    ▼
返回结果
```

#### 3.3.3 符号内存拷贝流程

```
aclrtMemcpyFromSymbol(dst, dstMax, symbol, count, offset, kind)
    │
    ▼
aclrtMemcpyFromSymbolImpl(...)
    │
    ├─► 参数校验
    ├─► ACL_PROFILING_REG(AclrtMemcpyFromSymbol)
    │
    ▼
rtSymbolLookup(symbol, &symbolInfo)
    │
    ├─► 获取符号设备地址: devAddr = baseAddr + symbolOffset
    ├─► 校验 offset + count <= symbolSize
    │
    ▼
rtMemcpy(dst, dstMax, devAddr + offset, count, kind)
    │
    ▼
返回结果
```

## 4. 参数校验与错误码策略

### 4.1 新增错误码

```c
// include/external/acl/acl_base_rt.h
static const int ACL_ERROR_RT_INVALID_SYMBOL = 100XXX;  // 新增，对标 cudaErrorInvalidSymbol

// src/runtime/inc/common/error_codes.h
static const rtError_t RT_ERROR_SYMBOL_NOT_FOUND = 0xXXXX;  // 新增
```

### 4.2 参数校验规则

| 接口 | 参数 | 校验规则 | 错误码 |
|-----|------|---------|-------|
| `aclrtGetSymbolAddress` | symbol | 非 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolAddress` | devPtr | 非 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolAddress` | symbol | 符号存在 | ACL_ERROR_RT_INVALID_SYMBOL |
| `aclrtGetSymbolSize` | symbol | 非 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtGetSymbolSize` | size | 非 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | dst | 非 NULL | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | dstMax | > 0 且 >= count | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | count | > 0 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | offset + count | <= symbolSize | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyFromSymbol` | kind | 有效范围 | ACL_ERROR_INVALID_PARAM |
| `aclrtMemcpyToSymbol` | src | 非 NULL | ACL_ERROR_INVALID_PARAM |
| 其他参数 | 同上 | | |

### 4.3 校验实现位置

- **ACL 层**：`aclrtXXXImpl` 函数中使用 `ACL_REQUIRES_*` 宏
- **RT 层**：`ApiErrorDecorator` 中实现完整校验逻辑

## 5. 芯片差异与特性开关设计

**无芯片差异，无需特性开关**。

符号功能为通用内存管理功能，不涉及芯片特定行为。

## 6. 类型与枚举设计

### 6.1 复用现有类型

- `aclError`：返回值类型
- `aclrtMemcpyKind`：拷贝方向枚举（完全复用）
- `aclrtStream`：流句柄类型

### 6.2 新增类型

```c
// RT 内部类型（pkg_inc）
typedef struct rtSymbolInfo {
    void *binHandle;
    const char *deviceVarName;
    uint64_t deviceSymbolOffset;
    uint64_t deviceSymbolSize;
    uint32_t flags;
} rtSymbolInfo_t;

// flags 宏定义
#define RT_VAR_FLAG_EXT    0x01U
#define RT_VAR_FLAG_GLOBAL 0x02U
```

## 7. 风险与待确认项

### 7.1 待确认项

| 序号 | 待确认项 | 建议方案 | 状态 |
|-----|---------|---------|-----|
| 1 | `rtRegisterVariable` 是否需要在 `Program` 销毁时自动清理？ | 是，在 `DevBinaryUnRegister` 时调用 `SymbolTable::RemoveByBinHandle` | 待确认 |
| 2 | 符号表是否需要跨进程共享？ | 不需要，进程内管理 | 待确认 |
| 3 | 错误码编号分配 | 需要确认具体编号 | 待分配 |

### 7.2 风险分析

| 风险项 | 影响 | 缓解措施 |
|-------|-----|---------|
| 符号表并发访问 | 数据竞争 | 使用 mutex 保护 |
| Program 销毁后符号引用 | UAF | 在 `DevBinaryUnRegister` 时清理符号表 |
| 符号注册时机不确定 | lazy load 问题 | 在 `Program::Load2Device` 时更新 deviceSymbolOffset |

## 8. 拟修改文件列表

### 8.1 新增文件

| 文件路径 | 说明 |
|---------|-----|
| `src/runtime/core/inc/symbol/symbol_table.hpp` | 符号表管理类头文件 |
| `src/runtime/core/src/symbol/symbol_table.cpp` | 符号表管理类实现 |
| `src/runtime/inc/runtime/rt_inner_symbols.h` | RT 符号接口头文件 |
| `src/runtime/api/api_c_symbol.cc` | RT C 层符号接口实现 |

### 8.2 修改文件

| 文件路径 | 修改内容 |
|---------|---------|
| `include/external/acl/acl_rt.h` | 新增 6 个 ACL 接口声明 |
| `include/external/acl/acl_base_rt.h` | 新增 `ACL_ERROR_RT_INVALID_SYMBOL` 错误码 |
| `src/acl/aclrt_impl/acl_rt_wrapper.h` | `ACL_RT_FUNC_MAP` 中注册新接口 |
| `src/acl/aclrt_impl/symbol.cpp` | 新增 ACL impl 实现（新增文件） |
| `src/acl/common/prof_reporter.h` | 新增 profiling 枚举值 |
| `src/runtime/core/inc/runtime.hpp` | 新增符号管理相关接口 |
| `src/runtime/core/src/runtime.cc` | 符号表初始化和清理 |
| `src/runtime/core/src/api_impl/api_impl.hpp` | 新增符号接口声明 |
| `src/runtime/core/src/api_impl/api_impl.cc` | 符号接口实现 |
| `src/runtime/core/src/api_impl/api_error.hpp` | 新增符号接口声明 |
| `src/runtime/core/src/api_impl/api_error.cc` | 符号接口参数校验 |
| `src/runtime/api/api.hpp` | 新增符号接口虚函数 |
| `src/runtime/api/api_c.cc` | 新增 rtSymbolLookup C 接口 |
| `src/runtime/api/api_c_tiny_stub.cc` | 新增 tiny stub 实现 |
| `src/runtime/inc/common/error_codes.h` | 新增 RT 层错误码 |
| `tests/ut/acl/testcase/acl_runtime_unittest.cpp` | 新增 UT 测试用例 |
| `tests/ut/acl/testcase/compatibility/enum_check.cpp` | 新增枚举兼容性测试（如需要） |
| `tests/ut/runtime/runtime/test/symbol/` | 新增 RT 层 UT |
| `docs/03_api_ref/` | 更新 API 文档 |