# CANN Runtime ELF 解析分析：kernels_ 结构详解

本文档分析 CANN Runtime 中 ELF 二进制文件解析后的 `kernels_` 数组结构，明确其包含的内容范围及局限性。

---

## 一、关键发现

**核心结论**：`kernels_` 数组只包含 **kernel 函数**，不包含全局变量。

---

## 二、筛选逻辑分析

### 核心筛选函数 (elf.cc:313-318)

```cpp
static bool CheckKernelAttr(const Elf_Internal_Sym * const pSym)
{
    return ((ELF_ST_TYPE(pSym->st_info) == static_cast<uint32_t>(STT_FUNC)) &&   // 只筛选函数类型
        (ELF_ST_BIND(pSym->st_info) == static_cast<uint32_t>(STB_GLOBAL)) &&    // 只筛选全局绑定
        (ELF_STV_TYPE(pSym->st_other) != static_cast<uint32_t>(STV_HIDDEN)) &&   // 不包含隐藏符号
        (pSym->st_name != 0ULL));                                                 // 符号名非空
}
```

### 符号类型筛选规则

| 符号类型 | ELF 常量 | 是否存入 kernels_ | 说明 |
|---------|----------|------------------|------|
| 函数符号 | `STT_FUNC` | ✅ 存入 | kernel 函数 |
| 变量符号 | `STT_OBJECT` | ❌ 不存入 | 已初始化全局变量 |
| 未初始化变量 | `STT_COMMON` | ❌ 不存入 | 未初始化全局变量 |
| Section 符号 | `STT_SECTION` | ❌ 不存入 | Section 引用 |

### 符号绑定筛选规则

| 符号绑定 | ELF 常量 | 是否存入 kernels_ | 说明 |
|---------|----------|------------------|------|
| 全局绑定 | `STB_GLOBAL` | ✅ 存入 | 对外可见的 kernel |
| 局部绑定 | `STB_LOCAL` | ❌ 不存入 | 内部辅助函数 |
| 弱绑定 | `STB_WEAK` | ❌ 不存入 | 弱符号 |

---

## 三、算子 .o 文件解析示例

假设有一个 `matmul.o` 算子二进制文件，编译后包含以下符号：

### ELF 符号表 (.symtab) 内容

```
┌─────────────────────────────────────────────────────────────────────┐
│ 符号名称              │ 类型        │ 绑定    │ 可见性  │ 值     │ 大小  │
│───────────────────────│────────────│────────│────────│────────│──────│
│ matmul_kernel         │ STT_FUNC   │ GLOBAL │ DEFAULT │ 0x1000 │ 2048 │ ← ✅ 存入 kernels_[0]
│ matmul_kernel_tiling  │ STT_FUNC   │ GLOBAL │ DEFAULT │ 0x2000 │ 1024 │ ← ✅ 存入 kernels_[1]
│ matmul_kernel_init    │ STT_FUNC   │ LOCAL  │ DEFAULT │ 0x3000 │ 512  │ ← ❌ 不存入（LOCAL绑定）
│ hidden_helper         │ STT_FUNC   │ GLOBAL │ HIDDEN  │ 0x4000 │ 256  │ ← ❌ 不存入（HIDDEN可见性）
│ g_weights             │ STT_OBJECT │ GLOBAL │ DEFAULT │ 0x5000 │ 4096 │ ← ❌ 不存入（非STT_FUNC）
│ g_bias                │ STT_OBJECT │ GLOBAL │ DEFAULT │ 0x6000 │ 1024 │ ← ❌ 不存入（非STT_FUNC）
│ g_result              │ STT_OBJECT │ GLOBAL │ DEFAULT │ 0x7000 │ 2048 │ ← ❌ 不存入（非STT_FUNC）
│ g_sysPrintFifoSpace   │ STT_OBJECT │ GLOBAL │ DEFAULT │ 0x8000 │ 64   │ ← ❌ 不存入，但特殊处理
│ g_sysFftsAddr         │ STT_OBJECT │ GLOBAL │ DEFAULT │ 0x9000 │ 8    │ ← ❌ 不存入，但特殊处理
└─────────────────────────────────────────────────────────────────────┘
```

### 解析后 kernels_ 数组结构

