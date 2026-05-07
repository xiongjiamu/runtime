# CANN Runtime 核心概念详解：binHandle、Program、Kernel

本文档详细解释 CANN Runtime 中的核心概念：Binary、binHandle、Program、Kernel、funcHandle 等，并通过示例说明其使用方式。

---

## 一、核心概念解释

### 1. Binary（二进制文件）

**定义**：编译器生成的设备端可执行代码文件，包含 kernel 函数和符号信息。

```
┌─────────────────────────────────────────────────────────────┐
│                    Binary 文件结构                           │
│                                                              │
│  .text section   - kernel 函数代码（可执行指令）              │
│  .data section   - 已初始化的全局变量                         │
│  .bss section    - 未初始化的全局变量                         │
│  .rodata section - 常量数据                                   │
│  .symtab section - 符号表（函数名、变量名、偏移量）            │
│  .strtab section - 符号名称字符串表                           │
└─────────────────────────────────────────────────────────────┘
```

**类比**：类似于 CUDA 的 **fatbin**（fat binary），包含多个架构的 GPU 代码。

**文件格式**：
- `.o` 文件：ELF 格式的目标文件
- `.so` 文件：共享库文件
- 支持的 Magic Number：
  - `ACL_RT_BINARY_MAGIC_ELF_AICORE (0x43554245U)` - AI Core ELF
  - `ACL_RT_BINARY_MAGIC_ELF_VECTOR_CORE (0x41415246U)` - Vector Core ELF
  - `ACL_RT_BINARY_MAGIC_ELF_CUBE_CORE (0x41494343U)` - Cube Core ELF

---

### 2. binHandle（二进制句柄）

**定义**：`aclrtBinHandle` 是 `void*` 类型，指向 **Program 对象**，是 Binary 加载后的管理句柄。

```cpp
// 定义 (acl_rt.h:383)
typedef void* aclrtBinHandle;  // 实际指向 Program 对象

// 使用方式
aclrtBinHandle binHandle;
aclrtBinaryLoad(binary, &binHandle);  // 加载 binary，返回 binHandle
```

**本质**：
```cpp
// Runtime 内部实现
aclError aclrtBinaryLoad(const aclrtBinary binary, aclrtBinHandle *binHandle) {
    Program *prog = new ElfProgram();  // 创建 Program 对象
    prog->LoadBinary(binary);          // 加载并解析 binary
    *binHandle = static_cast<void*>(prog);  // 返回 Program 指针
}
```

**类比**：类似于 CUDA 的 **fatbinHandle**，通过 `__cudaRegisterFatBinary` 返回。

**生命周期**：
- 创建：`aclrtBinaryLoad` / `aclrtBinaryLoadFromFile` / `aclrtBinaryLoadFromData`
- 使用：`aclrtBinaryGetFunction`、符号注册、符号查询
- 销毁：`aclrtBinaryUnLoad`

---

### 3. Program（程序对象）

**定义**：Runtime 内部的核心类，管理一个已加载的 Binary 文件，提供 kernel 查询、符号查询、地址管理等功能。

```cpp
// Program 类定义 (src/runtime/core/inc/kernel/program.hpp)
class Program : public NoCopy {
public:
    // 二进制数据管理
    void *binary_;              // binary 数据指针
    uint64_t binarySize_;       // binary 大小
    
    // kernel 管理
    RtKernel *kernels_;         // kernel 数组（从 ELF 解析）
    uint32_t kernelNum_;        // kernel 数量
    
    // 地址管理
    void *baseAddrAlign_[MAX_DEVICE_NUM];  // 每个 device 的基地址
    
    // 符号查询
    virtual uint32_t SymbolOffset(const void *symbol, uint32_t &length);
    
    // kernel 查询
    virtual rtError_t GetKernel(const void *symbol, RtKernel &kernel);
    
    // 基地址获取
    const void *GetBinAlignBaseAddr(uint32_t deviceId);
};
```

**关键成员说明**：

| 成员 | 类型 | 说明 |
|-----|------|------|
| `binary_` | `void*` | 原始 binary 数据的内存指针 |
| `binarySize_` | `uint64_t` | binary 数据大小 |
| `kernels_` | `RtKernel*` | 从 ELF 解析的 kernel 函数数组 |
| `baseAddrAlign_` | `void*[MAX_DEVICE_NUM]` | binary 加载到各 NPU 的基地址 |

**Program 子类**：

