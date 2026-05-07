# 【Runtime】符号接口需求分析与详细设计

## 1.1、需求背景&软件功能介绍

本需求对标 CUDA Runtime API，提供符号地址查询、符号大小查询、符号内存拷贝功能。CUDA 通过 `__cudaRegisterFatBinary` 和 `__cudaRegisterVar` 注册符号映射关系，用户可通过 `cudaGetSymbolAddress`、`cudaGetSymbolSize`、`cudaMemcpyFromSymbol`、`cudaMemcpyToSymbol` 等接口操作设备端符号。

### CUDA 符号机制详解

#### 什么是"符号"？

在 CUDA 中，**符号**是指设备端（GPU）定义的全局变量或常量变量：

```cuda
// 常量内存符号 - 存储在常量缓存区，广播读取高效
__constant__ float convWeights[256];

// 全局内存符号 - 存储在全局内存，可读写
__device__ int globalCounter;
__device__ float intermediateResult[512];
```

这些变量在**设备端定义**，但需要在**Host 端访问和操作**（如初始化、读取结果）。

#### 为什么需要注册机制？

**核心问题**：Host 端的变量指针（如 `convWeights`）与 Device 端的实际内存地址之间没有直接对应关系。

```
┌─────────────────────────────────────────────────────────────┐
│                    Host 端                                   │
│  convWeights → 只是一个"符号名/占位符"                         │
│                不是真正的 GPU 内存地址                         │
└─────────────────────────────────────────────────────────────┘
                         ↓ 需要映射
┌─────────────────────────────────────────────────────────────┐
│                    Device 端                                 │
│  实际内存地址: 0x7F000000 + offset                           │
│  存储: [256 个 float 值]                                     │
└─────────────────────────────────────────────────────────────┘
```

**解决方案**：通过注册机制建立映射关系（符号表），让用户用 Host 符号名就能操作 Device 内存。

#### 注册流程

nvcc 编译器在编译时自动生成注册代码，在程序启动时（`main()` 执行前）完成符号注册：

```mermaid
timeline
    title CUDA 程序启动与符号注册时序
    
    section 编译阶段
        nvcc 编译 : 生成 fatbin 二进制<br>包含 GPU 代码和符号信息
        : 自动生成 Host 注册代码<br>插入到可执行文件
    
    section 程序启动
        程序加载 : 静态初始化器执行<br>在 main() 之前
        : __cudaRegisterFatBinary 调用<br>注册 fatbin，获取 handle
        : __cudaRegisterVar 调用<br>注册每个符号变量
        : 符号表建立完成<br>hostVar -> deviceAddr 映射
    
    section main() 执行
        用户代码 : 可以调用符号相关 API<br>cudaMemcpyToSymbol 等
        : 符号查询从符号表获取地址<br>执行实际操作
```

#### 符号表建立与查询

**符号表数据结构**：Host 端运行时维护的映射表，存储 `hostVar` 到 `deviceAddr` 的对应关系：

```
┌─────────────────────────────────────────────────────────────┐
│                   CUDA Runtime 符号表                         │
│                                                              │
│  Key: hostVar指针（Host占位符地址）                           │
│       例如: &convWeights = 0x00401000                        │
│                                                              │
│  Value: {                                                    │
│    fatbinHandle: void**        // 所属 fatbin                │
│    deviceSymbolName: "convWeights"  // Device 符号名         │
│    deviceOffset: 0x100         // 在 fatbin 中的偏移量       │
│    size: 1024 bytes            // 符号大小                   │
│    flags: CONSTANT             // 属性标志                   │
│  }                                                           │
└─────────────────────────────────────────────────────────────┘
```

**地址计算公式**：

```
deviceSymbolAddr = fatbinBaseAddr + symbolOffset

其中:
- fatbinBaseAddr: fatbin 加载到 GPU 后的基地址（每个 device 不同）
- symbolOffset: 符号在 fatbin 内的偏移量（注册时从 fatbin ELF 解析）
```

**查询流程**：

```mermaid
sequenceDiagram
    participant User as 用户代码
    participant API as CUDA API
    participant Table as 符号表
    participant Device as GPU设备
    
    User->>API: cudaMemcpyToSymbol(convWeights, data, size)
    Note over API: convWeights 实际是 Host 占位符地址
    
    API->>Table: 用 hostVar 地址查找符号表
    Table-->>API: 返回 SymbolEntry (offset + size)
    
    API->>API: 计算地址 = fatbinBaseAddr + offset
    Note over API: deviceAddr = 0x7F000000 + 0x100
    
    API->>Device: 执行实际拷贝操作
    Device-->>User: 拷贝完成
```

#### 用户态 API 使用场景

