# 【Runtime】提供对标CUDA的symbol符号等aclrt接口需求分析与详细设计

## 1.1、需求背景&软件功能介绍

**需求来源**：本需求对标 CUDA Runtime API，提供符号映射表注册、符号地址查询、符号大小查询、符号内存拷贝功能。CUDA 通过 `__cudaRegisterFatBinary` 和 `__cudaRegisterVar` 注册符号映射关系，用户可通过  `aclrtGetSymbolAddress`、`aclrtGetSymbolSize`、`aclrtMemcpyFromSymbol`、`aclrtMemcpyFromSymbolAsync`、`aclrtMemcpyToSymbol`、`aclrtMemcpyToSymbolAsync`接口==操作设备端符号==。

**需求功能实现**：
- 定义符号表数据结构 `SymbolEntry`，维护 hostVar 到设备符号信息的映射
- 实现 `rtRegisterVariable` 注册函数，建立符号映射关系
- 实现 `rtSymbolLookup` 查询函数，根据 hostVar 查找符号信息
- 实现 6 个 ACL 对外接口：`aclrtGetSymbolAddress`、`aclrtGetSymbolSize`、`aclrtMemcpyFromSymbol`、`aclrtMemcpyFromSymbolAsync`、`aclrtMemcpyToSymbol`、`aclrtMemcpyToSymbolAsync`
- 新增错误码 `ACL_ERROR_RT_INVALID_SYMBOL` 和 `RT_ERROR_INVALID_SYMBOL`
- 在 Program 销毁时自动清理符号表

### 1.1.1 CUDA 符号机制详解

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

#### 注册符号映射表原因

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

#### CUDA 注册流程

CUDA Runtime 提供三类注册接口，CANN Runtime 已有大部分对应实现，本次仅需补齐变量符号注册缺口。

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

**CANN 与 CUDA 对应关系**：

| CUDA 接口                   | CANN 对应接口                                     | 是否需要新增       | 说明                     |     |
| ------------------------- | --------------------------------------------- | ------------ | ---------------------- | --- |
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` / `aclrtBinaryLoadFromFile` | **已存在，无需新增** | 加载 binary，返回 binHandle |     |
| `__cudaRegisterFunction`  | `rtFunctionRegister`                          | **已存在，无需新增** | kernel 函数符号注册          |     |
| `__cudaRegisterVar`       | `rtRegisterVariable`                          | **本次新增**     | 变量符号注册，为唯一缺口           |     |

**符号变量注册流程**：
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

**拷贝接口 解析查询流程**：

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
    
    API->>Device: 执行实际拷贝操作H2D
    Device-->>User: 拷贝完成
```

#### 用户态 API 使用场景

| API                         | 功能                      | 典型使用场景                 |
| --------------------------- | ----------------------- | ---------------------- |
| `cudaMemcpyToSymbol`        | Host → Device 符号拷贝（同步）  | **参数初始化**：加载权重、配置到常量内存 |
| `cudaMemcpyToSymbolAsync`   | Host → Device 符号拷贝（异步）  | **流式处理**：多流并行初始化，避免阻塞  |
| `cudaMemcpyFromSymbol`      | Device 符号 → Host 拷贝（同步） | **结果读取**：读取统计计数器、错误标志  |
| `cudaMemcpyFromSymbolAsync` | Device 符号 → Host 拷贝（异步） | **流水线读取**：异步读取结果，配合流同步 |
| `cudaGetSymbolAddress`      | 获取符号 Device 地址          | **动态访问**：分段更新、符号间拷贝    |
| `cudaGetSymbolSize`         | 获取符号大小                  | **边界检查**：防止越界访问        |

**典型场景示例**：

```cuda
// 场景一：常量内存参数初始化（最常见）———— 在host修改device全局变量
__constant__ float convWeights[256];  // Device 端定义

// Host 端初始化
float hostWeights[256] = {0.1, 0.2, ...};
cudaMemcpyToSymbol(convWeights, hostWeights, sizeof(float) * 256);
// 用户无需知道 GPU 地址，直接用符号名即可

// Kernel 使用（所有线程高效读取同一常量）
__global__ void convKernel(float* input, float* output) {
    float w = convWeights[threadIdx.x];  // 广播读取，高效
}

// 场景二：全局计数器统计———— 在host读取device全局变量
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

---

## 1.2、特性设计约束

**数据结构限制**：符号表使用 `std::map` 存储，单进程内符号数量无硬性上限，受内存资源约束。

**符号机制适用场景**：异构编译&单体程序（Host & Device代码混合编译，生成一个可执行.o文件）
1. 支持AICORE算子中的全局变量。
	1. main函数所在的文件中定义的__ device __ 全局变量（不包括static修饰的全局变量）
	2. 在文件A定义，在文件B中声明为extern的__ device __ 的全局变量。如：extern __ device __ convWeights。只支持毕昇编译选项-dc编译模式（cuda：rdc=true），即将A/B/C多个文件编译到一个.o中，生成一个binHandleABC
	3. 支持的数据类型：基础数据类型、函数指针、结构体、数组；不支持class。此外，不支持函数指针指向的函数体实现不能区分vec和cube的mix算子
2. 不支持AICPU算子中的全局变量。
3. 多device场景：符号地址查询和拷贝仅针对当前 device，不支持跨 device 使用。 加载到不同device的deviceSymbolAddr不同。
4. aclrtGetSymbolAddress/aclrtGetSymbolSize只能访问由运行时API自动加载/隐式加载的符号。如 在编译器隐式加载了binary后(binHandle1)，用户又显示加载了相同的binary(binHandle2)，接口只能获取跟binHandle1对应的地址。
5. 支持在aclgraph中使用aclrtMemcpyToSymbolAsync/aclrtMemcpyFromSymbolAsync，和cuda对齐。
6. 不支持GE入图

**符号表生命周期**：只支持增删查，不支持修改

AICORE异构编译：
https://www.hiascend.com/document/detail/zh/canncommercial/900/compiler/BishengCompiler/atlas_bisheng_10_0011.html

```C
// 支持不同的hostvar带相同的deviceVarName： rdc = true(对应毕昇编译选项-dc)：A/B/C三个文件，生成一个binHandle（binHandleABC）
A.asc
	__device__ int a;  ==>  rtRegisterVariable(binHandleABC, a1, "a",...) // a的影子变量a1，符号名相同
B.asc
	__device__ int b;
	extern __device__ int a;  ==>  rtRegisterVariable(binHandleABC, a2, "a",...) // a的影子变量a2
C.asc
	__device__ int c;
	extern __device__ int a;  ==>  rtRegisterVariable(binHandleABC, a3, "a",...) // a的影子变量a3

// 不支持： rdc = false(对应毕昇编译选项-c)，生成三个binHandle
A.asc
	__device__ int a;  ==>  rtRegisterVariable(binHandleA, a1, "a",...) // a的影子变量a1，符号名相同