```cpp
// PlainProgram - 简单 binary（非 ELF 格式）
class PlainProgram : public Program {
    uint32_t SymbolOffset(const void *symbol, uint32_t &length) override;
    // 直接返回 symbol 相对于 binary 的偏移
};

// ElfProgram - ELF 格式 binary
class ElfProgram : public Program {
    uint32_t SymbolOffset(const void *symbol, uint32_t &length) override;
    // 从 kernels_[] 数组查找符号偏移量
    // 从 ELF .symtab 解析符号信息
};
```

---

### 4. Kernel（内核函数）

**定义**：运行在 NPU 上的计算函数，类似于 CUDA 的 kernel 函数。

```cpp
// RtKernel 结构体定义 (src/runtime/core/inc/kernel/elf.hpp:336-341)
struct RtKernel final {
    char_t *name;         // kernel 名称，如 "matmul_kernel"
    int32_t offset;       // kernel 在 binary 中的偏移量
    int32_t length;       // kernel 代码长度
    RtKernelMetaInfo metaInfo;  // kernel 元信息
};

// RtKernelMetaInfo 结构体
struct RtKernelMetaInfo {
    uint32_t funcType;        // kernel 函数类型
    uint32_t crossCoreSync;   // 跨核同步标志
    uint32_t taskRation;      // AIC:AIV 任务比例
    const void *dfxAddr;      // DFX 数据地址
    uint16_t dfxSize;         // DFX 数据大小
    uint16_t userArgsNum;     // 用户参数数量
    uint32_t kernelVfType;    // kernel 矢量浮点类型
    uint32_t shareMemSize;    // 共享内存大小
    int32_t elfDataFlag;      // ELF 数据标志
    uint32_t minStackSize;    // 最小栈大小
    uint64_t functionEntry;   // 函数入口地址
    KernelFunctionEntryType funcEntryType;  // 入口类型
    uint32_t schedMode;       // 调度模式
};
```

**类比**：CUDA 的 kernel 函数，通过 `__global__` 定义。

**Kernel 解析流程**：

```mermaid
flowchart TD
    A["Binary 文件<br>.text section"] --> B["ProcessObject()<br>解析 ELF"]
    B --> C["遍历 .symtab 符号表"]
    C --> D["筛选 STT_FUNC 类型符号"]
    D --> E["提取 kernel 信息<br>name + offset + length"]
    E --> F["存入 kernels_[] 数组"]
    F --> G["kernelNum_ 记录数量"]
```

---

### 5. funcHandle（函数句柄）

**定义**：`aclrtFuncHandle` 是 `void*` 类型，指向特定 kernel 函数的信息，用于 kernel launch。

```cpp
// 定义 (acl_rt.h:384)
typedef void* aclrtFuncHandle;  // 指向 kernel 函数信息

// 使用方式
aclrtFuncHandle funcHandle;
aclrtBinaryGetFunction(binHandle, "matmul_kernel", &funcHandle);  // 获取 kernel handle
aclrtLaunchKernel(funcHandle, ...);  // 启动 kernel
```

**本质**：
```cpp
// Runtime 内部实现
aclError aclrtBinaryGetFunction(const aclrtBinHandle binHandle, const char *kernelName,
                                 aclrtFuncHandle *funcHandle) {
    Program *prog = static_cast<Program*>(binHandle);
    RtKernel kernel;
    prog->GetKernel(kernelName, kernel);  // 从 kernels_[] 查找
    *funcHandle = static_cast<void*>(&kernel);  // 返回 kernel 信息
}
```

---

## 二、概念关系图

```
┌─────────────────────────────────────────────────────────────┐
│                    用户代码                                  │
│                                                              │
│  aclrtBinaryLoad(binary, &binHandle)                        │
│  aclrtBinaryGetFunction(binHandle, kernelName, &funcHandle) │
│  aclrtLaunchKernel(funcHandle, ...)                         │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│                    ACL Runtime                               │
│                                                              │
│  binHandle ──────────► Program 对象                          │
│                          ├── binary_ (原始数据)               │
│                          ├── kernels_[] (kernel数组)          │
│                          ├── baseAddrAlign_[] (设备地址)      │
│                          └── SymbolOffset() (符号查询)        │
│                                                              │
│  funcHandle ────────► Kernel 信息                            │
│                          ├── name (kernel名称)                │
│                          ├── offset (偏移量)                  │
│                          └── length (长度)                    │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│                    NPU 设备端                                 │
│                                                              │
│  baseAddr + offset ──► kernel 代码地址                       │
│  baseAddr + varOffset ─► 变量符号地址                        │
└─────────────────────────────────────────────────────────────┘
```