| API | 功能 | 典型使用场景 |
|-----|------|-------------|
| `cudaMemcpyToSymbol` | Host → Device 符号拷贝（同步） | **参数初始化**：加载权重、配置到常量内存 |
| `cudaMemcpyToSymbolAsync` | Host → Device 符号拷贝（异步） | **流式处理**：多流并行初始化，避免阻塞 |
| `cudaMemcpyFromSymbol` | Device 符号 → Host 拷贝（同步） | **结果读取**：读取统计计数器、错误标志 |
| `cudaMemcpyFromSymbolAsync` | Device 符号 → Host 拷贝（异步） | **流水线读取**：异步读取结果，配合流同步 |
| `cudaGetSymbolAddress` | 获取符号 Device 地址 | **动态访问**：分段更新、符号间拷贝 |
| `cudaGetSymbolSize` | 获取符号大小 | **边界检查**：防止越界访问 |

**典型场景示例**：

```cuda
// 场景一：常量内存参数初始化（最常见）
__constant__ float convWeights[256];  // Device 端定义

// Host 端初始化
float hostWeights[256] = {0.1, 0.2, ...};
cudaMemcpyToSymbol(convWeights, hostWeights, sizeof(float) * 256);
// 用户无需知道 GPU 地址，直接用符号名即可

// Kernel 使用（所有线程高效读取同一常量）
__global__ void convKernel(float* input, float* output) {
    float w = convWeights[threadIdx.x];  // 广播读取，高效
}

// 场景二：全局计数器统计
__device__ unsigned long execCounter = 0;

__global__ void processKernel() {
    atomicAdd(&execCounter, 1);  // Device 端更新
}

// Host 端读取结果
unsigned long total;
cudaMemcpyFromSymbol(&total, execCounter, sizeof(unsigned long));
printf("Executed %lu times\n", total);

// 场景三：动态符号访问（高级用法）
__constant__ float lookupTable[1024];

void* devPtr;
cudaGetSymbolAddress(&devPtr, lookupTable);  // 获取地址

// 使用地址进行灵活操作
cudaMemcpy(devPtr + 256, partialData, 256 * sizeof(float), 
           cudaMemcpyHostToDevice);  // 分段更新

// 场景四：异步符号拷贝（性能优化）
__constant__ float weights1[256];
__constant__ float weights2[256];

cudaStream_t stream1, stream2;
cudaStreamCreate(&stream1);
cudaStreamCreate(&stream2);

// 多流并行初始化不同符号
cudaMemcpyToSymbolAsync(weights1, hostWeights1, 256 * sizeof(float), 
                        0, cudaMemcpyHostToDevice, stream1);
cudaMemcpyToSymbolAsync(weights2, hostWeights2, 256 * sizeof(float), 
                        0, cudaMemcpyHostToDevice, stream2);

// 在各自的流中执行 Kernel（无需等待拷贝完成）
kernel1<<<grid, block, 0, stream1>>>(data1);
kernel2<<<grid, block, 0, stream2>>>(data2);

// 异步读取结果（配合流同步）
__device__ float resultData[512];
float hostResult[512];
cudaMemcpyFromSymbolAsync(hostResult, resultData, 512 * sizeof(float),
                          0, cudaMemcpyDeviceToHost, stream1);
cudaStreamSynchronize(stream1);  // 等待拷贝完成
// hostResult 现已可用

cudaStreamDestroy(stream1);
cudaStreamDestroy(stream2);
```

#### 与普通 cudaMemcpy 的区别

| 对比项 | cudaMemcpy | cudaMemcpyToSymbol |
|-------|------------|-------------------|
| 目标地址 | 需要**手动传递** Device 地址 | 使用**符号名**即可 |
| 内存分配 | 需先 cudaMalloc | 编译时已分配，无需 cudaMalloc |
| 适用对象 | 任意动态分配内存 | 预定义的符号变量 |
| 使用便捷性 | 需手动管理地址 | 自动查找地址，更简洁 |

```cuda
// 方式1: 普通 cudaMemcpy - 需手动管理地址
float* devData;
cudaMalloc(&devData, 256 * sizeof(float));  // 手动分配
cudaMemcpy(devData, hostData, size, cudaMemcpyHostToDevice);  // 手动传地址

// 方式2: cudaMemcpyToSymbol - 更简洁
__constant__ float constData[256];  // 编译时定义
cudaMemcpyToSymbol(constData, hostData, size);  // 直接用符号名
```

#### Ascend 与 CUDA 对应关系

