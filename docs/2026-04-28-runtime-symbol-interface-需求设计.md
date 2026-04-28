# 【Runtime】符号接口需求分析与详细设计

## 1.1、需求背景&软件功能介绍

本需求对标 CUDA Runtime API，提供符号地址查询、符号大小查询、符号内存拷贝功能。CUDA 通过 `__cudaRegisterFatBinary` 和 `__cudaRegisterVar` 注册符号映射关系，用户可通过 `cudaGetSymbolAddress`、`cudaGetSymbolSize`、`cudaMemcpyFromSymbol`、`cudaMemcpyToSymbol` 等接口操作设备端符号。

**需求来源**：新功能开发，对标 CUDA Runtime API 功能。

**与其他组件的关系**：
- 与编译器组件交互：编译器生成 `rtRegisterVariable` 注册代码
- 与 Program 模块交互：获取设备符号偏移量和基地址
- 与内存模块交互：执行符号内存拷贝操作

**当前状态**：需要新增实现，无已有参考实现。

### CUDA 注册机制对比分析

CUDA Runtime 提供三类注册接口，Ascend Runtime 已有大部分对应实现，本次仅需补齐变量符号注册缺口。

#### CUDA 注册流程

```mermaid
flowchart TD
    subgraph CUDA注册流程
        A[编译器生成fatbin] --> B[__cudaRegisterFatBinary]
        B --> C[返回fatbinHandle]
        C --> D[__cudaRegisterVar<br/>注册变量符号]
        C --> E[__cudaRegisterFunction<br/>注册kernel函数]
        D --> F[符号表]
        E --> G[Kernel表]
    end
```

#### Ascend 与 CUDA 对应关系

| CUDA 接口                   | Ascend 对应接口                                      | 是否需要新增       | 说明                                    |
| ------------------------- | ------------------------------------------------ | ------------ | ------------------------------------- |
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` / `aclrtBinaryLoadFromFile`    | **已存在，无需新增** | 加载 binary，返回 binHandle                |
| `__cudaRegisterFunction`  | `aclrtBinaryGetFunction` + `KernelTable::Lookup` | **已存在，无需新增** | Ascend 采用隐式注册，kernel 在 binary 加载时自动解析 |
| `__cudaRegisterVar`       | `rtRegisterVariable`                             | **本次新增**     | 变量符号注册，为唯一缺口                          |

#### Ascend Kernel 隐式注册机制

Ascend 采用隐式注册模式，不同于 CUDA 的显式注册：

```mermaid
flowchart TD
    subgraph Ascend Kernel获取流程
        A[aclrtBinaryLoad] --> B[返回binHandle]
        B --> C[aclrtBinaryGetFunction<br/>获取kernel handle]
        C --> D[aclrtLaunchKernel<br/>执行kernel]
        Note1[Note: Kernel自动注册到KernelTable]
    end
