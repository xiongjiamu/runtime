# Binary 卸载路径对比分析

## 1. 三条卸载路径概述

CANN Runtime 提供三条 binary 卸载路径，适用于不同场景：

| 卸载路径 | API | 适用场景 | 调用方 |
|---------|-----|---------|--------|
| **新 API 卸载** | `aclrtBinaryUnLoad` | 新 binary 加载流程 (`aclrtBinaryLoad`/`aclrtBinaryLoadFromFile`) | 用户显式调用 |
| **旧 API 卸载** | `rtDevBinaryUnRegister` | 旧 binary 注册流程 (`rtDevBinaryRegister`) | 用户显式调用 |
| **隐式卸载** | Runtime 析构 | 程序终止时自动清理未卸载的 binary | RuntimeKeeper 析构触发 |

---

## 2. 调用链对比

```mermaid
graph TD
    subgraph 新API卸载路径
        N1[aclrtBinaryUnLoad] --> N2[rtBinaryUnLoad]
        N2 --> N3[ApiImpl::BinaryUnLoad]
        N3 --> N4{IsNewBinaryLoadFlow?}
        N4 -->|是| N5[FreeSoAndNameByDeviceId<br/>遍历所有设备]
        N4 -->|否| N6[Runtime::BinaryUnLoad<br/>释放设备内存]
        N5 --> N7[delete binHandle]
        N6 --> N7
        N7 --> N8[Program::~Program<br/>清理符号表 + Kernel表]
    end

    subgraph 旧API卸载路径
        O1[rtDevBinaryUnRegister] --> O2{IsRuntimeKeeperExiting?}
        O2 -->|是| O3[直接返回 ACL_RT_SUCCESS<br/>跳过清理]
        O2 -->|否| O4[ApiImpl::DevBinaryUnRegister]
        O4 --> O5[prog->Dereference<br/>释放 modules]
        O5 --> O6[prog->SetUnRegisteringFlag]
        O6 --> O7[Runtime::PutProgram<br/>kernelTable_.RemoveAll]
        O7 --> O8[delete prog]
        O8 --> N8
    end

    subgraph 隐式卸载路径
        I1[程序终止] --> I2[RuntimeKeeper::~RuntimeKeeper]
        I2 --> I3[g_isRuntimeKeeperExiting = true]
        I3 --> I4[Runtime::~Runtime]
        I4 --> I5[遍历 programAllocator_]
        I5 --> I6[delete programInst]
        I6 --> N8
    end
```

---

## 3. 详细对比

### 3.1 aclrtBinaryUnLoad（新 API）

**调用链**：
```
aclrtBinaryUnLoad → rtBinaryUnLoad → ApiImpl::BinaryUnLoad → delete binHandle
```