| CUDA 机制 | Ascend 对应 | 说明 |
|----------|-------------|------|
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` | ✅ 已存在，加载 binary |
| `__cudaRegisterFunction` | Kernel 隐式注册 | ✅ 已存在，binary 加载时自动解析 |
| `__cudaRegisterVar` | `rtRegisterVariable` | ❌ **本次新增**，唯一缺口 |
| 内部符号表 | `SymbolTable` 单例 | ❌ 本次新增 |
| fatbinBaseAddr | `Program::baseAddrAlign_[deviceId]` | ✅ 已存在 |
| symbolOffset | `Program::SymbolOffset` | ✅ 已存在 |

---

## CANN Runtime 符号机制实现分析

### 实现架构概览

当前实现采用与 CUDA 相似的分层架构：

```
┌─────────────────────────────────────────────────────────────┐
│                    ACL 对外层 (用户调用)                       │
│  aclrtGetSymbolAddress / aclrtGetSymbolSize                  │
│  aclrtMemcpyFromSymbol / aclrtMemcpyToSymbol (含异步版本)     │
├─────────────────────────────────────────────────────────────┤
│                    ACL impl 层                                │
│  symbol.cpp: 参数校验 + profiling + 调用 RT 接口              │
├─────────────────────────────────────────────────────────────┤
│                    RT API 层                                  │
│  api_c_symbol.cc: rtRegisterVariable / rtSymbolLookup        │
│  错误码转换: GetRtExtErrCodeAndSetGlobalErr                   │
├─────────────────────────────────────────────────────────────┤
│                    RT 符号管理层                              │
│  SymbolTable 单例: 符号注册/查找/地址计算/清理                 │
├─────────────────────────────────────────────────────────────┤
│                    RT 核心层                                  │
│  Program: baseAddrAlign_[deviceId] + SymbolOffset()          │
│  内存模块: rtMemcpy / rtMemcpyAsync                          │
└─────────────────────────────────────────────────────────────┘
```

### 符号表数据结构（已实现）

**SymbolEntry 结构体** ([symbol_table.hpp:28-35](src/runtime/core/inc/symbol/symbol_table.hpp#L28-L35))：

```cpp
struct SymbolEntry {
    void *binHandle;              // Program 指针（对应 CUDA fatbinHandle）
    const void *hostVar;          // Host 符号指针（查找键，对应 CUDA hostVar）
    std::string deviceVarName;    // Device 符号名称
    uint64_t deviceSymbolOffset;  // Device 符号偏移量（从 Program::SymbolOffset 获取）
    uint64_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 符号属性：RT_VAR_FLAG_EXT / RT_VAR_FLAG_GLOBAL
};
```

**SymbolTable 类** ([symbol_table.hpp:38-64](src/runtime/core/inc/symbol/symbol_table.hpp#L38-L64))：

```cpp
class SymbolTable : public NoCopy {
public:
    static SymbolTable *Instance();  // 单例模式
    
    rtError_t Register(...);         // 注册符号（对应 CUDA __cudaRegisterVar）
    rtError_t Lookup(...);           // 查找符号
    rtError_t GetDeviceAddress(...); // 获取设备地址
    rtError_t GetSize(...);          // 获取符号大小
    void RemoveByBinHandle(...);     // 按 binHandle 清理符号（Program 销毁时调用）
    
private:
    std::map<const void *, SymbolEntry> symbolMap_;  // hostVar → SymbolEntry
    std::mutex mutex_;                               // 多线程保护
};
```

### 符号注册流程（与 CUDA 对比）

```mermaid
flowchart TD
    subgraph CUDA_Register["CUDA 注册流程"]
        A1["编译器 nvcc"] --> B1["生成 fatbin + Host 注册代码"]
        B1 --> C1["程序启动: __cudaRegisterFatBinary"]
        C1 --> D1["__cudaRegisterVar<br>hostVar - deviceOffset"]
        D1 --> E1["CUDA 符号表"]
    end

    subgraph CANN_Register["CANN 注册流程"]
        A2["编译器"] --> B2["生成 binary + 注册代码"]
        B2 --> C2["用户调用: aclrtBinaryLoad"]
        C2 --> D2["返回 binHandle (Program)"]
        D2 --> E2["编译器调用: rtRegisterVariable<br>hostVar - deviceVarName"]
        E2 --> F2["SymbolTable::Register"]
        F2 --> G2["Program::SymbolOffset 获取偏移量"]
        G2 --> H2["CANN 符号表"]
    end

    E1 -.->|"对应"| H2