```cpp
// 解析结果
kernels_ = new RtKernel[2];           // 只有 2 个符合条件的 kernel 函数
elfData_->kernel_num = 2;             // kernel 数量计数

// kernels_[0] - 主 kernel 函数
kernels_[0] = {
    .name = "matmul_kernel",          // 函数名（来自 .strtab）
    .offset = 0x1000,                 // 在 .text section 的偏移量
    .length = 2048,                   // 函数代码长度（字节）
    .metaInfo = {                     // RtKernelMetaInfo 元信息
        .funcType = AICORE_FUNC,      // 函数类型（AI Core / AI CPU）
        .crossCoreSync = 0,           // 跨核同步标志
        .taskRation = 0,              // AIC:AIV 任务比例
        .dfxAddr = nullptr,           // DFX 调试数据地址
        .dfxSize = 0,                 // DFX 数据大小
        .userArgsNum = 3,             // 用户参数数量
        .kernelVfType = 0,            // kernel 矢量浮点类型
        .shareMemSize = 0,            // 共享内存大小
        .elfDataFlag = 0,             // ELF 数据标志
        .minStackSize = 8192,         // 最小栈大小
        .functionEntry = 0x1000,      // 函数入口地址（同 offset）
        .funcEntryType = TILING_KEY,  // 入口类型
        .schedMode = 0                // 调度模式
    }
};

// kernels_[1] - tiling kernel 函数
kernels_[1] = {
    .name = "matmul_kernel_tiling",
    .offset = 0x2000,
    .length = 1024,
    .metaInfo = {...}
};

// ⚠️ 注意：g_weights、g_bias、g_result 等变量不在 kernels_ 中！
```

---

## 四、全局变量符号的处理方式

### 1. 特殊系统符号处理 (elf.cc:331-440)

某些特定的全局变量符号会被特殊处理，存入 `elfData->symbolAddr`：

```cpp
// GetSymbolName 函数 (elf.cc:320-348)
static uint32_t GetSymbolName(const char_t *stringTab, const Elf_Internal_Sym *psym,
                              const uint64_t numSyms, rtElfData *elfData)
{
    for (si = 0; si < numSyms; si++) {
        if (ELF_ST_TYPE(internalSym->st_info) == STT_OBJECT) {
            std::string symbol = stringTab + internalSym->st_name;
            
            // 特殊系统符号处理
            if (symbol == "g_sysPrintFifoSpace") {
                elfData->symbolAddr.g_sysPrintFifoSpace = addr;  // 存入特定位置
            }
            if (symbol == "g_sysFftsAddr") {
                elfData->symbolAddr.g_sysFftsAddr = addr;
            }
            if (symbol == "g_opL2CacheHintCfg") {
                elfData->symbolAddr.g_opL2CacheHintCfg = addr;
            }
            
            // ⚠️ 其他用户变量符号不处理！直接跳过
        }
    }
}
```

### 2. 特殊系统符号列表

| 符号名 | 用途 | 存储位置 |
|-------|------|---------|
| `g_sysPrintFifoSpace` | Kernel printf 输出缓冲区 | `elfData->symbolAddr.g_sysPrintFifoSpace` |
| `g_sysFftsAddr` | FFTS 硬同步地址 | `elfData->symbolAddr.g_sysFftsAddr` |
| `g_opL2CacheHintCfg` | L2 Cache 配置 | `elfData->symbolAddr.g_opL2CacheHintCfg` |
| `g_sysSimtPrintFifoSpace` | SIMT printf 缓冲区 | `elfData->symbolAddr.g_sysSimtPrintFifoSpace` |

### 3. 用户定义的变量符号

**问题**：用户定义的 `g_weights`、`g_bias`、`g_result` 等变量符号**不会被解析存储**。

这导致：
- `Program::SymbolOffset("g_weights")` 返回 `UINT32_MAX`（找不到）
- `rtRegisterVariable` 无法获取变量偏移量
- 符号注册失败

---

## 五、数据流转图