B.asc
	__device__ int b;
	extern __device__ int a;  ==>  rtRegisterVariable(binHandleB, a2, "a",...) // a的影子变量a2，运行时找不到，报错
C.asc
	__device__ int c;
	extern __device__ int a;  ==>  rtRegisterVariable(binHandleC, a3, "a",...) // a的影子变量a3，运行时找不到，报错
报错行为对标cuda：编译不报错，执行报错CUDA Error：invalid device symbol
对应cann的行为：rtRegisterVariable，在binHandle对应的elf中找不到deviceVarName报错
```

## 1.3、兼容性分析

### 1.3.1、产品兼容性

仅支持异构编译的芯片，跟编译器同学确认目前只包含1951（310p）、A2（910b）、A3（910c）、A5（910d）芯片。

### 1.3.2、CANN-Runtime（3包）和Driver包（2包）兼容性

本需求不涉及 Driver 接口变更，仅涉及 Runtime 层新增功能。

1、旧2包、新3包：兼容，新3包新增接口在旧2包环境下可正常调用（无底层依赖）。
2、新2包、旧3包：兼容，旧3包不包含新接口，不影响现有功能。

## 1.4、上下文分析

### 整体架构
采用现有分层架构设计
```
┌─────────────────────────────────────────────────────────────┐
│                    ACL 对外层 (用户调用)                       │
│  aclrtGetSymbolAddress / aclrtGetSymbolSize                  │
│  aclrtMemcpyFromSymbol / aclrtMemcpyToSymbol (含异步场景)     │
├─────────────────────────────────────────────────────────────┤
│                    ACL impl 层                                │
│  symbol.cpp: 参数校验 + profiling + 调用 RT 接口              │
├─────────────────────────────────────────────────────────────┤
│                    RT API 层                                  │
│  api_c_symbol.cc: rtRegisterVariable / rtSymbolLookup        │
│  错误码转换: GetRtExtErrCodeAndSetGlobalErr                   │
├─────────────────────────────────────────────────────────────┤
│                    RT 符号管理层                              │
│  SymbolTable 单例（增删查）: 符号注册/查找/地址计算/清理          │
├─────────────────────────────────────────────────────────────┤
│                    RT 核心层                                     │
│  Program: baseAddrAlign_[deviceId] + GetGlobalSymbol(deviceVarName)   │
│  内存模块: rtMemcpy / rtMemcpyAsync                            │
└─────────────────────────────────────────────────────────────┘
```

### 时序图

#### 符号注册流程
**说明**：`rtRegisterVariable` 是 **pkg_inc 接口**，不对外暴露给 ACL 用户。由编译器在用户代码中自动插入调用，类似于 CUDA 的 `__cudaRegisterVar`。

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
    
    Note over User: 编译器生成的注册代码<br>程序运行时执行，非用户手动调用
    User->>RT: rtRegisterVariable(binHandle, hostVar, ...)
    RT->>Table: SymbolTable::Register()
    Table->>Program: GetGlobalSymbol(deviceVarName)
    Program-->>Table: 返回偏移量
    Table->>Table: 插入 symbolMap_[hostVar] = symbolEntry
    Table-->>RT: 返回成功
    RT-->>User: 注册完成
```

#### 符号地址查询流程

```mermaid
sequenceDiagram
    participant UserApp as 用户程序
    participant ACL as ACL接口层
    participant ACLImpl as ACL实现层
    participant SymbolTable as SymbolTable模块
    participant Program as Program模块

    UserApp->>ACL: aclrtGetSymbolAddress(symbol, &devPtr)
    ACL->>ACLImpl: aclrtGetSymbolAddressImpl()
    Note over ACLImpl: 参数校验<br>profiling注册
    ACLImpl->>SymbolTable: Lookup(hostVar, &entry)
    SymbolTable-->>ACLImpl: 返回 SymbolEntry
    ACLImpl->>Program: CheckLoaded2Device()
    ACLImpl->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>ACLImpl: 返回 alignBaseAddr
    Note over ACLImpl: devPtr = alignBaseAddr + entry->deviceSymbolOffset
    ACLImpl-->>ACL: 返回结果
    ACL-->>UserApp: 返回设备地址
```



#### 符号内存拷贝流程

```mermaid
sequenceDiagram
    participant UserApp as 用户程序
    participant ACL as ACL接口层
    participant ACLImpl as ACL实现层
    participant SymbolTable as SymbolTable模块
    participant Memory as 内存模块
    participant Program as Program模块

    UserApp->>ACL: aclrtMemcpyFromSymbol(dst, dstMax, symbol, count, offset, kind)
    ACL->>ACLImpl: aclrtMemcpyFromSymbolImpl()
    Note over ACLImpl: 参数校验<br>profiling注册
    ACLImpl->>SymbolTable: Lookup(symbol)
    SymbolTable-->>ACLImpl: 返回 SymbolEntry
    ACLImpl->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>ACLImpl: 返回 alignBaseAddr
    Note over ACLImpl: 校验 offset+count <= symbolSize<br>计算 devAddr = alignBaseAddr + offset
    ACLImpl->>Memory: rtMemcpy(dst, dstMax, devAddr, count, kind)
    Memory-->>ACLImpl: 返回拷贝结果
    ACLImpl-->>ACL: 返回结果
    ACL-->>UserApp: 返回拷贝状态
```

#### 符号去注册流程

```mermaid
sequenceDiagram
    participant User as 用户代码
    participant ACL as ACL接口
    participant RT as Runtime
    participant Table as SymbolTable
    participant Program as Program
    
    User->>ACL: aclrtBinaryUnload(binHandle)
    ACL->>RT: delete prog
    RT->>Program: ~Program()
    Program->>Table: RemoveByBinHandle(this)
    Table->>Table: 清理所有该 Program 的符号
```

## 1.5、与其他组件的交互

| 组件             | 交互方式                               | 说明                  |
| -------------- | ---------------------------------- | ------------------- |
| 编译器            | `rtRegisterVariable`               | 编译器生成注册代码，调用注册接口    |
| Program 模块     | `GetGlobalSymbol`、`baseAddrAlign_` | 获取设备符号偏移量和基地址       |
| 内存模块           | `rtMemcpy`、`rtMemcpyAsync`         | 执行符号内存拷贝操作          |
| Profiling 模块   | `ACL_PROFILING_REG`                | 注册 profiling 统计点    |
| errcode_manage | `GetRtExtErrCodeAndSetGlobalErr`   | RT 内部错误码转 ACL 外部错误码 |

## 1.6、软件设计

### 1.6.1、基本流程或修改点分析

#### 一、符号注册流程修改

**目标**：建立 hostVar 到 Device 符号的映射关系。