```

**关键差异**：
- CUDA：程序启动时自动注册（静态初始化器，在 `main()` 执行前）
- CANN：编译器在用户代码中自动插入 `rtRegisterVariable` 调用（运行时执行）

**调用方式对比**：
- CUDA：编译器生成静态初始化器，注册代码在 `main()` 前自动执行
- CANN：编译器生成注册代码片段，插入到用户代码中，运行时按需执行

**注册代码实现** ([api_c_symbol.cc:19-28](src/runtime/api/api_c_symbol.cc#L19-L28))：

```cpp
void rtRegisterVariable(void *binHandle, const void *hostVar, 
                        const char *deviceVarName, size_t size, 
                        uint32_t flags, void *reserve)
{
    // 调用 SymbolTable 单例注册
    SymbolTable::Instance()->Register(binHandle, hostVar, deviceVarName, size, flags);
}
```

**SymbolTable::Register 实现** ([symbol_table.cpp:24-58](src/runtime/core/src/symbol/symbol_table.cpp#L24-L58))：

```cpp
rtError_t SymbolTable::Register(...)
{
    Program *prog = static_cast<Program *>(binHandle);
    
    // 从 Program 获取符号偏移量（对应 CUDA 从 fatbin ELF 解析）
    uint32_t symbolOffset = prog->SymbolOffset(deviceVarName, symbolLength);
    
    // 构建 SymbolEntry
    SymbolEntry entry = { binHandle, hostVar, deviceVarName, symbolOffset, size, flags };
    
    // 插入符号表（支持重复注册时更新）
    symbolMap_.emplace(hostVar, entry);
}
```

### 符号查询流程（与 CUDA 对比）

```mermaid
sequenceDiagram
    participant User as 用户代码
    participant ACL as ACL接口层
    participant ACLImpl as symbol.cpp
    participant RT as api_c_symbol.cc
    participant Table as SymbolTable
    participant Program as Program模块
    
    User->>ACL: aclrtMemcpyToSymbol(symbol, src, count, offset, kind)
    ACL->>ACLImpl: aclrtMemcpyToSymbolImpl()
    Note over ACLImpl: 参数校验<br>profiling 注册
    
    ACLImpl->>RT: rtSymbolLookup(symbol, &devPtr, &symbolSize)
    RT->>RT: 获取当前 context + deviceId
    RT->>Table: SymbolTable::GetDeviceAddress(hostVar, deviceId)
    
    Table->>Table: Lookup(hostVar) → SymbolEntry
    Table->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>Table: 返回 baseAddrAlign_[deviceId]
    
    Note over Table: 地址计算<br>devPtr = baseAddr + offset
    Table-->>RT: 返回 devPtr + size
    RT->>RT: GetRtExtErrCodeAndSetGlobalErr 错误码转换
    RT-->>ACLImpl: 返回结果
    
    ACLImpl->>ACLImpl: 校验 offset + count <= symbolSize
    ACLImpl->>ACLImpl: 计算 dstAddr = devPtr + offset
    ACLImpl->>ACLImpl: rtMemcpy(dstAddr, src, count, rtKind)
    ACLImpl-->>ACL: 返回结果
    ACL-->>User: 返回拷贝状态
```

**地址计算公式**（与 CUDA 一致）：

```
deviceSymbolAddr = Program::baseAddrAlign_[deviceId] + entry->deviceSymbolOffset

其中:
- baseAddrAlign_[deviceId]: binary 加载到 NPU 后的基地址（对应 CUDA fatbinBaseAddr）
- deviceSymbolOffset: 符号在 binary 内的偏移量（对应 CUDA symbolOffset）
```

**rtSymbolLookup 实现** ([api_c_symbol.cc:30-51](src/runtime/api/api_c_symbol.cc#L30-L51))：

```cpp
rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size)
{
    // 获取当前 context 和 deviceId
    Context *curCtx = Runtime::Instance()->CurrentContext();
    uint32_t deviceId = curCtx->Device_->Id_();
    
    // 从符号表获取地址
    SymbolTable::Instance()->GetDeviceAddress(hostVar, deviceId, devPtr);
    SymbolTable::Instance()->GetSize(hostVar, size);
    
    // 错误码转换（RT 内部码 → ACL 外部码）
    return GetRtExtErrCodeAndSetGlobalErr(error);
}
```

### 错误码分层转换（已实现）

```
┌─────────────────────────────────────────────────────────────┐
│ ACL 对外层: ACL_ERROR_RT_INVALID_SYMBOL (107041)            │
│ 文件: include/external/acl/error_codes/rt_error_codes.h     │
├─────────────────────────────────────────────────────────────┤
│ RT API 层: GetRtExtErrCodeAndSetGlobalErr()                  │
│ 文件: src/runtime/api/api_c_symbol.cc                        │
│ 功能: 通过 errcode_manage.cc 映射表转换                       │
├─────────────────────────────────────────────────────────────┤
│ RT 内部层: RT_ERROR_INVALID_SYMBOL (0x07090008)              │
│ 文件: src/runtime/core/inc/common/internal_error_define.hpp │
└─────────────────────────────────────────────────────────────┘
```

**错误码映射配置** ([errcode_manage.cc:230](src/runtime/core/src/common/errcode_manage.cc#L230))：

```cpp
rtErrMap_[RT_ERROR_INVALID_SYMBOL] = {ACL_ERROR_RT_INVALID_SYMBOL, "symbol not found"};
```

### 符号生命周期管理（已实现）

**核心安全约束**：符号地址的有效性与 Program 生命周期绑定。

```
┌─────────────────────────────────────────────────────────────┐
│              符号地址生命周期绑定关系                          │
│                                                              │
│  aclrtGetSymbolAddress 返回的 devPtr                         │
│          ↓                                                   │
│  有效性依赖于 Program::baseAddrAlign_[deviceId]              │
│          ↓                                                   │
│  Program 销毁时 baseAddrAlign_ 失效                          │
│          ↓                                                   │
│  devPtr 变为无效地址（UAF 风险）                              │
└─────────────────────────────────────────────────────────────┘
```

**用户使用约束**：
- 在 `aclrtBinaryUnload` 前完成所有符号操作
- 或持有 Binary 不卸载直到使用完毕
- 异步操作需确保 Binary 在流同步完成前不被销毁

```mermaid
sequenceDiagram
    participant User as 用户代码
    participant ACL as ACL接口
    participant RT as Runtime
    participant Table as SymbolTable
    participant Program as Program
    
    User->>ACL: aclrtBinaryLoad()
    ACL->>RT: 加载 binary
    RT->>Program: 创建 Program 对象
    RT-->>User: 返回 binHandle
    
    Note over User: 编译器自动生成的注册代码<br>非用户手动调用
    User->>RT: rtRegisterVariable(binHandle, hostVar, ...)
    Note over RT: pkg_inc 接口，不暴露给 ACL 用户
    RT->>Table: SymbolTable::Register()
    Table->>Program: SymbolOffset(deviceVarName)
    Program-->>Table: 返回偏移量
    Table->>Table: 插入 symbolMap_[hostVar] = entry
    
    Note over User: 使用符号接口
    User->>ACL: aclrtGetSymbolAddress(symbol, &devPtr)
    ACL->>Table: 查找符号表
    Table-->>ACL: 返回地址
    
    Note over User: 销毁 binary
    User->>ACL: aclrtBinaryUnload(binHandle)
    ACL->>RT: DevBinaryUnRegister(prog)
    RT->>Table: RemoveByBinHandle(prog)
    Table->>Table: 清理所有该 Program 的符号
    RT->>Program: Dereference() + 销毁