```

关键差异：
- CUDA 流程：`__cudaRegisterFatBinary → __cudaRegisterFunction → cudaLaunchKernel`（显式三步）
- Ascend 流程：`aclrtBinaryLoad → aclrtBinaryGetFunction → aclrtLaunchKernel`（简化两步）

Ascend 的 kernel 函数在 `aclrtBinaryLoad` 时自动解析 ELF 符号表并注册到 `KernelTable`，用户无需显式调用注册接口。

#### 结论

**无需新增 `__cudaRegisterFatBinary` 和 `__cudaRegisterFunction` 对标接口**。本次需求的 `rtRegisterVariable` 已覆盖变量符号注册场景，是 CUDA 注册机制在 Ascend 中的唯一缺口。

本需求主要实现：
- 定义符号表数据结构 `SymbolEntry`，维护 hostVar 到设备符号信息的映射
- 实现 `rtRegisterVariable` 注册函数，建立符号映射关系
- 实现 `rtSymbolLookup` 查询函数，根据 hostVar 查找符号信息
- 实现 6 个 ACL 对外接口：`aclrtGetSymbolAddress`、`aclrtGetSymbolSize`、`aclrtMemcpyFromSymbol`、`aclrtMemcpyFromSymbolAsync`、`aclrtMemcpyToSymbol`、`aclrtMemcpyToSymbolAsync`
- 新增错误码 `ACL_ERROR_RT_INVALID_SYMBOL` 和 `RT_ERROR_INVALID_SYMBOL`
- 在 Program 销毁时自动清理符号表，避免 UAF 问题

## 1.2、特性设计约束

- **芯片范围**：本需求为通用功能，不涉及芯片差异，适用于所有支持 Ascend NPU 的芯片类型。
- **数据结构限制**：符号表使用 `std::map` 存储，单进程内符号数量无硬性上限，受内存资源约束。
- **兼容性约束**：不影响现有 ACL/RT 接口行为，新增接口独立于现有实现。
- **符号类型限制**：仅支持全局内存空间或常量内存空间中的符号变量。
- **设备限制**：符号地址查询和拷贝仅针对当前 device，不支持跨 device 使用。

## 1.3、兼容性分析

### 1.3.1、产品兼容性

本需求为新增功能，对所有产品形态兼容，无破坏性变更。

| 产品/版本     | 是否涉及 | 说明                             |
| --------- | ---- | ------------------------------ |
| CANN 8.0+ | 是    | 新增接口，需更新 API 文档                |
| CANN 7.x  | 否    | 接口不存在，无兼容性问题                   |
| Driver 包  | 否    | 仅涉及 Runtime 层实现，不依赖 Driver 新能力 |

### 1.3.2、CANN-Runtime（3包）和Driver包（2包）兼容性

本需求不涉及 Driver 接口变更，仅涉及 Runtime 层新增功能。

1、旧2包、新3包：兼容，新3包新增接口在旧2包环境下可正常调用（无底层依赖）。
2、新2包、旧3包：兼容，旧3包不包含新接口，不影响现有功能。

## 1.4、上下文分析

### 整体架构

采用分层架构设计：
- **ACL 对外层**：6 个公开接口声明，参数校验，profiling 包裹
- **ACL impl 层**：实现层，调用 RT 符号查询和内存拷贝接口
- **RT 符号管理层**：`SymbolTable` 单例管理符号注册和查找
- **RT 核心层**：`Program::baseAddrAlign_` 提供基地址，`rtMemcpy` 执行拷贝

### 时序图

#### 符号注册流程

```mermaid
sequenceDiagram
    participant Compiler as 编译器
    participant UserApp as 用户程序
    participant ACLRT as Host Runtime
    participant SymbolTable as 符号表
    participant Program as Program模块

    Compiler->>UserApp: 生成注册代码
    UserApp->>ACLRT: rtRegisterVariable(binHandle, hostVar, name, size, flags)
    ACLRT->>SymbolTable: Register()
    SymbolTable->>Program: 获取 SymbolOffset(deviceVarName)
    Program-->>SymbolTable: 返回偏移量
    SymbolTable->>SymbolTable: 创建 SymbolEntry 存入 map
    SymbolTable-->>ACLRT: 返回成功
    ACLRT-->>UserApp: 注册完成
```

#### 符号地址查询流程

```mermaid
sequenceDiagram
    participant UserApp as 用户程序
    participant ACL as ACL接口层
    participant ACLImpl as ACL实现层
    participant SymbolTable as 符号表
    participant Program as Program模块

    UserApp->>ACL: aclrtGetSymbolAddress(symbol, &devPtr)
    ACL->>ACLImpl: aclrtGetSymbolAddressImpl()
    Note over ACLImpl: 参数校验<br/>profiling注册
    ACLImpl->>SymbolTable: Lookup(hostVar)
    SymbolTable-->>ACLImpl: 返回 SymbolEntry
    ACLImpl->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>ACLImpl: 返回 baseAddr
    Note over ACLImpl: devPtr = baseAddr + offset
    ACLImpl-->>ACL: 返回结果
    ACL-->>UserApp: 返回设备地址