```mermaid
flowchart TD
    subgraph CUDA_Register["CUDA 注册流程"]
        A1["编译器 nvcc"] --> B1["生成 fatbin + Host 注册代码"]
        B1 --> C1["程序启动:<br>__cudaRegisterFatBinary"]
        C1 --> D1["__cudaRegisterVar<br>hostVar - deviceOffset"]
        D1 --> E1["CUDA 符号表"]
    end

    subgraph CANN_Register["CANN 注册流程"]
        A2["编译器 bisheng"] --> B2["生成 binary + 注册代码"]
        B2 --> C2["用户调用: aclrtBinaryLoad"]
        C2 --> D2["返回 binHandle (Program)"]
        D2 --> E2["编译器调用:<br>rtRegisterVariable<br>hostVar - deviceVarName"]
        E2 --> F2["SymbolTable::Register"]
        F2 --> G2["Program::GetGlobalSymbol<br>获取偏移量"]
        G2 --> H2["构建 SymbolEntry<br>binHandle + hostVar +<br>deviceSymbolOffset + size"]
        H2 --> I2["插入 symbolMap_<br>hostVar作为Key"]
        I2 --> J2["CANN 符号表"]
        
    end

    E1 -.->|"对应"| J2
```

**文字说明**：

1. **编译器生成注册代码**：编译器在用户代码中插入 `rtRegisterVariable` 调用
2. **RT API 层接收调用**：`api_c_symbol.cc` 透传到 SymbolTable 单例
3. **获取符号偏移量**：调用 `Program::GetGlobalSymbol(deviceVarName)` 从 binary ELF 解析偏移量
4. **构建 SymbolEntry**：包含 binHandle、hostVar、offset、size、flags
5. **插入符号表**：以 hostVar 为 Key 存入 `symbolMap_`

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `rt_inner_symbols.h` | 新增 `rtRegisterVariable` 函数声明（pkg_inc 接口） |
| `api_c_symbol.cc` | 实现 `rtRegisterVariable`，调用 SymbolTable::Register |
| `symbol_table.hpp/cpp` | 实现 `Register()` 方法，参数校验 + 偏移量获取 + 插入 |

---

#### 二、符号地址查询流程修改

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
        H --> I["Lookup hostVar<br>查找 symbolMap_，获取offset"]
        I --> J{找到?}
        J -->|否| K["返回 RT_ERROR_INVALID_SYMBOL<br>转换为 ACL_ERROR_RT_INVALID_SYMBOL"]
        J -->|是| L["CheckLoaded2Device()<br>确保二进制加载到device<br>Program::GetBinAlignBaseAddr<br>获取 baseAddrAlign_"]
        L --> M["计算 devPtr = baseAddrAlign + offset"]
        M --> N["返回 ACL_SUCCESS"]
    end
```

**文字说明**：

1. **参数校验**：ACL impl 层检查 symbol 和 devPtr 非空
2. **Profiling 注册**：`ACL_PROFILING_REG(acl: :AclProfType: :AclrtGetSymbolAddress)`
3. **调用 RT API**：`rtSymbolLookup(hostVar, &devPtr, &size)`
4. **获取 Context**：从当前 Context 获取 deviceId
5. **查找符号表**：`SymbolTable::Lookup(hostVar)` 返回 SymbolEntry
6. **获取基地址**：
	1. `CheckLoaded2Device()`确保二进制加载到device
	2. `Program::GetBinAlignBaseAddr(deviceId)` 返回 `baseAddrAlign_`
7. **地址计算**：`devPtr = baseAddrAlign_[deviceId] + entry->deviceSymbolOffset`
8. **错误码转换**：RT 内部错误码通过 `GetRtExtErrCodeAndSetGlobalErr` 转换为 ACL 错误码

**涉及文件修改**：

| 文件                     | 修改内容                                                    |
| ---------------------- | ------------------------------------------------------- |
| `acl_rt.h`             | 新增 `aclrtGetSymbolAddress` 接口声明                         |
| `symbol.cpp`           | 实现 `aclrtGetSymbolAddressImpl`，参数校验 + profiling + 调用 RT |
| `rt_inner_symbols.h`   | 新增 `rtSymbolLookup` 函数声明                                |
| `api_c_symbol.cc`      | 实现 `rtSymbolLookup`，获取 context + 调用 SymbolTable         |
| `symbol_table.hpp/cpp` | 实现 `GetDeviceAddress()` 和 `Lookup()` 方法                 |
| `acl_rt_wrapper.h`     | 注册 1 个新接口到 wrapper 宏                                    |
| `prof_reporter.h`      | 新增枚举值：`AclrtGetSymbolAddress`、`AclrtGetSymbolSize`      |

#### 三、符号大小查询流程修改

**目标**：根据 hostVar 查找符号表，返回符号大小。

```mermaid
flowchart TD
    subgraph Lookup_Flow["符号大小查询流程"]
        A["aclrtGetSymbolSize 入口"] --> B{symbol != NULL?}
        B -->|否| C["返回 ACL_ERROR_INVALID_PARAM"]
        B -->|是| D{devPtr != NULL?}
        D -->|否| C
        D -->|是| E["ACL_PROFILING_REG<br>注册性能统计"]
        E --> F["调用 rtSymbolLookup"]
        F --> G["获取当前 context + deviceId"]
        G --> H["SymbolTable::GetSize"]
        H --> I["Lookup hostVar<br>查找 symbolMap_，获取size"]
        I --> J{找到?}
        J -->|否| K["返回 RT_ERROR_INVALID_SYMBOL<br>转换为 ACL_ERROR_RT_INVALID_SYMBOL"]
        J -->|是| L["返回设备大小size"]
        L --> M["返回 ACL_SUCCESS"]
    end