```

**Program 销毁时清理符号表** ([api_impl.cc:361](src/runtime/core/src/api_impl/api_impl.cc#L361))：

```cpp
rtError_t ApiImpl::DevBinaryUnRegister(Program * const prog)
{
    // 清理该 Program 注册的所有符号
    SymbolTable::Instance()->RemoveByBinHandle(static_cast<void *>(prog));
    
    // 销毁 Program
    prog->Dereference();
    prog->SetUnRegisteringFlag();
    Runtime::Instance()->PutProgram(prog, true);
}
```

### 代码检视结论

| 检视项 | 状态 | 说明 |
|-------|------|------|
| 符号表数据结构 | ✅ 正确 | SymbolEntry 与 CUDA 一致，hostVar 作为 Key |
| 符号注册流程 | ✅ 正确 | rtRegisterVariable + SymbolTable::Register |
| 符号查询流程 | ✅ 正确 | rtSymbolLookup + 地址计算 baseAddr + offset |
| 错误码分层 | ✅ 正确 | RT 内部码 → ACL 外部码转换机制 |
| 多线程保护 | ✅ 正确 | SymbolTable 使用 std::mutex 保护 |
| 生命周期管理 | ✅ 正确 | DevBinaryUnRegister 清理符号表，避免 UAF |
| ACL 参数校验 | ✅ 正确 | NULL检查、count/dstMax校验、offset+count校验 |
| Profiling 支持 | ✅ 正确 | ACL_PROFILING_REG 注册各接口 |
| 异步接口支持 | ✅ 正确 | 提供 FromSymbolAsync/ToSymbolAsync |

**实现与 CUDA 对标一致性**：

| 对标项 | CUDA 实现 | CANN 实现 | 一致性 |
|-------|----------|----------|--------|
| 查找键 | hostVar 指针 | hostVar 指针 | ✅ 一致 |
| 地址计算 | fatbinBaseAddr + offset | baseAddrAlign_ + offset | ✅ 一致 |
| 符号表结构 | hostVar → {offset, size, flags} | hostVar → SymbolEntry | ✅ 一致 |
| 错误处理 | cudaErrorInvalidSymbol | ACL_ERROR_RT_INVALID_SYMBOL | ✅ 一致 |
| 生命周期 | fatbin 卸载时清理 | Program 销毁时清理 | ✅ 一致 |

---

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
    subgraph CUDA_Reg["CUDA注册流程"]
        A["编译器生成fatbin"] --> B["__cudaRegisterFatBinary"]
        B --> C["返回fatbinHandle"]
        C --> D["__cudaRegisterVar<br>注册变量符号"]
        C --> E["__cudaRegisterFunction<br>注册kernel函数"]
        D --> F["符号表"]
        E --> G["Kernel表"]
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
    subgraph Ascend_Kernel["Ascend Kernel获取流程"]
        A["aclrtBinaryLoad"] --> B["返回binHandle"]
        B --> C["aclrtBinaryGetFunction<br>获取kernel handle"]
        C --> D["aclrtLaunchKernel<br>执行kernel"]
        Note1["Note: Kernel自动注册到KernelTable"]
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

**说明**：`rtRegisterVariable` 是 **pkg_inc 接口**，不对外暴露给 ACL 用户。由编译器在用户代码中自动插入调用，类似于 CUDA 的 `__cudaRegisterVar`。

```mermaid
sequenceDiagram
    participant Compiler as 编译器
    participant RegCode as 注册代码<br>(编译器自动生成)
    participant RT as Host Runtime<br>api_c_symbol.cc
    participant SymbolTable as 符号表
    participant Program as Program模块

    Compiler->>RegCode: 在用户代码中插入注册调用
    Note over RegCode: 程序运行时执行<br>非用户手动调用
    RegCode->>RT: rtRegisterVariable(binHandle, hostVar, name, size, flags)
    Note over RT: pkg_inc 接口<br>不暴露给 ACL 用户
    RT->>SymbolTable: SymbolTable::Register()
    SymbolTable->>Program: SymbolOffset(deviceVarName)
    Program-->>SymbolTable: 返回偏移量
    SymbolTable->>SymbolTable: 创建 SymbolEntry 存入 map
    SymbolTable-->>RT: 返回成功
    RT-->>RegCode: 注册完成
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
    Note over ACLImpl: 参数校验<br>profiling注册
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
    Note over ACLImpl: 参数校验<br>profiling注册
    ACLImpl->>SymbolTable: Lookup(symbol)
    SymbolTable-->>ACLImpl: 返回 SymbolEntry
    ACLImpl->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>ACLImpl: 返回 baseAddr
    Note over ACLImpl: 校验 offset+count <= symbolSize<br>计算 devAddr = baseAddr + offset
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