```mermaid
flowchart TD
    subgraph ELF["算子 .o 文件 ELF 结构"]
        A[".symtab 符号表"] --> B["matmul_kernel<br/>STT_FUNC, GLOBAL, DEFAULT"]
        A --> C["matmul_kernel_tiling<br/>STT_FUNC, GLOBAL, DEFAULT"]
        A --> D["matmul_kernel_init<br/>STT_FUNC, LOCAL, DEFAULT"]
        A --> E["hidden_helper<br/>STT_FUNC, GLOBAL, HIDDEN"]
        A --> F["g_weights<br/>STT_OBJECT, GLOBAL, DEFAULT"]
        A --> G["g_bias<br/>STT_OBJECT, GLOBAL, DEFAULT"]
        A --> H["g_sysPrintFifoSpace<br/>STT_OBJECT, GLOBAL, DEFAULT"]
    end
    
    subgraph Parse["ProcessObject 解析流程"]
        I["ProcessSymbolTable()"] --> J["遍历符号表"]
        J --> K["CheckKernelAttr() 筛选"]
        K --> L{"条件检查:<br/>STT_FUNC?<br/>GLOBAL?<br/>!HIDDEN?"}
        
        L -->|全部满足| M["存入 kernels_[]"]
        L -->|任一不满足| N["跳过"]
        L -->|STT_OBJECT| O{"是否特殊符号?"}
        O -->|是| P["存入 symbolAddr"]
        O -->|否| Q["丢弃"]
    end
    
    subgraph Result["解析结果"]
        R["kernels_ 数组<br/>kernel_num = 2"] --> S["kernels_[0]: matmul_kernel"]
        R --> T["kernels_[1]: matmul_kernel_tiling"]
        U["⚠️ 用户变量符号<br/>g_weights, g_bias<br/>未存储，无法查找"]
        V["symbolAddr 结构<br/>特殊系统符号地址"]
    end
    
    ELF --> Parse
    Parse --> Result
```

---

## 六、源码位置参考

| 文件 | 函数/位置 | 说明 |
|-----|----------|------|
| `elf.cc:1394-1415` | `ProcessObject()` | ELF 解析入口 |
| `elf.cc:313-318` | `CheckKernelAttr()` | kernel 函数筛选条件 |
| `elf.cc:453-462` | `GetFuncNum()` | 计算 kernel 函数数量（只统计 STT_FUNC） |
| `elf.cc:320-348` | `GetSymbolName()` | 符号名称处理，特殊系统符号提取 |
| `elf.cc:405-445` | `RefreshSymbolAddress()` | 刷新特殊符号地址 |
| `program.cc:914` | `kernels_ = ProcessObject(...)` | kernels_ 数组赋值 |
| `program.cc:945-959` | `ElfProgram::SymbolOffset()` | 符号偏移查找（只查 kernels_） |

---

## 七、对比总结表

| 维度 | kernels_ 数组 | 用户变量符号 |
|-----|--------------|-------------|
| **存储位置** | `Program::kernels_[]` | ❌ 无存储位置 |
| **符号类型** | `STT_FUNC` (函数) | `STT_OBJECT` (变量) |
| **符号绑定** | `STB_GLOBAL` (全局) | `STB_GLOBAL` (全局) |
| **可见性** | `!STV_HIDDEN` (非隐藏) | 任意 |
| **数量统计** | `elfData_->kernel_num` | ❌ 无计数 |
| **查找方式** | `Program::SymbolOffset()` | ❌ 无法查找 |
| **典型内容** | kernel 函数名、偏移、长度 | 变量名、偏移、大小 |
| **示例符号** | `matmul_kernel` | `g_weights`、`g_bias` |

---

## 八、当前实现的局限性

### 问题 1：变量符号无法查找

```cpp
// SymbolOffset 当前实现 (program.cc:945-959)
uint32_t ElfProgram::SymbolOffset(const void * const symbol, uint32_t &length)
{
    for (uint32_t idx = 0U; idx < elfData_->kernel_num; idx++) {  // 只遍历 kernel 函数
        if (strncmp(kernels_[idx].name, ...) == 0) {
            return kernels_[idx].offset;
        }
    }
    return UINT32_MAX;  // 变量符号找不到！
}

// 问题：
// - kernel_num 只统计 STT_FUNC 类型符号
// - kernels_ 只存储 kernel 函数
// - 变量符号（STT_OBJECT）未被存储，无法通过此函数查找
```

### 问题 2：rtRegisterVariable 无法获取偏移量