---

## 三、地址计算机制

### 1. 设备端基地址获取

```cpp
// Program 加载到设备时设置基地址
rtError_t Program::LoadToDevice(Device *device) {
    uint32_t deviceId = device->Id_();
    // Driver 将 binary 加载到 NPU 内存
    void *devAddr = device->Driver()->DevMemAlloc(binarySize_, deviceId);
    device->Driver()->DevMemCopy(devAddr, binary_, binarySize_, deviceId);
    
    // 记录基地址
    baseAddrAlign_[deviceId] = devAddr;
}
```

### 2. Kernel 地址计算

```
kernelDevAddr = baseAddrAlign_[deviceId] + kernel.offset

示例:
  - baseAddrAlign_[0] = 0x7F000000 (NPU 设备地址)
  - kernel.offset = 0x1000 (kernel 在 binary 内的偏移)
  - kernelDevAddr = 0x7F000000 + 0x1000 = 0x7F001000
```

### 3. 符号地址计算

```
symbolDevAddr = baseAddrAlign_[deviceId] + symbolOffset

示例:
  - baseAddrAlign_[0] = 0x7F000000
  - symbolOffset = 0x2000 (变量符号在 binary 内的偏移)
  - symbolDevAddr = 0x7F000000 + 0x2000 = 0x7F002000
```

---

## 四、完整使用示例

```cpp
// ===== 1. 准备 Binary 数据 =====
// 编译器生成的 .o 或 .so 文件（包含 kernel 函数和符号）
size_t binarySize = ...;
void* binaryData = LoadBinaryFromFile("my_kernel.o");

// ===== 2. 加载 Binary，获取 binHandle =====
aclrtBinHandle binHandle;
aclError ret = aclrtBinaryLoad(binaryData, &binHandle);
// 此时 Runtime 创建 Program 对象：
// - 解析 ELF 符号表，提取 kernel 函数信息到 kernels_[]
// - 记录 baseAddrAlign_[deviceId]（设备端基地址）

// ===== 3. 注册符号（编译器自动生成的代码）=====
// 编译器在用户代码中插入以下调用：
rtRegisterVariable(binHandle, &hostWeights, "deviceWeights", 
                   256 * sizeof(float), 0, NULL);
// Runtime 执行：
// - Program::SymbolOffset("deviceWeights") 获取偏移量
// - 创建 SymbolEntry 并存入 SymbolTable

// ===== 4. 获取 Kernel Handle =====
aclrtFuncHandle funcHandle;
ret = aclrtBinaryGetFunction(binHandle, "matmul_kernel", &funcHandle);
// Runtime 执行：
// - Program::GetKernel("matmul_kernel") 从 kernels_[] 查找
// - 返回包含 offset、length 的 kernel 信息

// ===== 5. 使用符号接口（参数初始化）=====
float hostWeights[256] = {...};
ret = aclrtMemcpyToSymbol(deviceWeights, hostWeights, 
                          256 * sizeof(float), 0, ACL_MEMCPY_HOST_TO_DEVICE);
// Runtime 执行：
// - SymbolTable::Lookup(&hostWeights) 查找符号
// - 计算 devAddr = baseAddrAlign_[deviceId] + offset
// - rtMemcpy(hostWeights → devAddr)

// ===== 6. 启动 Kernel =====
uint32_t blockDim[3] = {16, 16, 1};
void* argsData = ...;  // kernel 参数
size_t argsSize = ...;
ret = aclrtLaunchKernel(funcHandle, blockDim, argsData, argsSize, stream);
// Runtime 执行：
// - 计算 kernelAddr = baseAddrAlign_[deviceId] + kernel.offset
// - 提交 kernel 执行任务到 stream

// ===== 7. 读取结果（从符号拷贝）=====
float hostResult[256];
ret = aclrtMemcpyFromSymbol(hostResult, 256 * sizeof(float), 
                             deviceResult, 256 * sizeof(float), 0, 
                             ACL_MEMCPY_DEVICE_TO_HOST);

// ===== 8. 卸载 Binary =====
ret = aclrtBinaryUnLoad(binHandle);
// Runtime 执行：
// - SymbolTable::RemoveByBinHandle(binHandle) 清理符号
// - Program::Dereference() 销毁 Program 对象
```