#### 分层架构修改方案

本需求采用分层设计，自上而下分为四层，每层职责清晰：

```
┌─────────────────────────────────────────────────────────────┐
│  第一层: ACL 对外层                                           │
│  文件: acl_rt.h, acl_base_rt.h, rt_error_codes.h            │
│  职责: 接口声明、错误码定义、类型定义                             │
│  修改: 新增 6 个接口声明 + 1 个错误码                           │
├─────────────────────────────────────────────────────────────┤
│  第二层: ACL impl 层                                          │
│  文件: symbol.cpp, acl_rt_wrapper.h, prof_reporter.h        │
│  职责: 参数校验、Profiling 注册、调用 RT 接口                    │
│  修改: 新增 symbol.cpp + wrapper 注册 + profiling 枚举        │
├─────────────────────────────────────────────────────────────┤
│  第三层: RT API 层                                            │
│  文件: rt_inner_symbols.h, api_c_symbol.cc                   │
│  职责: RT 接口声明、错误码转换、调用 SymbolTable                 │
│  修改: 新增 rt_inner_symbols.h + api_c_symbol.cc             │
├─────────────────────────────────────────────────────────────┤
│  第四层: RT 核心层                                             │
│  文件: symbol_table.hpp/cpp, internal_error_define.hpp       │
│  文件: errcode_manage.cc, api_impl.cc                        │
│  职责: 符号表管理、错误码映射、生命周期管理                         │
│  修改: 新增符号表 + 错误码定义 + 映射 + 清理逻辑                  │
└─────────────────────────────────────────────────────────────┘
```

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

---

#### 详细修改方案

##### 一、符号注册流程修改

**目标**：建立 hostVar 到 Device 符号的映射关系。

```mermaid
flowchart TD
    subgraph Register_Flow["符号注册流程"]
        A["编译器生成注册代码"] --> B["rtRegisterVariable<br>binHandle, hostVar, deviceVarName"]
        B --> C["api_c_symbol.cc"]
        C --> D["SymbolTable::Register"]
        D --> E["Program::SymbolOffset<br>获取设备符号偏移量"]
        E --> F["构建 SymbolEntry<br>binHandle + hostVar + offset + size"]
        F --> G["插入 symbolMap_<br>hostVar作为Key"]
        G --> H["注册完成"]
    end
```

**文字说明**：

1. **编译器生成注册代码**：编译器在用户代码中插入 `rtRegisterVariable` 调用
2. **RT API 层接收调用**：`api_c_symbol.cc` 透传到 SymbolTable 单例
3. **获取符号偏移量**：调用 `Program::SymbolOffset(deviceVarName)` 从 binary ELF 解析偏移量
4. **构建 SymbolEntry**：包含 binHandle、hostVar、offset、size、flags
5. **插入符号表**：以 hostVar 为 Key 存入 `symbolMap_`

**实现注意事项**：

当前 `Program::SymbolOffset` 实现存在限制：

| 问题 | 说明 |
|-----|------|
| **只支持 kernel 函数** | `ElfProgram::SymbolOffset` 只查找 `kernels_` 数组（kernel 函数符号） |
| **变量符号未解析** | 需要扩展 ELF 符号表解析，支持从 `.symtab` 查找变量符号（`STT_OBJECT` 类型） |

**改进方案**：

需要扩展 `Program` 类以支持变量符号解析：

```cpp
// 需要新增的变量符号解析逻辑（伪代码）
// 从 ELF .symtab section 查找变量符号
rtError_t ParseVariableSymbols(void *binary, ElfData *elfData) {
    // 1. 找到 .symtab 和 .strtab section
    // 2. 遍历符号表，筛选 STT_OBJECT 类型符号
    // 3. 提取符号名称、偏移量(st_value)、大小(st_size)
    // 4. 存入 variableSymbols_ 数组
}

// 修改 SymbolOffset 实现以支持变量符号
uint32_t ElfProgram::SymbolOffset(const void *symbol, uint32_t &length) {
    // 先查找 kernel 函数（现有逻辑）
    for (auto &kernel : kernels_) { ... }
    
    // 再查找变量符号（新增逻辑）
    const char *varName = (const char *)symbol;
    for (auto &var : variableSymbols_) {
        if (strcmp(var.name, varName) == 0) {
            length = var.size;
            return var.offset;
        }
    }
    return UINT32_MAX;
}
```

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `rt_inner_symbols.h` | 新增 `rtRegisterVariable` 函数声明（pkg_inc 接口） |
| `api_c_symbol.cc` | 实现 `rtRegisterVariable`，调用 SymbolTable::Register |
| `symbol_table.hpp/cpp` | 实现 `Register()` 方法，参数校验 + 偏移量获取 + 插入 |