```

#### 四、符号内存拷贝流程修改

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
	1. aclrtMemcpyToSymbol/aclrtMemcpyToSymbolAsync的kind报错行为和cuda对齐：仅支持RT_MEMCPY_HOST_TO_DEVICE和RT_MEMCPY_DEFAULT，不支持自动纠错。
	2. aclrtMemcpyFromSymbol/aclrtMemcpyFromSymbolAsync的kind报错行为和cuda对齐：仅支持RT_MEMCPY_DEVICE_TO_HOST和RT_MEMCPY_DEFAULT，不支持自动纠错。
2. **Profiling 注册**：记录接口调用统计
3. **符号查询**：`rtSymbolLookup` 获取符号地址和大小
4. **边界检查**：确保 `offset + count <= symbolSize`，防止越界访问
5. **地址计算**：`srcAddr = devPtr + offset`（从符号偏移处开始拷贝）
6. **内存拷贝**：
   - 同步模式：调用 `rtMemcpy(dst, dstMax, srcAddr, count, kind)`
   - 异步模式：调用 `rtMemcpyAsync(dst, dstMax, srcAddr, count, kind, stream)`
7. **返回结果**：成功返回 `ACL_SUCCESS`，失败返回对应错误码

**涉及文件修改**：

| 文件                 | 修改内容                                                                                                        |
| ------------------ | ----------------------------------------------------------------------------------------------------------- |
| `acl_rt.h`         | 新增 4 个拷贝接口声明（同步 + 异步版本）                                                                                     |
| `symbol.cpp`       | 实现拷贝接口，参数校验 + profiling + 边界检查 + 地址计算 + rtMemcpy 调用                                                         |
| `acl_rt_wrapper.h` | 注册 4 个新接口到 wrapper 宏                                                                                        |
| `prof_reporter.h`  | 新增枚举值：`AclrtMemcpyFromSymbol`、`AclrtMemcpyFromSymbolAsync`、`AclrtMemcpyToSymbol`、`AclrtMemcpyToSymbolAsync` |

#### 五、符号去注册流程修改

**目标**：Program 销毁时自动清理符号表。参考 Kernel 函数表清理模式，将符号表清理逻辑放在 `Program::~Program()` 中，确保所有卸载路径都能触发。

```mermaid
flowchart TD
    subgraph Cleanup_Flow["符号表清理流程"]
        A["Program::~Program"] --> B["SymbolTable::<br>RemoveByBinHandle<br>传入 this 指针"]
        B --> C["遍历 symbolMap_"]
        C --> D{"entry.binHandle == this?"}
        D -->|是| E["symbolMap_.erase<br>移除该符号"]
        D -->|否| F["继续遍历"]
        F --> C
        E --> G["清理完成"]
        G --> H["继续清理 KernelTable_"]
    end

    subgraph Paths["触发路径"]
        I1["rtDevBinaryUnRegister<br/>显式卸载"]
        I2["aclrtBinaryUnLoad<br/>新API卸载"]
        I3["Runtime::~Runtime<br/>隐式卸载"]
        I1 --> J["delete prog"]
        I2 --> J
        I3 --> K["遍历 programAllocator_"]
        K --> J
        J --> A
    end
```

**文字说明**：

1. **清理位置**：在 `Program::~Program()` 析构函数开头调用 `SymbolTable::RemoveByBinHandle(this)`
2. **触发路径**：无论是显式卸载（`rtDevBinaryUnRegister`、`aclrtBinaryUnLoad`）还是隐式卸载（Runtime 析构），都会触发 Program 析构
3. **符号表清理**：调用 `RemoveByBinHandle` 遍历 `symbolMap_`，删除所有匹配条目
4. **设计优势**：参考 Kernel 函数表清理模式，一处实现覆盖所有卸载路径

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `program.cc` | 在 `Program::~Program()` 开头调用 `SymbolTable::RemoveByBinHandle` |
| `symbol_table.hpp/cpp` | 实现 `RemoveByBinHandle()` 方法，遍历删除匹配条目 |

---

#### 六、错误码机制修改

**目标**：建立 RT 内部错误码到 ACL 外部错误码的转换机制。
如：aclrtGetSymbolAddress -> rtSymbolLookup -> GetDeviceAddress -> SymbolTable::Lookup，找不到deviceVarName时报错。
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

**文字说明**：

1. **RT 内部定义**：`internal_error_define.hpp` 定义 `RT_ERROR_INVALID_SYMBOL = 0x07090008`
2. **映射配置**：`errcode_manage.cc` 添加映射 `rtErrMap_[RT_ERROR_INVALID_SYMBOL] = {ACL_ERROR_RT_INVALID_SYMBOL, "symbol not found"}`
3. **转换时机**：`api_c_symbol.cc` 在 RT API 层调用 `GetRtExtErrCodeAndSetGlobalErr` 转换
4. **ACL 外部定义**：`rt_error_codes.h` 定义 `ACL_ERROR_RT_INVALID_SYMBOL = 107041`
5. **传递规则**：ACL impl 层使用 `ACL_GET_ERRCODE_RTS` 直接返回，不再转换

---

#### 七、构建系统修改

**目标**：将新源文件加入构建系统。

**涉及文件修改**：

| 文件 | 修改内容 |
|-----|---------|
| `runtime.cmake` | 添加 `symbol_table.cpp` 和 `api_c_symbol.cc` 到源文件列表 |
| `src/acl/aclrt_impl/CMakeLists.txt` | 添加 `symbol.cpp` 到源文件列表 |
| `api_c_tiny_stub.cc` | 新增 `rtRegisterVariable` 和 `rtSymbolLookup` 的 stub 实现 |

### 1.6.2、函数描述

#### ACL 对外接口
1、获取符号设备地址
```C
/**
 * @ingroup AscendCL
 * @brief Find the device address associated with symbol.
 *
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param devPtr [OUT]   Device pointer associated with symbol.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr);
```
2、获取符号大小
```C
/**
 * @ingroup AscendCL
 * @brief Get the size of the object associated with a symbol.
 *
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param size [OUT]     Size of object associated with symbol.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolSize(const void *symbol, size_t *size);
```
3、从符号拷贝数据（同步）
```C
/**
 * @ingroup AscendCL
 * @brief Copy data from the given symbol on the device.
 *
 * @param dst [IN]       Destination address pointer.
 * @param dstMax [IN]    The max length of destination buffer in bytes.
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param count [IN]     The number of bytes to copy.
 * @param offset [IN]    Offset from start of symbol in bytes.
 * @param kind [IN]      Copy type.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol,
    size_t count, size_t offset, aclrtMemcpyKind kind);
```
4、从符号拷贝数据（异步）
```C
/**
 * @ingroup AscendCL
 * @brief Asynchronously copy data from the given symbol on the device.
 *
 * @param dst [IN]       Destination address pointer.
 * @param dstMax [IN]    The max length of destination buffer in bytes.
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param count [IN]     The number of bytes to copy.
 * @param offset [IN]    Offset from start of symbol in bytes.
 * @param kind [IN]      Copy type.
 * @param stream [IN]    Asynchronous task stream.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax, 
	const void *symbol, size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);
```
5、拷贝数据到符号（同步）
```C
/**
 * @ingroup AscendCL
 * @brief Copy data to the symbol on the device.
 *
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param src [IN]       Source address pointer.
 * @param count [IN]     The number of bytes to copy.
 * @param offset [IN]    Offset from start of symbol in bytes.
 * @param kind [IN]      Copy type.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbol(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind);
```
6、拷贝数据到符号（异步）
```C
/**
 * @ingroup AscendCL
 * @brief Asynchronously copy data to the symbol on the device.
 *
 * @param symbol [IN]    Device symbol reference (host side shadow variable pointer).
 * @param src [IN]       Source address pointer.
 * @param count [IN]     The number of bytes to copy.
 * @param offset [IN]    Offset from start of symbol in bytes.
 * @param kind [IN]      Copy type.
 * @param stream [IN]    Asynchronous task stream.
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_INVALID_PARAM for error input.
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src,
    size_t count, size_t offset, aclrtMemcpyKind kind, aclrtStream stream);
```

> CANN Runtime接口注释 采用标准 Doxygen 格式

| 字段         | 格式                              | 作用     |
| ---------- | ------------------------------- | ------ |
| `@ingroup` | `@ingroup <Group>`              | 文档分组   |
| `@brief`   | `@brief <Desc>`                 | 一行简要描述 |
| `@param`   | `@param <name> [IN/OUT] <desc>` | 参数说明   |
| `@retval`  | `@retval <value> <desc>`        | 返回值说明  |
| `@see`     | `@see <func>`                   | 参考接口   |

#### RT 内部接口
1、注册符号映射关系（pkg_inc）
```C
/**
 * @ingroup runtime_symbols
 * @brief Register variable symbol mapping relationship.
 * @param binHandle [IN] Binary handle (Program pointer).
 * @param hostVar [IN] Host symbol pointer (Device symbol reference).
 * @param deviceVarName [IN] Device symbol name.
 * @param size [IN] Symbol size.
 * @param flags [IN] Symbol attribute flags (bit0: ext; bit1: global).
 * @param reserve [IN] Reserved parameter.
 */