---

## 五、与 CUDA 对比

| CUDA | CANN | 说明 |
|-----|------|------|
| fatbin | Binary | 编译生成的设备代码文件 |
| `__cudaRegisterFatBinary` | `aclrtBinaryLoad` | 加载 binary，返回 handle |
| fatbinHandle | `aclrtBinHandle` (Program*) | Binary 加载后的管理句柄 |
| `__cudaRegisterFunction` | 隐式注册 | Ascend 自动解析 kernel 信息 |
| `cudaLaunchKernel` | `aclrtLaunchKernel` | 启动 kernel 执行 |
| `__cudaRegisterVar` | `rtRegisterVariable` | 注册变量符号 |
| kernel function | `RtKernel` 结构体 | kernel 函数信息 |
| kernel entry | `funcHandle` | kernel 函数句柄 |

---

## 六、数据流转示意图

```mermaid
flowchart LR
    subgraph 编译阶段
        A["编译器<br>Ascend C/C++"] --> B["Binary 文件<br>.o/.so"]
        B --> C["包含:<br>.text (kernel)<br>.symtab (符号表)"]
    end
    
    subgraph 加载阶段
        D["aclrtBinaryLoad"] --> E["创建 Program 对象"]
        E --> F["解析 ELF 符号表<br>提取 kernels_[]"]
        E --> G["返回 binHandle<br>= Program*"]
    end
    
    subgraph 使用阶段
        H["aclrtBinaryGetFunction<br>binHandle + kernelName"] --> I["查找 kernels_[]<br>返回 funcHandle"]
        J["rtRegisterVariable<br>binHandle + hostVar"] --> K["Program::SymbolOffset<br>获取偏移量"]
        K --> L["存入 SymbolTable"]
        M["aclrtLaunchKernel<br>funcHandle"] --> N["计算地址<br>baseAddr + offset"]
        N --> O["提交到 NPU 执行"]
    end
    
    B --> D
    G --> H
    G --> J
    I --> M
```

---

## 七、关键代码位置参考

| 文件路径 | 说明 |
|---------|------|
| `include/external/acl/acl_rt.h:383` | `aclrtBinHandle` 定义 |
| `include/external/acl/acl_rt.h:384` | `aclrtFuncHandle` 定义 |
| `src/runtime/core/inc/kernel/program.hpp` | `Program` 类定义 |
| `src/runtime/core/inc/kernel/elf.hpp:336` | `RtKernel` 结构体定义 |
| `src/runtime/core/src/kernel/program.cc` | `Program` 类实现 |
| `src/runtime/core/src/symbol/symbol_table.cpp` | 符号表实现 |

---

## 八、常见问题

### Q1: binHandle 和 Program 是什么关系？

**答案**：`binHandle` 就是 `Program*`（Program 对象指针）。用户通过 `aclrtBinaryLoad` 获得 `binHandle`，Runtime 内部创建 `Program` 对象并将指针返回。

### Q2: 多个 Device 可以共用同一个 binHandle 吗？

**答案**：可以。`Program` 对象维护 `baseAddrAlign_[MAX_DEVICE_NUM]` 数组，每个 device 有独立的基地址。同一个 binHandle 可以在不同 device 上执行 kernel。

### Q3: funcHandle 的生命周期？

**答案**：`funcHandle` 依赖于 `binHandle` 的生命周期。`aclrtBinaryUnLoad` 销毁 `Program` 后，`funcHandle` 变为无效指针。

### Q4: Kernel 和符号有什么区别？

**答案**：
- **Kernel**：可执行的函数代码（`.text` section），用于计算
- **符号**：变量数据（`.data/.bss/.rodata` section），用于参数传递和结果存储

### Q5: 为什么符号注册需要传入 size？

**答案**：编译器知道变量大小，在生成注册代码时传入。Runtime 不从 ELF 解析大小（当前实现限制），依赖编译器提供。

---

## 九、总结

| 概念 | 本质 | 类比 CUDA |
|-----|------|----------|
| Binary | 设备端可执行代码文件 | fatbin |
| binHandle | Program 对象指针 | fatbinHandle |
| Program | Binary 加载管理器 | CUDA Runtime 内部 |
| Kernel | NPU 计算函数 | `__global__` 函数 |
| funcHandle | Kernel 函数信息指针 | kernel function pointer |
| baseAddrAlign_ | 设备端基地址数组 | fatbin base address |