---

##### 二、符号地址查询流程修改

**目标**：根据 hostVar 查找符号表，返回设备地址。

```mermaid
flowchart TD
    subgraph Lookup_Flow["符号地址查询流程"]
        A["aclrtGetSymbolAddress 入口"] --> B{symbol != NULL?}
        B -->|否| C["返回 ACL_ERROR_INVALID_PARAM"]
        B -->|是| D{devPtr != NULL?}
        D -->|否| C
        D -->|是| E["ACL_PROFILING_REG<br>注册性能统计"]
        E --> F["调用 rtSymbolLookup"]
        F --> G["获取当前 context + deviceId"]
        G --> H["SymbolTable::GetDeviceAddress"]
        H --> I["Lookup hostVar<br>查找 symbolMap_"]
        I --> J{找到?}
        J -->|否| K["返回 RT_ERROR_INVALID_SYMBOL<br>转换为 ACL_ERROR_RT_INVALID_SYMBOL"]
        J -->|是| L["Program::GetBinAlignBaseAddr<br>获取 baseAddrAlign_"]
        L --> M["计算 devPtr = baseAddr + offset"]
        M --> N["返回 ACL_SUCCESS"]
    end
```

**文字说明**：

1. **参数校验**：ACL impl 层检查 symbol 和 devPtr 非空
2. **Profiling 注册**：`ACL_PROFILING_REG(acl::AclProfType::AclrtGetSymbolAddress)`
3. **调用 RT API**：`rtSymbolLookup(hostVar, &devPtr, &size)`
4. **获取 Context**：从当前 Context 获取 deviceId
5. **查找符号表**：`SymbolTable::Lookup(hostVar)` 返回 SymbolEntry
6. **获取基地址**：`Program::GetBinAlignBaseAddr(deviceId)` 返回 `baseAddrAlign_`
7. **地址计算**：`devPtr = baseAddrAlign_[deviceId] + entry->deviceSymbolOffset`
8. **错误码转换**：RT 内部错误码通过 `GetRtExtErrCodeAndSetGlobalErr` 转换为 ACL 错误码

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `acl_rt.h` | 新增 `aclrtGetSymbolAddress` 接口声明 |
| `symbol.cpp` | 实现 `aclrtGetSymbolAddressImpl`，参数校验 + profiling + 调用 RT |
| `rt_inner_symbols.h` | 新增 `rtSymbolLookup` 函数声明 |
| `api_c_symbol.cc` | 实现 `rtSymbolLookup`，获取 context + 调用 SymbolTable |
| `symbol_table.hpp/cpp` | 实现 `GetDeviceAddress()` 和 `Lookup()` 方法 |

---

##### 三、符号内存拷贝流程修改

**目标**：从/向符号拷贝数据，支持同步和异步两种模式。

```mermaid
flowchart TD
    subgraph Memcpy_Flow["符号内存拷贝流程"]
        A["aclrtMemcpyFromSymbol 入口"] --> B{参数校验}
        B -->|"dst/symbol/count == NULL"| C["返回 ACL_ERROR_INVALID_PARAM"]
        B -->|"count > dstMax"| C
        B -->|"kind 非法"| C
        B -->|校验通过| D["ACL_PROFILING_REG"]
        D --> E["调用 rtSymbolLookup<br>获取 devPtr + symbolSize"]
        E --> F{符号找到?}
        F -->|否| G["返回 ACL_ERROR_RT_INVALID_SYMBOL"]
        F -->|是| H{"offset + count > symbolSize?"}
        H -->|是| C
        H -->|否| I["计算实际地址<br>srcAddr = devPtr + offset"]
        I --> J{stream != NULL?}
        J -->|是| K["调用 rtMemcpyAsync<br>dst, dstMax, srcAddr, count, kind, stream"]
        J -->|否| L["调用 rtMemcpy<br>dst, dstMax, srcAddr, count, kind"]
        K --> M["返回结果"]
        L --> M
    end
```

**文字说明**：

1. **参数校验**：检查 dst、symbol、count 非空，count <= dstMax，kind 合法
2. **Profiling 注册**：记录接口调用统计
3. **符号查询**：`rtSymbolLookup` 获取符号地址和大小
4. **边界检查**：确保 `offset + count <= symbolSize`，防止越界访问
5. **地址计算**：`srcAddr = devPtr + offset`（从符号偏移处开始拷贝）
6. **内存拷贝**：
   - 同步模式：调用 `rtMemcpy(dst, dstMax, srcAddr, count, kind)`
   - 异步模式：调用 `rtMemcpyAsync(dst, dstMax, srcAddr, count, kind, stream)`