```

#### 符号内存拷贝流程

```mermaid
sequenceDiagram
    participant UserApp as 用户程序
    participant ACL as ACL接口层
    participant ACLImpl as ACL实现层
    participant SymbolTable as 符号表
    participant Memory as 内存模块
    participant Program as Program模块

    UserApp->>ACL: aclrtMemcpyFromSymbol(dst, dstMax, symbol, count, offset, kind)
    ACL->>ACLImpl: aclrtMemcpyFromSymbolImpl()
    Note over ACLImpl: 参数校验<br/>profiling注册
    ACLImpl->>SymbolTable: Lookup(symbol)
    SymbolTable-->>ACLImpl: 返回 SymbolEntry
    ACLImpl->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>ACLImpl: 返回 baseAddr
    Note over ACLImpl: 校验 offset+count <= symbolSize<br/>计算 devAddr = baseAddr + offset
    ACLImpl->>Memory: rtMemcpy(dst, dstMax, devAddr, count, kind)
    Memory-->>ACLImpl: 返回拷贝结果
    ACLImpl-->>ACL: 返回结果
    ACL-->>UserApp: 返回拷贝状态
```

## 1.5、与其他组件的交互

| 组件 | 交互方式 | 说明 |
|-----|---------|------|
| 编译器 | `rtRegisterVariable` | 编译器生成注册代码，调用注册接口 |
| Program 模块 | `SymbolOffset`、`baseAddrAlign_` | 获取设备符号偏移量和基地址 |
| 内存模块 | `rtMemcpy`、`rtMemcpyAsync` | 执行符号内存拷贝操作 |
| Profiling 模块 | `ACL_PROFILING_REG` | 注册 profiling 统计点 |
| Error 模块 | 错误码映射 | RT 错误码转换为 ACL 错误码 |
| errcode_manage | `GetRtExtErrCodeAndSetGlobalErr` | RT 内部错误码转 ACL 外部错误码 |

### 错误码转换流程

采用分层错误码转换机制，确保错误码在 RT→ACL 边界处统一转换：

```
┌─────────────────────────────────────────────────────────────┐
│                    错误码分层转换流程                          │
├─────────────────────────────────────────────────────────────┤
│ RT 内部层: SymbolTable 返回 RT_ERROR_INVALID_SYMBOL          │
│            (0x07090008)                                      │
│                                                              │
│ RT API层: rtSymbolLookup 使用 GetRtExtErrCodeAndSetGlobalErr │
│           通过 errcode_manage.cc 映射表转换                   │
│           返回 ACL_ERROR_RT_INVALID_SYMBOL (107041)         │
│                                                              │
│ ACL impl层: aclrtXXXImpl 使用 ACL_GET_ERRCODE_RTS            │
│            直接返回（RT API 已转换）                           │
│                                                              │
│ 用户层: 接收 ACL_ERROR_RT_INVALID_SYMBOL                     │
└─────────────────────────────────────────────────────────────┘
```

**转换关键点**：
- RT API 层（api_c_symbol.cc）：调用 `GetRtExtErrCodeAndSetGlobalErr` 完成转换
- ACL impl 层（symbol.cpp）：使用 `ACL_GET_ERRCODE_RTS` 直接返回，无需显式判断
- 映射表（errcode_manage.cc）：`RT_ERROR_INVALID_SYMBOL → ACL_ERROR_RT_INVALID_SYMBOL`

## 1.6、软件设计

### 1.6.1、基本流程或修改点分析

#### 实现对比表（对标 CUDA）

| 对比项   | CUDA 实现                         | Ascend 实现                           |
| ----- | ------------------------------- | ----------------------------------- |
| 注册接口  | `__cudaRegisterVar`             | `rtRegisterVariable`                |
| 地址查询  | `cudaGetSymbolAddress`          | `aclrtGetSymbolAddress`             |
| 大小查询  | `cudaGetSymbolSize`             | `aclrtGetSymbolSize`                |
| 符号拷贝  | `cudaMemcpyFromSymbol/ToSymbol` | `aclrtMemcpyFromSymbol/ToSymbol`    |
| 符号表管理 | CUDA Runtime 内部                 | `SymbolTable` 单例                    |
| 基地址获取 | fatbin handle                   | `Program::baseAddrAlign_[deviceId]` |

#### 修改点清单

| 文件路径                                                    | 操作类型 | 说明                                   |
| ------------------------------------------------------- | ---- | ------------------------------------ |
| `include/external/acl/acl_rt.h`                         | 修改   | 新增 6 个 ACL 接口声明                      |
| `include/external/acl/acl_base_rt.h`                    | 修改   | 新增 `ACL_ERROR_RT_INVALID_SYMBOL` 错误码 |
| `include/external/acl/error_codes/rt_error_codes.h`     | 修改   | 新增 `ACL_ERROR_RT_INVALID_SYMBOL`     |
| `src/runtime/core/inc/symbol/symbol_table.hpp`          | 新增   | 符号表管理类头文件                            |
| `src/runtime/core/src/symbol/symbol_table.cpp`          | 新增   | 符号表管理类实现                             |
| `src/inc/runtime/rt_inner_symbols.h`                    | 新增   | RT 符号接口头文件 (pkg_inc)                 |
| `src/runtime/api/api_c_symbol.cc`                       | 新增   | RT C 层符号接口实现                         |
| `src/acl/aclrt_impl/symbol.cpp`                         | 新增   | ACL 符号接口实现                           |
| `src/runtime/core/inc/common/internal_error_define.hpp` | 修改   | 新增 `RT_ERROR_INVALID_SYMBOL`         |
| `src/runtime/core/src/common/errcode_manage.cc`         | 修改   | 新增错误码映射                              |
| `src/runtime/core/src/api_impl/api_impl.cc`             | 修改   | DevBinaryUnRegister 添加符号表清理          |
| `src/acl/aclrt_impl/acl_rt_wrapper.h`                   | 修改   | 注册新接口到 wrapper                       |
| `src/acl/common/prof_reporter.h`                        | 修改   | 新增 profiling 枚举值                     |
| `src/runtime/api/api_c_tiny_stub.cc`                    | 修改   | 新增 stub 实现                           |
| `src/runtime/cmake/runtime.cmake`                       | 修改   | 添加新源文件                               |
| `src/acl/aclrt_impl/CMakeLists.txt`                     | 修改   | 添加 symbol.cpp                        |

#### 符号地址查询流程图

```mermaid
flowchart TD
    A[aclrtGetSymbolAddress 入口] --> B{symbol != NULL?}
    B -->|否| C[返回 ACL_ERROR_INVALID_PARAM]
    B -->|是| D{devPtr != NULL?}
    D -->|否| C
    D -->|是| E[ACL_PROFILING_REG]
    E --> F[调用 rtSymbolLookup]
    F --> G{符号找到?}
    G -->|否| H[返回 ACL_ERROR_RT_INVALID_SYMBOL]
    G -->|是| I[获取 Program 基地址]
    I --> J[计算 devPtr = baseAddr + offset]
    J --> K[返回 ACL_SUCCESS]