```cpp
// SymbolTable::Register 当前实现 (symbol_table.cpp:24-58)
rtError_t SymbolTable::Register(void *binHandle, const void *hostVar,
                                const char *deviceVarName, size_t size, uint32_t flags)
{
    Program *prog = static_cast<Program *>(binHandle);
    uint32_t symbolLength = 0U;
    const uint32_t symbolOffset = prog->SymbolOffset(deviceVarName, symbolLength);
    
    // 如果 deviceVarName 是变量名（如 "g_weights"）
    // SymbolOffset 会返回 UINT32_MAX
    // 导致注册失败，报错 "Symbol not found in program"
    COND_RETURN_ERROR_MSG_INNER(symbolOffset == UINT32_MAX, RT_ERROR_INVALID_SYMBOL,
        "Symbol [%s] not found in program", deviceVarName);
}
```

---

## 九、改进方案建议

### 方案：扩展 Program 类以存储变量符号

#### 1. 新增变量符号数据结构

```cpp
// 新增变量符号结构体
struct RtVariable {
    char_t *name;           // 变量符号名
    int32_t offset;         // 在 section 中的偏移量
    int32_t size;           // 变量大小
    uint32_t sectionIdx;    // 所属 section 索引（.data/.bss/.rodata）
};

// 扩展 rtElfData 结构
struct rtElfData {
    // ... 现有字段 ...
    RtVariable *variables_;     // 新增：变量符号数组
    uint32_t variable_num;      // 新增：变量符号数量
};
```

#### 2. 扩展 ProcessSymbolTable 解析变量符号

```cpp
static RtKernel *ProcessSymbolTable(rtElfData *elfData)
{
    // ... 现有 kernel 函数解析逻辑 ...
    
    // 新增：统计变量符号数量
    uint32_t varNum = 0U;
    for (si = 0U; si < numSyms; si++) {
        if (ELF_ST_TYPE(internalSym->st_info) == STT_OBJECT &&
            ELF_ST_BIND(internalSym->st_info) == STB_GLOBAL &&
            ELF_STV_TYPE(internalSym->st_other) != STV_HIDDEN) {
            varNum++;
        }
    }
    
    // 新增：分配变量数组
    elfData->variables_ = new RtVariable[varNum];
    elfData->variable_num = varNum;
    
    // 新增：填充变量数组
    uint32_t varIdx = 0U;
    for (si = 0U; si < numSyms; si++) {
        if (ELF_ST_TYPE(internalSym->st_info) == STT_OBJECT &&
            ELF_ST_BIND(internalSym->st_info) == STB_GLOBAL &&
            ELF_STV_TYPE(internalSym->st_other) != STV_HIDDEN) {
            
            elfData->variables_[varIdx].name = strdup(stringTab + internalSym->st_name);
            elfData->variables_[varIdx].offset = internalSym->st_value;
            elfData->variables_[varIdx].size = internalSym->st_size;
            elfData->variables_[varIdx].sectionIdx = internalSym->st_shndx;
            varIdx++;
        }
    }
}
```

#### 3. 扩展 SymbolOffset 支持变量查找

```cpp
uint32_t ElfProgram::SymbolOffset(const void * const symbol, uint32_t &length)
{
    // 先查 kernel 函数（现有逻辑）
    for (uint32_t idx = 0U; idx < elfData_->kernel_num; idx++) {
        if (strncmp(kernels_[idx].name, ...) == 0) {
            length = kernels_[idx].length;
            return kernels_[idx].offset;
        }
    }
    
    // 新增：再查变量符号
    const char_t *varName = RtPtrToPtr<const char_t *>(symbol);
    for (uint32_t idx = 0U; idx < elfData_->variable_num; idx++) {
        if (strncmp(elfData_->variables_[idx].name, varName, NAME_MAX_LENGTH) == 0) {
            length = elfData_->variables_[idx].size;
            return elfData_->variables_[idx].offset;
        }
    }
    
    return UINT32_MAX;  // kernel 和变量都找不到
}
```

---

## 十、总结

| 项目 | 当前状态 | 改进方向 |
|-----|---------|---------|
| **kernels_ 内容** | 只包含 kernel 函数（STT_FUNC） | 无需修改 |
| **变量符号存储** | ❌ 未存储 | 需新增 variables_ 数组 |
| **变量符号查找** | ❌ SymbolOffset 无法查找 | 需扩展查找逻辑 |
| **rtRegisterVariable** | ❌ 变量注册失败 | 需扩展 SymbolOffset |

**核心问题**：当前 ELF 解析只提取 kernel 函数信息，未提取变量符号信息，导致符号注册机制无法正常工作。

**改进优先级**：高。符号接口功能依赖于变量符号的正确解析和查找。