RTS_API void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
    size_t size, uint32_t flags, void *reserve);

// flag: 只存储，暂不使用，编译器调用rt接口，不校验flags，全都注册
bit0 ext
	1：在文件A定义，在文件B中声明为extern的__device__的全局变量。
	0：非extern
bit1 global
	1：global变量，比如 __device__ a
	0：非global变量，比如static、weak修饰的，static __device__ a
```
2、根据hostVar查询符号地址和size信息
```C
/**
 * @ingroup runtime_symbols
 * @brief Lookup symbol information by host variable pointer.
 * @param hostVar [IN] Host symbol pointer (Device symbol reference).
 * @param devPtr [OUT] device symbol address.
 * @param size [OUT] symbol size.
 * @retval ACL_RT_SUCCESS The function is successfully executed.
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found.
 * @retval ACL_ERROR_RT_PARAM_INVALID for error input.
 */
RTS_API rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size);
```

#### SymbolTable 类方法

| 函数签名                                                                                                                            | 说明               |
| ------------------------------------------------------------------------------------------------------------------------------- | ---------------- |
| `rtError_t SymbolTable::Register(void *binHandle, const void *hostVar, const char *deviceVarName, size_t size, uint32_t flags)` | 注册符号到符号表         |
| `rtError_t SymbolTable::Lookup(const void *hostVar, SymbolEntry **entry)`                                                       | 查找符号信息           |
| `rtError_t SymbolTable::GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr)`                                | 获取符号设备地址         |
| `rtError_t SymbolTable::GetSize(const void *hostVar, size_t *size)`                                                             | 获取符号大小           |
| `void SymbolTable::RemoveByBinHandle(void *binHandle)`                                                                          | 按 binHandle 移除符号 |

### 1.6.3、关键数据结构

#### SymbolEntry 结构体（新增）

```cpp
struct SymbolEntry {
    void *binHandle;              // Program 指针（binary handle）
    const void *hostVar;          // host 符号指针（键）
    const char *deviceVarName;    // 设备符号名称（编译器传入的静态字符串，无需动态拷贝）
    uint32_t deviceSymbolOffset;  // 设备符号偏移量
    uint32_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 符号属性标志，是否global/extern
};
```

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

### 1.6.4、异常处理

| 异常场景                        | 处理方式                           | 日志输出                                     |
| --------------------------- | ------------------------------ | ---------------------------------------- |
| symbol 为 NULL               | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| devPtr/size 为 NULL          | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| count == 0                  | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| count > dstMax              | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| kind 非法                     | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| offset + count > symbolSize | 返回 ACL_ERROR_INVALID_PARAM     | 无日志（参数校验）                                |
| 符号未找到                       | 返回 ACL_ERROR_RT_INVALID_SYMBOL | RT_LOG_WARNING "symbol not found"        |
| Program 基地址为 NULL           | 返回 ACL_ERROR_PROGRAM_DATA      | RT_LOG_ERROR "program base addr is null" |
| Context 为 NULL              | 返回 ACL_ERROR_CONTEXT_NULL      | RT_LOG_ERROR "context is null"           |

## 1.7、性能需求

不涉及。符号接口为一次性查询或拷贝操作，不涉及高频调用场景，不引入额外性能开销。

## 1.8、维测需求

**符号未找到**：
```C
COND_RETURN_ERROR_MSG_INNER(it == symbolMap_.end(), RT_ERROR_INVALID_SYMBOL,
    "Symbol hostVar=%p not found in symbol table", hostVar);

ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
```

**符号注册重复：
```C
RT_LOG(RT_LOG_WARNING, "Symbol hostVar=%p already registered, will update", hostVar);
```

**符号拷贝参数校验**：
```C
if (count > dstMax) {
    ACL_LOG_ERROR("[Check][Count]count[%zu] must be smaller than dstMax[%zu]", count, dstMax);
if ((offset + count) > symbolSize) {
    ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]", offset, count, symbolSize);
    
ACL_LOG_ERROR("[Check][MemcpyToSymbolKind]kind[%d] must be ACL_MEMCPY_DEVICE_TO_HOST or ACL_MEMCPY_DEFAULT", static_cast<int32_t>(kind));
ACL_LOG_ERROR("[Check][MemcpyToSymbolKind]kind[%d] must be ACL_MEMCPY_HOST_TO_DEVICE or ACL_MEMCPY_DEFAULT", static_cast<int32_t>(kind));
```

## 1.9、多线程场景

涉及。符号表使用 `std::mutex` 保护，支持多线程并发注册和查找。

**并发场景分析**：
- 多线程并发注册符号：mutex 保护 symbolMap_ 写操作
- 多线程并发查找符号：mutex 保护 symbolMap_ 读操作
- Program 销毁与符号查找并发：RemoveByBinHandle 使用 mutex 保护

**线程安全保证**：
- SymbolTable 所有公共方法均使用 mutex 保护
- 符号查找返回的 SymbolEntry 为稳定引用，不涉及动态分配

## 1.10、资料设计

涉及。需要更新 API 文档，包括IDP和Runtime仓`docs/03_api_ref/`。新增 6 个 ACL 接口的 API 说明，及错误码 `ACL_ERROR_RT_INVALID_SYMBOL` 说明

TODO：确定6个acl接口的管理分类，在内存管理 章节添加？？？

资料中添加约束：
1. 支持芯片类型：310P、A2、A3、A5
2. 异构编译&单体程序
3. 不支持AICPU算子中的全局变量。
4. 支持在aclgraph中使用aclrtMemcpyToSymbolAsync/aclrtMemcpyFromSymbolAsync
5. 不支持GE入图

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

| 测试类别 | 关键测试项                       | 测试方法                                                                                  | 用例类型 |
| :--- | :-------------------------- | :------------------------------------------------------------------------------------ | :--- |
| 功能   | 符号地址查询正常路径                  | Mock rtSymbolLookup 返回成功                                                              | UT   |
| 功能   | 符号大小查询正常路径                  | Mock rtSymbolLookup 返回成功                                                              | UT   |
| 功能   | 符号拷贝正常路径                    | Mock rtSymbolLookup + rtMemcpy 成功                                                     | UT   |
| 功能   | 异步符号拷贝正常路径                  | Mock rtSymbolLookup + rtMemcpyAsync 成功                                                | UT   |
| 功能   | 符号未找到场景                     | Mock rtSymbolLookup 返回 RT_ERROR_INVALID_SYMBOL                                        | UT   |
| 异常   | symbol 为 NULL               | 直接调用，校验返回值                                                                            | UT   |
| 异常   | devPtr/size 为 NULL          | 直接调用，校验返回值                                                                            | UT   |
| 异常   | count == 0                  | 直接调用，校验返回值                                                                            | UT   |
| 异常   | count > dstMax              | 直接调用，校验返回值                                                                            | UT   |
| 异常   | kind 非法                     | 直接调用，校验返回值                                                                            | UT   |
| 异常   | offset + count > symbolSize | Mock rtSymbolLookup 设置 symbolSize，校验返回值                                               | UT   |
| 并发   | 多线程注册符号                     | 使用 SymbolTable 并发注册，校验数据一致性                                                           | UT   |
| 兼容性  | 错误码值校验                      | 验证 ACL_ERROR_RT_INVALID_SYMBOL == 107041                                              | UT   |
| 集成   | Program 销毁清理符号表             | 调用 DevBinaryUnRegister，校验符号表清理                                                        | UT   |
| 功能   | 符号地址查询基本功能                  | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 符号大小查询基本功能                  | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 符号内存拷贝（Host→Device）         | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 符号内存拷贝（Device→Host）         | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 符号内存拷贝异步版本                  | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 多符号并发操作                     | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 符号生命周期管理                    | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 多设备符号查询                     | ST 功能测试用例设计                                                                           | ST   |
| 功能   | 多流符号操作                      | ST 功能测试用例设计                                                                           | ST   |
| 异常   | 符号未注册错误处理                   | ST 功能测试用例设计                                                                           | ST   |
| 异常   | 参数非法错误处理                    | ST 功能测试用例设计                                                                           | ST   |
| 集成   | 符号拷贝与 Kernel 执行联动           | ST 功能测试用例设计                                                                           | ST   |
| 功能   | extern全局变量场景测试              | ST 功能测试用例设计                                                                           | ST   |
| 兼容性  | 芯片兼容性验证                     | Ascend310P/Ascend910B/Ascend910C/Ascend910D<br>符号地址计算正确性<br>内存拷贝正确性<br>Lazy Load 触发机制 | ST   |

---

### ST 功能测试用例设计

#### ST-001：符号地址查询基本功能

**测试目标**：验证 `aclrtGetSymbolAddress` 正确返回设备端符号地址

**前置条件**：
1. Ascend NPU 环境正常
2. 已加载包含全局变量符号的算子二进制
3. 符号已通过 `rtRegisterVariable` 注册

**测试步骤**：
symbol_test_kernel.cpp
```cpp
// Device code
// 全局变量符号（本次需求测试目标）
// 对应 CUDA __device__ 变量定义
__aicore__ half g_test_weights[256];    // 权重数组
__aicore__ int g_test_counter;           // 计数器
__aicore__ half g_test_result[128];     // 结果数组

// Kernel 函数（用于验证符号数据正确性）
// 对应 CUDA __global__ kernel 定义
extern "C" __global__ __aicore__ void symbol_test_kernel(
    __gm__ half* input,    // Global Memory 参数
    __gm__ half* output)

// Host code
int main() {
    // 1. 初始化环境
	aclrtSetDevice(0);
	aclrtCreateStream(&stream);
	
	// 2. 查询符号地址
	void *devPtr_weights = nullptr;
	aclError ret = aclrtGetSymbolAddress(&g_test_weights, &devPtr_weights);
	
	// 3. 验证地址有效性
	void *devPtr_counter = nullptr;
	ret = aclrtGetSymbolAddress(&g_test_counter, &devPtr_counter);
	
	void *devPtr_result = nullptr;
	ret = aclrtGetSymbolAddress(&g_test_result, &devPtr_result);
	
	// 4. 清理
	aclrtDestroyStream(stream);
	aclrtResetDevice(0);
}
```

**预期结果**：
- `aclrtGetSymbolAddress` 返回 `ACL_SUCCESS`
- `devPtr` 非空且为有效的设备内存地址
- 不同符号返回不同地址

> **说明**：
> - `__aicore__` 修饰全局变量，对应 CUDA `__device__`
> - `extern "C" __global__ __aicore__` 修饰 Kernel 函数，对应 CUDA `__global__`
> - `__gm__` 修饰 Kernel 参数指针，表示指向 Global Memory

---

#### ST-002：符号大小查询基本功能

**测试目标**：验证 `aclrtGetSymbolSize` 正确返回符号大小

**前置条件**：同 ST-001

**测试步骤**：

```cpp
// 1. 初始化环境
...

// 2. 查询符号大小
size_t size_weights = 0;
aclError ret = aclrtGetSymbolSize(&g_test_weights, &size_weights);
// 预期: size_weights = 256 * sizeof(float) = 1024

size_t size_counter = 0;
ret = aclrtGetSymbolSize(&g_test_counter, &size_counter);
// 预期: size_counter = sizeof(int) = 4

size_t size_result = 0;
ret = aclrtGetSymbolSize(&g_test_result, &size_result);
// 预期: size_result = 128 * sizeof(float) = 512
```

**预期结果**：
- 返回 `ACL_SUCCESS`
- size 与编译时定义的大小一致
- 大小可用于后续拷贝边界校验

---

#### ST-003：符号内存拷贝（Host→Device）

**测试目标**：验证 `aclrtMemcpyToSymbol` 正确将 Host 数据拷贝到设备符号

**前置条件**：同 ST-001

**测试步骤**：

```cpp
// 1. 准备 Host 数据
float host_weights[256];
for (int i = 0; i < 256; i++) {
    host_weights[i] = (float)i * 0.1f;
}

// 2. 拷贝到符号
aclError ret = aclrtMemcpyToSymbol(
    &g_test_weights,         // 符号
    host_weights,            // Host 数据
    sizeof(host_weights),    // 拷贝大小
    0,                       // 偏移
    ACL_MEMCPY_HOST_TO_DEVICE);

// 3. 验证拷贝结果（通过 Kernel 或 Device→Host 读取）
float verify_data[256];
ret = aclrtMemcpyFromSymbol(
    verify_data, sizeof(verify_data),
    &g_test_weights, sizeof(host_weights), 0,
    ACL_MEMCPY_DEVICE_TO_HOST);

// 4. 比对数据
for (int i = 0; i < 256; i++) {
    assert(verify_data[i] == host_weights[i]);
}
```

**预期结果**：
- 拷贝返回 `ACL_SUCCESS`
- Device→Host 读取数据与原始数据一致
- 数据正确写入设备符号内存

---

#### ST-004：符号内存拷贝（Device→Host）

**测试目标**：验证 `aclrtMemcpyFromSymbol` 正确从设备符号读取数据

**前置条件**：
- 已通过 ST-003 将数据写入符号

**测试步骤**：

```cpp
// 1. 符号中已有数据（ST-003 写入）

// 2. 从符号读取到 Host
float host_read[256];
aclError ret = aclrtMemcpyFromSymbol(
    host_read, sizeof(host_read),
    &g_test_weights, sizeof(host_read), 0,
    ACL_MEMCPY_DEVICE_TO_HOST);

// 3. 验证读取数据
for (int i = 0; i < 256; i++) {
    assert(host_read[i] == (float)i * 0.1f);  // 与写入数据一致
}

// 4. 测试部分读取（带偏移）
float partial_read[64];
ret = aclrtMemcpyFromSymbol(
    partial_read, sizeof(partial_read),
    &g_test_weights, sizeof(partial_read), 128,  // offset=128
    ACL_MEMCPY_DEVICE_TO_HOST);

// 5. 验证偏移读取
for (int i = 0; i < 64; i++) {
    assert(partial_read[i] == (float)(128 + i) * 0.1f);
}
```

**预期结果**：
- 读取返回 `ACL_SUCCESS`
- 读取数据与写入数据一致
- 带偏移读取正确获取指定位置数据

---

#### ST-005：符号内存拷贝异步版本

**测试目标**：验证异步符号拷贝在 Stream 中正确执行

**前置条件**：
- 已创建有效 Stream

**测试步骤**：

```cpp
// 1. 初始化 + 创建 Stream
aclrtStream stream1, stream2;
aclrtCreateStream(&stream1);
aclrtCreateStream(&stream2);

// 2. 异步拷贝到符号（多流并行）
float data1[128], data2[128];
// ... 准备数据

aclrtMemcpyToSymbolAsync(&g_test_weights, data1, sizeof(data1), 
                          0, ACL_MEMCPY_HOST_TO_DEVICE, stream1);
aclrtMemcpyToSymbolAsync(&g_test_weights, data2, sizeof(data2), 
                          128, ACL_MEMCPY_HOST_TO_DEVICE, stream2);  // 写不同偏移

// 3. 异步读取符号
float async_read[256];
aclrtMemcpyFromSymbolAsync(async_read, sizeof(async_read),
                            &g_test_weights, sizeof(async_read), 0,
                            ACL_MEMCPY_DEVICE_TO_HOST, stream1);

// 4. 流同步
aclrtSynchronizeStream(stream1);
aclrtSynchronizeStream(stream2);

// 5. 验证数据（同步完成后才可访问）
for (int i = 0; i < 128; i++) {
    assert(async_read[i] == data1[i]);
    assert(async_read[128 + i] == data2[i]);
}
```

**预期结果**：
- 异步拷贝返回 `ACL_SUCCESS`
- 流同步后数据正确
- 多流并行写入不互相干扰（不同偏移）
- 异步操作与同步操作行为一致

---

#### ST-006：多符号并发操作

**测试目标**：验证多符号并发操作不互相干扰

**测试步骤**：

```cpp
// 1. 同时操作多个符号
aclrtStream stream;
aclrtCreateStream(&stream);

float weights_data[256];
float counter_data = 100;
float result_data[128];

// 并发拷贝到不同符号（同一 Stream，顺序执行）
aclrtMemcpyToSymbolAsync(&g_test_weights, weights_data, sizeof(weights_data),
                          0, ACL_MEMCPY_HOST_TO_DEVICE, stream);
aclrtMemcpyToSymbolAsync(&g_test_counter, &counter_data, sizeof(counter_data),
                          0, ACL_MEMCPY_HOST_TO_DEVICE, stream);
aclrtMemcpyToSymbolAsync(&g_test_result, result_data, sizeof(result_data),
                          0, ACL_MEMCPY_HOST_TO_DEVICE, stream);

aclrtSynchronizeStream(stream);

// 2. 验证各符号数据独立正确
float verify_weights[256], verify_result[128];
int verify_counter;

aclrtMemcpyFromSymbol(verify_weights, sizeof(verify_weights),
                       &g_test_weights, sizeof(verify_weights), 0,
                       ACL_MEMCPY_DEVICE_TO_HOST);
aclrtMemcpyFromSymbol(&verify_counter, sizeof(verify_counter),
                       &g_test_counter, sizeof(verify_counter), 0,
                       ACL_MEMCPY_DEVICE_TO_HOST);
aclrtMemcpyFromSymbol(verify_result, sizeof(verify_result),
                       &g_test_result, sizeof(verify_result), 0,
                       ACL_MEMCPY_DEVICE_TO_HOST);

// 3. 验证数据一致
assert(memcmp(verify_weights, weights_data, sizeof(weights_data)) == 0);
assert(verify_counter == counter_data);
assert(memcmp(verify_result, result_data, sizeof(result_data)) == 0);
```

---

#### ST-007：符号生命周期管理TODO

**测试目标**：验证 Binary 销毁后符号失效

**前置条件**：同 ST-001

**测试步骤**：

```cpp
// 1. 加载 Binary + 查询符号地址
aclrtBinHandle bin;
aclrtBinaryLoadFromFile("symbol_test_kernel.o", nullptr, &bin);

void *devPtr = nullptr;
aclrtGetSymbolAddress(&g_test_weights, &devPtr);
// devPtr 有效

// 2. 销毁 Binary
aclrtBinaryUnload(bin);

// 3. 尝试再次查询符号（预期失败）
void *devPtr_after = nullptr;
aclError ret = aclrtGetSymbolAddress(&g_test_weights, &devPtr_after);

// 4. 验证错误码
assert(ret == ACL_ERROR_RT_INVALID_SYMBOL);  // 符号未找到

// 5. 尝试使用旧地址拷贝（预期失败或返回错误）
float test_data[10];
ret = aclrtMemcpy(test_data, sizeof(test_data), 
                   devPtr, sizeof(test_data), 
                   ACL_MEMCPY_DEVICE_TO_HOST);
// 预期: 失败（地址已无效）
```

**预期结果**：
- Binary 销毁后，符号查询返回 `ACL_ERROR_RT_INVALID_SYMBOL`
- 符号地址被清理，无法再次查询
- 使用旧地址操作设备内存失败


#### ST-008：多设备符号查询

**测试目标**：验证多设备环境下符号地址正确

**前置条件**：
- 多卡环境（至少 2 张 NPU）

**测试步骤**：

```cpp
// 1. 查询设备数量
uint32_t deviceCount;
aclrtGetDeviceCount(&deviceCount);
assert(deviceCount >= 2);

// 2. 切换到 Device 0
aclrtSetDevice(0);
void *devPtr0 = nullptr;
aclrtGetSymbolAddress(&g_test_weights, &devPtr0);

// 3. 切换到 Device 1
aclrtSetDevice(1);
void *devPtr1 = nullptr;
aclError ret = aclrtGetSymbolAddress(&g_test_weights, &devPtr1);
// 预期: 成功，地址不同于 Device 0

// 4. 验证地址不同
assert(devPtr0 != devPtr1);  // 不同设备，不同地址
```

**预期结果**：
- 不同设备符号地址不同

---

#### ST-009：多流符号操作

**测试目标**：验证多 Stream 并行操作符号正确

**测试步骤**：

```cpp
// 1. 创建多个 Stream
aclrtStream streams[4];
for (int i = 0; i < 4; i++) {
    aclrtCreateStream(&streams[i]);
}

// 2. 各 Stream 操作符号不同偏移区
float data[4][64];
for (int i = 0; i < 4; i++) {
    // 准备数据
    for (int j = 0; j < 64; j++) data[i][j] = i * 100 + j;
    
    // 异步拷贝到符号不同区
    aclrtMemcpyToSymbolAsync(&g_test_weights, data[i], sizeof(data[i]),
                              i * 64, ACL_MEMCPY_HOST_TO_DEVICE, streams[i]);
}

// 3. 同步所有 Stream
for (int i = 0; i < 4; i++) {
    aclrtSynchronizeStream(streams[i]);
}

// 4. 验证各区数据正确
float verify[256];
aclrtMemcpyFromSymbol(verify, sizeof(verify), 
                       &g_test_weights, sizeof(verify), 0,
                       ACL_MEMCPY_DEVICE_TO_HOST);

for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 64; j++) {
        assert(verify[i * 64 + j] == data[i][j]);
    }
}
```

---

#### ST-010：符号未注册错误处理

**测试目标**：验证未注册符号的正确错误处理

**前置条件**：
- 已加载 Binary，但符号未注册

**测试步骤**：

```cpp
// 1. 查询未注册的符号
void *devPtr = nullptr;
float fake_symbol;
aclError ret = aclrtGetSymbolAddress(&fake_symbol, &devPtr);