```

#### 符号内存拷贝流程图

```mermaid
flowchart TD
    A[aclrtMemcpyFromSymbol 入口] --> B{参数校验}
    B -->|dst/symbol/count 非法| C[返回 ACL_ERROR_INVALID_PARAM]
    B -->|kind 非法| C
    B -->|校验通过| D[调用 rtSymbolLookup]
    D --> E{符号找到?}
    E -->|否| F[返回 ACL_ERROR_RT_INVALID_SYMBOL]
    E -->|是| G[获取符号设备地址和大小]
    G --> H{offset + count <= symbolSize?}
    H -->|否| C
    H -->|是| I{stream != NULL?}
    I -->|是| J[调用 rtMemcpyAsync]
    I -->|否| K[调用 rtMemcpy]
    J --> L[返回结果]
    K --> L
```

### 1.6.2、函数描述

#### ACL 对外接口

| 函数签名 | 说明 |
|---------|------|
| `aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr)` | 获取符号设备地址 |
| `aclError aclrtGetSymbolSize(const void *symbol, size_t *size)` | 获取符号大小 |
| `aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind)` | 从符号拷贝数据（同步） |
| `aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax, const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream)` | 从符号拷贝数据（异步） |
| `aclError aclrtMemcpyToSymbol(const void *symbol, const void *src, size_t count, size_t offset, aclrtMemcpyKind kind)` | 拷贝数据到符号（同步） |
| `aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream)` | 拷贝数据到符号（异步） |

#### RT 内部接口

| 函数签名 | 说明 |
|---------|------|
| `void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName, size_t size, uint32_t flags, void *reserve)` | 注册符号映射关系（pkg_inc） |
| `rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size)` | 查询符号信息 |

#### SymbolTable 类方法

| 函数签名 | 说明 |
|---------|------|
| `rtError_t SymbolTable::Register(void *binHandle, const void *hostVar, const char *deviceVarName, size_t size, uint32_t flags)` | 注册符号到符号表 |
| `rtError_t SymbolTable::Lookup(const void *hostVar, SymbolEntry **entry)` | 查找符号信息 |
| `rtError_t SymbolTable::GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr)` | 获取符号设备地址 |
| `rtError_t SymbolTable::GetSize(const void *hostVar, size_t *size)` | 获取符号大小 |
| `void SymbolTable::RemoveByBinHandle(void *binHandle)` | 按 binHandle 移除符号 |

### 1.6.3、关键数据结构及变化流程图描述

#### SymbolEntry 结构体（新增）

```cpp
struct SymbolEntry {
    void *binHandle;              // Program 指针（binary handle）
    const void *hostVar;          // host 符号指针（键）
    std::string deviceVarName;    // 设备符号名称
    uint64_t deviceSymbolOffset;  // 设备符号偏移量（从 Program::SymbolOffset 获取）
    uint64_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 符号属性标志
};
```

| 字段 | 类型 | 说明 |
|-----|------|------|
| binHandle | void* | Program 指针，用于获取基地址 |
| hostVar | const void* | host 符号指针，作为查找键 |
| deviceVarName | std::string | 设备符号名称 |
| deviceSymbolOffset | uint64_t | 设备符号偏移量 |
| deviceSymbolSize | uint64_t | 符号大小 |
| flags | uint32_t | 符号属性：RT_VAR_FLAG_EXT/RT_VAR_FLAG_GLOBAL |

#### SymbolTable 类（新增）

```cpp
class SymbolTable : public NoCopy {
public:
    static SymbolTable *Instance();
    // 方法声明...
private:
    std::map<const void *, SymbolEntry> symbolMap_;  // hostVar -> SymbolEntry
    std::mutex mutex_;                               // 并发保护
};
```

#### 符号标志定义（新增）

```c
#define RT_VAR_FLAG_EXT    0x01U  // bit0: external symbol
#define RT_VAR_FLAG_GLOBAL 0x02U  // bit1: global symbol
```

#### 设备地址计算公式

```
deviceSymbolAddr = Program::baseAddrAlign_[deviceId] + entry->deviceSymbolOffset
```

### 1.6.4、异常处理

| 异常场景 | 处理方式 | 日志输出 |
|---------|---------|---------|
| symbol 为 NULL | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| devPtr/size 为 NULL | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| count == 0 | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| count > dstMax | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| kind 非法 | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| offset + count > symbolSize | 返回 ACL_ERROR_INVALID_PARAM | 无日志（参数校验） |
| 符号未找到 | 返回 ACL_ERROR_RT_INVALID_SYMBOL | RT_LOG_WARNING "symbol not found" |
| Program 基地址为 NULL | 返回 ACL_ERROR_PROGRAM_DATA | RT_LOG_ERROR "program base addr is null" |
| Context 为 NULL | 返回 ACL_ERROR_CONTEXT_NULL | RT_LOG_ERROR "context is null" |

## 1.7、性能需求

不涉及。符号接口为一次性查询或拷贝操作，不涉及高频调用场景，不引入额外性能开销。

## 1.8、维测需求

### 日志设计

**符号未找到日志格式**：
```
RT_LOG_WARNING("[SymbolTable][Lookup] symbol not found, hostVar=%p", hostVar);
```

**符号注册重复日志格式**：
```
RT_LOG_WARNING("[SymbolTable][Register] symbol already registered, hostVar=%p, update entry", hostVar);
```

**Program 基地址为 NULL 日志格式**：
```
RT_LOG_ERROR("[SymbolTable][GetDeviceAddress] program base addr is null, deviceId=%u", deviceId);
```

### 维测能力表

| 维测项 | 支持方式 | 说明 |
|-------|---------|------|
| 符号注册状态 | 日志输出 | 注册时输出警告日志（重复注册） |
| 符号查找失败 | 日志输出 + 错误码 | 返回 ACL_ERROR_RT_INVALID_SYMBOL |
| 参数非法检测 | 错误码返回 | 返回 ACL_ERROR_INVALID_PARAM |
| 符号表清理 | 日志输出 | Program 销毁时清理符号表 |
| Profiling 统计 | AclProfType 枚举 | 支持符号接口性能统计 |

## 1.9、多线程场景

涉及。符号表使用 `std::mutex` 保护，支持多线程并发注册和查找。

**并发场景分析**：
- 多线程并发注册符号：mutex 保护 symbolMap_ 写操作
- 多线程并发查找符号：mutex 保护 symbolMap_ 读操作
- Program 销毁与符号查找并发：RemoveByBinHandle 使用 mutex 保护，避免 UAF

**线程安全保证**：
- SymbolTable 所有公共方法均使用 mutex 保护
- 符号查找返回的 SymbolEntry 为稳定引用，不涉及动态分配

## 1.10、资料设计

涉及。需要更新 API 文档。

**资料更新范围**：
- `docs/03_api_ref/` 目录下的 API 参考文档
- 新增 6 个 ACL 接口的 API 说明
- 新增错误码 `ACL_ERROR_RT_INVALID_SYMBOL` 说明

**API 文档格式**：参考现有 ACL API 文档格式，包含接口声明、参数说明、返回值、使用示例。

## 1.11 DT设计

### 测试入口

基于以下接口进行测试：
- ACL 层：`aclrtGetSymbolAddress`、`aclrtGetSymbolSize`、`aclrtMemcpyFromSymbol`、`aclrtMemcpyFromSymbolAsync`、`aclrtMemcpyToSymbol`、`aclrtMemcpyToSymbolAsync`
- RT 层：`rtRegisterVariable`、`rtSymbolLookup`、`SymbolTable::Register/Lookup/GetDeviceAddress/GetSize/RemoveByBinHandle`

### 测试出口

校验以下数据：
- 符号地址正确性：devPtr == baseAddr + offset
- 符号大小正确性：size == 注册时传入的 size
- 错误码返回正确性：参数非法返回 ACL_ERROR_INVALID_PARAM，符号未找到返回 ACL_ERROR_RT_INVALID_SYMBOL
- 内存拷贝结果正确性：拷贝后数据一致

### 测试设计表

| 测试类别 | 关键测试项 | 测试方法 | 用例类型 |
|:-------|:----|:--- |:--- |
| 功能 | 符号地址查询正常路径 | Mock rtSymbolLookup 返回成功 | UT |
| 功能 | 符号大小查询正常路径 | Mock rtSymbolLookup 返回成功 | UT |
| 功能 | 符号拷贝正常路径 | Mock rtSymbolLookup + rtMemcpy 成功 | UT |
| 功能 | 异步符号拷贝正常路径 | Mock rtSymbolLookup + rtMemcpyAsync 成功 | UT |
| 功能 | 符号未找到场景 | Mock rtSymbolLookup 返回 RT_ERROR_INVALID_SYMBOL | UT |
| 异常 | symbol 为 NULL | 直接调用，校验返回值 | UT |
| 异常 | devPtr/size 为 NULL | 直接调用，校验返回值 | UT |
| 异常 | count == 0 | 直接调用，校验返回值 | UT |
| 异常 | count > dstMax | 直接调用，校验返回值 | UT |
| 异常 | kind 非法 | 直接调用，校验返回值 | UT |
| 异常 | offset + count > symbolSize | Mock rtSymbolLookup 设置 symbolSize，校验返回值 | UT |
| 并发 | 多线程注册符号 | 使用 SymbolTable 并发注册，校验数据一致性 | UT |
| 兼容性 | 错误码值校验 | 验证 ACL_ERROR_RT_INVALID_SYMBOL == 107041 | UT |
| 集成 | Program 销毁清理符号表 | 调用 DevBinaryUnRegister，校验符号表清理 | UT |

### UT 测试文件

| 测试文件 | 测试范围 |
|---------|---------|
| `tests/ut/acl/testcase/acl_symbol_unittest.cpp` | ACL 6 个接口的 UT 测试 |
| `tests/ut/runtime/runtime/test/symbol/symbol_table_test.cpp` | RT SymbolTable 类 UT 测试 |
| `tests/ut/acl/testcase/compatibility/enum_check.cpp` | 错误码兼容性测试 |