7. **返回结果**：成功返回 `ACL_SUCCESS`，失败返回对应错误码

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `acl_rt.h` | 新增 4 个拷贝接口声明（同步 + 异步版本） |
| `symbol.cpp` | 实现拷贝接口，参数校验 + 边界检查 + 地址计算 + rtMemcpy 调用 |
| `acl_rt_wrapper.h` | 注册 6 个新接口到 wrapper 宏 |

---

##### 四、符号生命周期管理修改

**目标**：Program 销毁时自动清理符号表，避免 UAF 问题。

```mermaid
flowchart TD
    subgraph Cleanup_Flow["符号表清理流程"]
        A["用户调用 aclrtBinaryUnload"] --> B["ACL 层透传"]
        B --> C["ApiImpl::DevBinaryUnRegister"]
        C --> D["SymbolTable::RemoveByBinHandle<br>传入 prog 指针"]
        D --> E["遍历 symbolMap_"]
        E --> F{"entry.binHandle == prog?"}
        F -->|是| G["symbolMap_.erase<br>移除该符号"]
        F -->|否| H["继续遍历"]
        H --> E
        G --> I["清理完成"]
        I --> J["prog->Dereference<br>销毁 Program"]
    end
```

**文字说明**：

1. **触发时机**：用户调用 `aclrtBinaryUnload(binHandle)` 时触发
2. **RT API 层处理**：`ApiImpl::DevBinaryUnRegister(prog)` 被调用
3. **符号表清理**：调用 `SymbolTable::RemoveByBinHandle(prog)` 清理所有该 Program 注册的符号
4. **遍历删除**：遍历 `symbolMap_`，删除所有 `entry.binHandle == prog` 的条目
5. **Program 销毁**：调用 `prog->Dereference()` 并销毁 Program 对象

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `api_impl.cc` | 在 `DevBinaryUnRegister` 开头调用 `SymbolTable::RemoveByBinHandle` |
| `symbol_table.hpp/cpp` | 实现 `RemoveByBinHandle()` 方法，遍历删除匹配条目 |

---

##### 五、错误码机制修改

**目标**：建立 RT 内部错误码到 ACL 外部错误码的转换机制。

```mermaid
flowchart LR
    subgraph ErrCode_Flow["错误码转换流程"]
        A["SymbolTable 返回<br>RT_ERROR_INVALID_SYMBOL<br>0x07090008"] --> B["api_c_symbol.cc<br>GetRtExtErrCodeAndSetGlobalErr"]
        B --> C["errcode_manage.cc<br>查找映射表"]
        C --> D["转换为<br>ACL_ERROR_RT_INVALID_SYMBOL<br>107041"]
        D --> E["ACL impl 层<br>ACL_GET_ERRCODE_RTS<br>直接返回"]
        E --> F["用户收到<br>ACL 外部错误码"]
    end
```

**文字说明**：

1. **RT 内部定义**：`internal_error_define.hpp` 定义 `RT_ERROR_INVALID_SYMBOL = 0x07090008`
2. **映射配置**：`errcode_manage.cc` 添加映射 `RT_ERROR_INVALID_SYMBOL → ACL_ERROR_RT_INVALID_SYMBOL`
3. **转换时机**：`api_c_symbol.cc` 在 RT API 层调用 `GetRtExtErrCodeAndSetGlobalErr` 转换
4. **ACL 外部定义**：`rt_error_codes.h` 定义 `ACL_ERROR_RT_INVALID_SYMBOL = 107041`
5. **传递规则**：ACL impl 层使用 `ACL_GET_ERRCODE_RTS` 直接返回，不再转换

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `internal_error_define.hpp` | 新增 `RT_ERROR_INVALID_SYMBOL = 0x07090008` |
| `errcode_manage.cc` | 新增映射 `rtErrMap_[RT_ERROR_INVALID_SYMBOL] = {ACL_ERROR_RT_INVALID_SYMBOL, "symbol not found"}` |
| `rt_error_codes.h` | 新增 `ACL_ERROR_RT_INVALID_SYMBOL = 107041` |
| `acl_base_rt.h` | 新增错误码宏定义（如有需要） |

---

##### 六、Profiling 支持修改

**目标**：为新接口添加性能统计支持。

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `prof_reporter.h` | 新增枚举值：`AclrtGetSymbolAddress`、`AclrtGetSymbolSize`、`AclrtMemcpyFromSymbol`、`AclrtMemcpyFromSymbolAsync`、`AclrtMemcpyToSymbol`、`AclrtMemcpyToSymbolAsync` |
| `symbol.cpp` | 每个接口开头调用 `ACL_PROFILING_REG(acl::AclProfType::xxx)` |

---

##### 七、构建系统修改

**目标**：将新源文件加入构建系统。

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `runtime.cmake` | 添加 `symbol_table.cpp` 和 `api_c_symbol.cc` 到源文件列表 |
| `src/acl/aclrt_impl/CMakeLists.txt` | 添加 `symbol.cpp` 到源文件列表 |
| `api_c_tiny_stub.cc` | 新增 `rtRegisterVariable` 和 `rtSymbolLookup` 的 stub 实现 |

---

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