// 2. 验证错误码
assert(ret == ACL_ERROR_RT_INVALID_SYMBOL);

// 3. 尝试拷贝到未注册符号
float data[10];
ret = aclrtMemcpyToSymbol(&fake_symbol, data, sizeof(data), 
                           0, ACL_MEMCPY_HOST_TO_DEVICE);
assert(ret == ACL_ERROR_RT_INVALID_SYMBOL);
```

**预期结果**：
- 未注册符号查询返回 `ACL_ERROR_RT_INVALID_SYMBOL`
- 未注册符号拷贝返回正确错误码
- 不导致程序崩溃或内存错误

#### ST-011：符号拷贝与 Kernel 执行联动

**测试目标**：验证符号拷贝与 Kernel 执行的正确联动

**前置条件**：同 ST-001

**测试步骤**：

```cpp
// 1. 初始化
aclrtSetDevice(0);
aclrtCreateStream(&stream);
aclrtBinHandle bin;
aclrtBinaryLoadFromFile("symbol_test_kernel.o", nullptr, &bin);

// 2. 获取 Kernel Function
aclrtFuncHandle func;
aclrtBinaryGetFunction(bin, "symbol_test_kernel", &func);

// 3. 准备输入数据并拷贝到符号
float weights[256];
for (int i = 0; i < 256; i++) weights[i] = (float)i;