**实现代码** ([api_impl.cc:1018-1045](src/runtime/core/src/api_impl/api_impl.cc#L1018))：
```cpp
rtError_t ApiImpl::BinaryUnLoad(Program * const binHandle)
{
    rtError_t error = RT_ERROR_NONE;
    if (!binHandle->IsNewBinaryLoadFlow()) {
        // 旧流程：释放当前设备上的 binary 内存
        Context * const curCtx = CurrentContext();
        Device * const dev = curCtx->Device_();
        error = Runtime::Instance()->BinaryUnLoad(dev, binHandle);
    } else {
        // 新流程：遍历所有设备释放内存
        for (uint32_t i = 0U; i < RT_MAX_DEV_NUM; i++) {
            binHandle->FreeSoAndNameByDeviceId(i);
        }
    }
    delete binHandle;  // 直接 delete
    return error;
}
```

**特点**：
- ✅ 释放设备内存（调用 `Runtime::BinaryUnLoad` 或 `FreeSoAndNameByDeviceId`）
- ✅ 通过 `Program::~Program` 清理符号表和 Kernel 表
- ❌ 不调用 `Dereference()`（不释放 modules）
- ❌ 不调用 `kernelTable_.RemoveAll()`（依赖析构清理）
- ❌ 不设置 `unRegisteringFlag`

---

### 3.2 rtDevBinaryUnRegister（旧 API）

**调用链**：
```
rtDevBinaryUnRegister → ApiImpl::DevBinaryUnRegister → Runtime::PutProgram → delete prog
```

**实现代码** ([api_c.cc:131-143](src/runtime/api/api_c.cc#L131), [api_impl.cc:356-362](src/runtime/core/src/api_impl/api_impl.cc#L356))：
```cpp
// api_c.cc
rtError_t rtDevBinaryUnRegister(void *hdl)
{
    Program * const prog = static_cast<Program *>(hdl);
    if (IsRuntimeKeeperExiting()) {
        RT_LOG(RT_LOG_WARNING, "runtime is exited");
        return ACL_RT_SUCCESS;  // Runtime 退出时跳过清理
    }
    return apiInstance->DevBinaryUnRegister(prog);
}

// api_impl.cc
rtError_t ApiImpl::DevBinaryUnRegister(Program * const prog)
{
    prog->Dereference();           // 释放 modules
    prog->SetUnRegisteringFlag();  // 设置卸载标志
    Runtime::Instance()->PutProgram(prog, true);  // kernelTable_.RemoveAll + delete
    return RT_ERROR_NONE;
}
```

**特点**：
- ✅ 调用 `Dereference()` 释放 modules
- ✅ 调用 `Runtime::PutProgram` 执行 `kernelTable_.RemoveAll()`
- ✅ 设置 `unRegisteringFlag`
- ❌ 不释放设备内存（需用户确保 kernel 已执行完毕）
- ⚠️ Runtime 退出时（`IsRuntimeKeeperExiting == true`）跳过清理

---

### 3.3 Runtime::~Runtime（隐式卸载）

**调用链**：
```
程序终止 → RuntimeKeeper::~RuntimeKeeper → Runtime::~Runtime → delete programInst
```

**实现代码** ([runtime_adapt.cc:92-107](src/runtime/core/src/runtime_v200/runtime_adapt.cc#L92))：
```cpp
Runtime::~Runtime()
{
    // ... 其他清理
    for (uint32_t i = 0U; i < maxProgramNum_; i++) {
        RefObject<Program *> * const programItem = programAllocator_->GetDataToItem(i);
        Program *programInst = programItem->GetVal(false);
        if (programInst != nullptr) {
            delete programInst;  // 直接 delete，不经过 API 层
            programInst = nullptr;
            programItem->ResetVal();
        }
    }
    // ... 其他清理
}
```

**特点**：
- ❌ 不释放设备内存（设备已在 Runtime 析构前释放）
- ❌ 不调用 `Dereference()`
- ❌ 不调用 `kernelTable_.RemoveAll()`（依赖析构清理）
- ❌ 不设置 `unRegisteringFlag`
- ✅ 通过 `Program::~Program` 清理符号表和 Kernel 表
- ⚠️ 此时 `g_isRuntimeKeeperExiting = true`，后续 `rtDevBinaryUnRegister` 调用会跳过

---

## 4. 清理逻辑对比表

| 清理项 | aclrtBinaryUnLoad | rtDevBinaryUnRegister | Runtime 析构 |
|-------|-------------------|----------------------|-------------|
| 设备内存释放 | ✅ Runtime::BinaryUnLoad | ❌ | ❌ |
| Modules 释放 | ❌ | ✅ Dereference() | ❌ |
| Kernel 表清理 | ✅ 析构时清理 | ✅ PutProgram 清理 | ✅ 析构时清理 |
| 符号表清理 | ✅ 析构时清理 | ✅ 析构时清理 | ✅ 析构时清理 |
| unRegisteringFlag | ❌ | ✅ | ❌ |
| Context 检查 | ✅ 需要 | ❌ 不需要 | ❌ 不需要 |

---

## 5. 使用场景说明

### 5.1 aclrtBinaryUnLoad

**适用场景**：新 binary 加载流程

```cpp
// 加载
aclrtBinHandle binHandle;
aclrtBinaryLoad(binary, &binHandle);
// 或
aclrtBinaryLoadFromFile(path, options, &binHandle);

// 使用
aclrtBinaryGetFunction(binHandle, kernelName, &funcHandle);
aclrtLaunchKernel(funcHandle, ...);

// 卸载
aclrtBinaryUnLoad(binHandle);
```

**注意**：
- 调用前需确保当前 Context 有效（有活跃的 Device）
- 会释放设备上已加载的 binary 内存

---

### 5.2 rtDevBinaryUnRegister

**适用场景**：旧 binary 注册流程

```cpp
// 注册
rtDevBinary_t devBin = { ... };
void *binHandle;
rtDevBinaryRegister(&devBin, &binHandle);

// 使用
rtGetKernelByName(binHandle, kernelName, &kernel);
rtLaunchKernel(kernel, ...);

// 卸载
rtDevBinaryUnRegister(binHandle);
```

**注意**：
- Runtime 退出时调用会跳过清理（返回成功但不执行）
- 不释放设备内存，需确保 kernel 执行完毕

---

### 5.3 Runtime 析构（隐式卸载）

**适用场景**：程序终止时自动清理

```cpp
// 用户无需显式调用
// 编译器隐式加载的 binary（constructor 注册）在此路径清理

// 触发时机：
// 1. 程序正常退出（main 返回）
// 2. 调用 exit()
// 3. RuntimeKeeper 静态对象析构
```

**清理顺序**：
```mermaid
sequenceDiagram
    participant Main as main() 退出
    participant RTK as RuntimeKeeper
    participant RT as Runtime
    participant Prog as Program
    
    Main->>RTK: 静态对象析构
    RTK->>RTK: g_isRuntimeKeeperExiting = true
    RTK->>RT: DestructorRuntimeImpl(rt)
    RT->>RT: ~Runtime()
    RT->>RT: 遍历 programAllocator_
    loop 每个 Program
        RT->>Prog: delete programInst
        Prog->>Prog: ~Program()
        Prog->>Prog: RemoveByBinHandle (符号表)
        Prog->>Prog: 清理 KernelTable_
    end
```

---

## 6. 为什么符号表清理放在 Program::~Program

### 6.1 原有问题

符号表清理原在 `DevBinaryUnRegister` 中实现，导致：

| 卸载路径 | 符号表清理 |
|---------|-----------|
| `rtDevBinaryUnRegister` | ✅ 正常清理 |
| `aclrtBinaryUnLoad` | ❌ **缺失** |
| Runtime 析构 | ❌ **缺失** |

### 6.2 改进方案

参考 Kernel 函数表的清理模式，将符号表清理移到 `Program::~Program()`：

```cpp
// program.cc
Program::~Program()
{
    SymbolTable::Instance()->RemoveByBinHandle(static_cast<void *>(this));
    // ... 清理 KernelTable_
}
```

**效果**：三条卸载路径统一触发符号表清理。

| 卸载路径 | 符号表清理 |
|---------|-----------|
| `rtDevBinaryUnRegister` | ✅ 析构时清理 |
| `aclrtBinaryUnLoad` | ✅ 析构时清理 |
| Runtime 析构 | ✅ 析构时清理 |

---

## 7. 关键文件

| 文件 | 作用 |
|------|------|
| `src/acl/aclrt_impl/kernel.cpp` | aclrtBinaryUnLoad 实现 |
| `src/runtime/api/api_c.cc` | rtBinaryUnLoad、rtDevBinaryUnRegister 实现 |
| `src/runtime/core/src/api_impl/api_impl.cc` | BinaryUnLoad、DevBinaryUnRegister 实现 |
| `src/runtime/core/src/runtime_v200/runtime_adapt.cc` | Runtime::~Runtime 实现 |
| `src/runtime/core/src/kernel/program.cc` | Program::~Program 实现（符号表清理） |
| `src/runtime/core/src/plugin_manage/runtime_keeper.cc` | RuntimeKeeper 析构触发隐式卸载 |