aclrtMemcpyToSymbol(&g_test_weights, weights, sizeof(weights),
                     0, ACL_MEMCPY_HOST_TO_DEVICE);

// 4. 分配 Kernel 输入输出内存
void *input_dev, *output_dev;
aclrtMalloc(&input_dev, 256 * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
aclrtMalloc(&output_dev, 128 * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);

// 5. 准备输入数据
float input_host[256];
aclrtMemcpy(input_dev, 256 * sizeof(float), input_host, 256 * sizeof(float),
             ACL_MEMCPY_HOST_TO_DEVICE);

// 6. 执行 Kernel（使用符号数据）
aclrtLaunchKernel(func, 48, stream, nullptr, ...);

// 7. 同步等待完成
aclrtSynchronizeStream(stream);

// 8. 读取输出结果
float output_host[128];
aclrtMemcpy(output_host, sizeof(output_host), output_dev, sizeof(output_host),
             ACL_MEMCPY_DEVICE_TO_HOST);

// 9. 从符号读取结果验证
float result_from_symbol[128];
aclrtMemcpyFromSymbol(result_from_symbol, sizeof(result_from_symbol),
                       &g_test_result, sizeof(result_from_symbol), 0,
                       ACL_MEMCPY_DEVICE_TO_HOST);

// 10. 验证数据正确性
// ... 业务逻辑验证
```

**预期结果**：
- 符号数据正确传递到 Kernel
- Kernel 执行使用符号数据产生正确结果
- Kernel 执行后符号数据可被读回验证
- 符号拷贝与 Kernel 执行顺序正确（Stream 顺序执行）

#### ST-012：extern全局变量场景测试

**测试目标**：
验证多文件 -dc编译到一个binHandle文件，extern全局变量是否可正常使用符号接口

验证多文件-c编译到3个binHandle文件，编译时不报错，运行时报错符号找不到

#### ST-013：芯片兼容性验证

**测试目标**：Ascend310P/Ascend910B/Ascend910C/Ascend910D
符号地址计算正确性
内存拷贝正确性
Lazy Load 触发机制

---

### ST 异常测试用例

| 用例编号   | 异常场景                        | 测试方法                                                 | 预期结果                         |
| ------ | --------------------------- | ---------------------------------------------------- | ---------------------------- |
| ST-E01 | symbol 为 NULL               | `aclrtGetSymbolAddress(NULL, &devPtr)`               | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E02 | devPtr 为 NULL               | `aclrtGetSymbolAddress(&symbol, NULL)`               | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E03 | count > dstMax              | `aclrtMemcpyFromSymbol(dst, 100, &symbol, 200, ...)` | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E04 | count == 0                  | `aclrtMemcpyToSymbol(&symbol, src, 0, ...)`          | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E05 | offset + count > symbolSize | 偏移 + 拷贝大小超出符号边界                                      | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E06 | kind 非法值                    | kind = 999                                           | 返回 `ACL_ERROR_INVALID_PARAM` |
| ST-E07 | stream 为 NULL（异步接口）         | `aclrtMemcpyFromSymbolAsync(..., NULL)`              | 返回 `ACL_ERROR_INVALID_PARAM` |
