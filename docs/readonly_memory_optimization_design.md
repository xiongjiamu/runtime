# 只读内存风险优化设计文档

## 1. 需求背景

### 1.1 问题分析

在CANN Runtime中，kernel二进制代码被加载到设备内存后，理论上应该保持只读状态，以确保执行的一致性和正确性。然而，在实际运行过程中，可能存在以下风险：

1. **内存损坏风险**：由于硬件故障、驱动bug或其他异常情况，kernel内存可能被意外修改
2. **难以定位问题**：当kernel执行异常时，很难确定是否由于内存损坏导致
3. **缺乏诊断机制**：现有系统缺少对kernel内存完整性的检测手段

### 1.2 典型场景

- Kernel执行异常时，无法确定是否由于内存损坏导致
- 多个kernel共享内存区域时，一个kernel的异常可能影响其他kernel
- 长时间运行的系统中，内存损坏风险逐渐增加

## 2. 设计目标

### 2.1 核心目标

1. **完整性检测**：在kernel异常时自动检测内存完整性
2. **性能优化**：正常流程无额外性能开销，仅在异常时进行检测
3. **诊断完整性**：提供详细的诊断信息，帮助定位问题根因
4. **兼容性保证**：不影响现有功能和性能

### 2.2 非功能性需求

- **性能要求**：正常流程零开销，异常流程开销可接受（< 10ms）
- **可靠性要求**：检测机制本身不能引入新的稳定性问题
- **可维护性要求**：代码结构清晰，易于理解和维护

## 3. 技术方案

### 3.1 整体架构

```mermaid
flowchart TD
    subgraph 场景1_异常回调触发
        A1[Kernel执行异常] --> B1[TaskFailCallBackNotify]
        B1 --> C1[TriggerMemoryCorruptionCheck]
        C1 --> D1{异常类型判断}
        D1 -->|RT_EXCEPTION_AICORE| E1[从exceptionInfo提取binHandle/kernelInfo]
        D1 -->|RT_EXCEPTION_FUSION<br/>RT_FUSION_AICORE_CCU| E1
        D1 -->|其他类型| F1[跳过内存检查]
        E1 --> G1[CheckKernelMemoryCorruption]
    end
    
    subgraph 场景2_Fusion子任务异常
        A2[aicError/aivError/aicpuError] --> B2[ProcessDavidStarsFusionKernelErrorInfo]
        B2 --> C2[GetExceptionArgsForFusionKernelTask]
        C2 --> D2[获取binHandle/kernelInfo]
        D2 --> E2[TriggerMemoryCorruptionCheck]
        E2 --> F2[使用传入的binHandle/kernelInfo]
        F2 --> G1
    end
    
    subgraph 版本相关CRC校验
        G1 --> H{版本选择}
        H -->|V200| I[v200/memory_corruption_checker.cc]
        H -->|V201| J[v201/memory_corruption_checker.cc]
        H -->|V100| K[v100/memory_corruption_checker.cc]
    end
    
    subgraph CRC校验机制
        I --> L[Host端CRC计算]
        I --> M[Device端CRC计算]
        I --> N[CRC对比]
        L --> O[输出诊断信息]
        M --> O
        N --> O
    end
    
    O --> P[原有异常处理流程]
    F1 --> P
```

### 3.2 核心组件

#### 3.2.1 异常回调扩展

**修改文件**：
- `src/runtime/core/src/task/task_fail_callback_manager.cc`
- `src/runtime/core/src/task/inc/task_fail_callback_manager.hpp`

**函数声明**：
```cpp
// 版本相关的 CRC 校验函数（在不同版本目录下有不同实现）
void CheckKernelMemoryCorruption(
    Program* program,
    const Device* device,
    uint32_t deviceId,
    rtExceptionArgsInfo_t* kernelInfo);

// 公共的触发函数（支持两种调用方式）
void TriggerMemoryCorruptionCheck(
    rtExceptionInfo_t* const exceptionInfo,
    const Device* dev,
    uint32_t realDeviceId,
    rtBinHandle binHandle = nullptr,
    rtExceptionArgsInfo_t* kernelInfo = nullptr);
```

**函数说明**：
- `CheckKernelMemoryCorruption`：执行具体的 CRC 校验逻辑，对比 Host 端和 Device 端的内存完整性
  - **版本相关**：在 `v200/memory_corruption_checker.cc`、`v201/memory_corruption_checker.cc`、`v100/memory_corruption_checker.cc` 中有不同实现
  - **V200 版本**：实现完整的 CRC 校验逻辑
  - **其他版本**：可能为空实现或不同的校验策略
  
- `TriggerMemoryCorruptionCheck`：根据异常类型提取 binHandle 和 kernelInfo，并触发 CRC 校验
  - **公共函数**：所有版本共用
  - **支持两种调用方式**：
    1. 从 `rtExceptionInfo_t` 中提取参数（现有调用）
    2. 直接传入 binHandle 和 kernelInfo（新增调用）

**集成点**：
```cpp
void TaskFailCallBackNotify(rtExceptionInfo_t *const exceptionInfo)
{
    const uint32_t realDeviceId = exceptionInfo->deviceid;
    (void)Runtime::Instance()->GetUserDevIdByDeviceId(realDeviceId, &exceptionInfo->deviceid);
    TaskFailCallBackManager::Instance().Notify(exceptionInfo);
    OpTaskFailCallbackNotify(exceptionInfo);

    Device *dev = Runtime::Instance()->GetDevice(realDeviceId, 0, false);
    COND_RETURN_VOID(dev == nullptr, "dev is nullptr");

    auto& exceptionRegMap = dev->GetExceptionRegMap();
    std::pair<uint32_t, uint32_t> key = {exceptionInfo->streamid, exceptionInfo->taskid};
    std::lock_guard<std::mutex> lock(dev->GetExceptionRegMutex());
    auto it = exceptionRegMap.find(key);
    if (it != exceptionRegMap.end()) {
        (void)exceptionRegMap.erase(it);
    }

    TriggerMemoryCorruptionCheck(exceptionInfo, dev, realDeviceId);
}
```

#### 3.2.2 CRC校验机制

**版本相关实现文件**：
- `src/runtime/core/src/task/v200/memory_corruption_checker.cc` - V200 版本实现
- `src/runtime/core/src/task/v201/memory_corruption_checker.cc` - V201 版本实现
- `src/runtime/core/src/task/v100/memory_corruption_checker.cc` - V100 版本实现

**架构说明**：
- **公共层**：`task_fail_callback_manager.cc` 负责参数提取和函数调用，所有版本共用
- **版本层**：不同版本的 `memory_corruption_checker.cc` 实现各自的 CRC 校验逻辑
- **编译配置**：通过 CMake 配置，不同版本编译对应的 `memory_corruption_checker.cc`

**V200 版本核心算法**：
```cpp
static uint32_t CalculateCrc32(const void *data, uint32_t size)
{
    if (data == nullptr || size == 0) {
        return 0U;
    }

    const uint8_t *bytes = static_cast<const uint8_t *>(data);
    uint32_t crc = = 0xFFFFFFFFU;

    for (uint32_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (uint32_t j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ ((crc & 0x01) ? 0xEDB88320U : 0);
        }
    }

    return ~crc;
}
```

**动态校验策略**：
```cpp
static uint32_t CalculateCheckSize(uint64_t binarySize)
{
    if (binarySize == 0) {
        return 0U;
    }

    if (binarySize <= FULL_CHECK_THRESHOLD) {  // ≤ 256KB
        return static_cast<uint32_t>(binarySize);  // 全校验
    }

    if (binarySize <= MEDIUM_CHECK_THRESHOLD) {  // ≤ 1MB
        return static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO_MEDIUM / 100);  // 50%
    }

    uint32_t memoryCheckSize = static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO_LARGE / 100);  // 25%
    if (memoryCheckSize > MAX_CHECK_SIZE) {
        memoryCheckSize = MAX_CHECK_SIZE;  // 最大1MB
    }

    return memoryCheckSize;
}
```

**校验策略说明**：

| Kernel大小 | 校验策略 | checkSize | 遗漏概率 | 性能开销 |
|-----------|---------|-----------|---------|---------|
| ≤ 256KB | 全校验 | kernelLength | 0% | 低 |
| 256KB - 1MB | 50%校验 | kernelLength * 50% | 50% | 中 |
| > 1MB | 25%校验 | min(kernelLength * 25%, 1MB) | 75% | 可控 |

### 3.3 内存布局分析

```mermaid
flowchart TD
    subgraph Host端
        H1["binary_ (原始二进制数据)<br/>- 加载时从文件读取<br/>- 保持不变"]
    end

    subgraph Device端
        D1["baseAddr_[deviceId] (设备内存)<br/>- kernel加载到设备内存<br/>- 理论上只读，但可能被损坏"]
    end

    subgraph Kernel对象
        K1["offset_ (AIC段偏移)"]
        K2["offset2_ (AIV段偏移)"]
        K3["aicKernelLength_ (AIC段长度)"]
        K4["aivKernelLength_ (AIV段长度)"]
    end

    H1 --> D1
    D1 --> K1
    D1 --> K2
    K1 --> K3
    K2 --> K4
```

### 3.4 CRC校验流程

#### 3.4.1 完整校验流程

```mermaid
flowchart TD
    subgraph 阶段0_准备阶段
        P1["1. 获取kernel名称"]
        P2["2. 查找Kernel对象对象"]
        P3["3. 获取kernel偏移和长度"]
        P4["4. 计算校验大小checkSize"]
        P1 --> P2 --> P3 --> P4
    end

    subgraph 阶段1_Host端CRC计算
        H1["1. 获取textData指针"]
        H2["2. 计算偏移: textData + offset"]
        H3["3. 计算CRC: CalculateCrc32"]
        H1 --> H2 --> H3
    end

    subgraph 阶段2_Device端CRC计算
        D1["1. 获取deviceBaseAddr"]
        D2["2. 分配临时buffer"]
        D3["3. MemCopySync D2H"]
        D4["4. 计算CRC: CalculateCrc32"]
        D5["5. 释放临时buffer"]
        D1 --> D2 --> D3 --> D4 --> D5
    end

    subgraph 阶段3_CRC对比
        C1["1. 对比hostCrc和deviceCrc"]
        C2["2. 输出诊断信息"]
        C3["3. 记录校验结果"]
        C1 --> C2 --> C3
    end

    P4 --> H1
    P4 --> D1
    H3 --> C1
    D4 --> C1
```

#### 3.4.2 Mix Kernel处理

```mermaid
flowchart TD
    A["Mix Kernel = AIC段 + AIV段"] --> B["AIC段校验"]
    A --> C["AIV段校验"]

    subgraph AIC段校验
        A1["offset: kernel->Offset_()"]
        A2["length: aicSegmentLength"]
        A3["独立校验"]
        A1 --> A2 --> A3
    end

    subgraph AIV段校验
        I1["offset: kernel->Offset2_()"]
        I2["length: aivSegmentLength"]
        I3["独立校验"]
        I1 --> I2 --> I3
    end

    B --> A1
    C --> I1

    note["原因: AIC和AIV段内存不连续，需独立校验"] --> A3
    note --> I3
```

## 4. 实现细节

### 4.1 异常类型判断

**支持的异常类型**：
```cpp
// 仅处理以下异常类型
if (exceptionInfo->expandInfo.type == RT_EXCEPTION_AICORE) {
    // AICORE异常
    binHandle = exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin;
    kernelInfo = &(exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs);
} else if (exceptionInfo->expandInfo.type == RT_EXCEPTION_FUSION &&
    exceptionInfo->expandInfo.u.fusionInfo.type == RT_FUSION_AICORE_CCU) {
    // FUSION异常，且类型为AICORE_CCU
    binHandle = exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin;
    kernelInfo = &(exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs);
}
```

**Fusion Kernel 异常场景**：
- **RT_FUSION_AICORE_CCU**：AICORE + CCU 组合的 Fusion Kernel
  - 上游调用：`device_error_proc_c.cc` 中的 `TaskFailCallBackForFusionKernelTask`
  - 当前状态：已支持 CRC 校验
  
- **Fusion Kernel 子任务异常**：
  - **aicError**：AICORE 异常（AIC 段）- **需要 CRC 校验**
  - **aivError**：AIVECTOR 异常（AIV 段）- **需要 CRC 校验**
  - **aicpuError**：AICPU 异常 - **不需要 CRC 校验**（AICPU 执行的是独立程序，不涉及设备端 kernel 内存）
  - **ccuError**：CCU 异常 - **不需要 CRC 校验**
  - 上游调用：`device_error_proc_c.cc` 中的 `ProcessDavidStarsFusionKernelErrorInfo`

#### 4.1.1 TriggerMemoryCorruptionCheck 函数扩展

**修改文件**：
- `src/runtime/core/src/task/task_fail_callback_manager.cc`
- `src/runtime/core/src/task/inc/task_fail_callback_manager.hpp`

**函数签名修改**：
```cpp
// 增加可选参数，支持两种调用方式
void TriggerMemoryCorruptionCheck(rtExceptionInfo_t *const exceptionInfo, const Device *dev, uint32_t realDeviceId,
    rtBinHandle binHandle = nullptr, rtExceptionArgsInfo_t *kernelInfo = nullptr);
```

**函数实现**：
```cpp
void TriggerMemoryCorruptionCheck(rtExceptionInfo_t *const exceptionInfo, const Device *dev, uint32_t realDeviceId,
    rtBinHandle binHandle, rtExceptionArgsInfo_t *kernelInfo)
{
    // 场景1：从 exceptionInfo 中提取 binHandle 和 kernelInfo
    if (exceptionInfo != nullptr) {
        if (exceptionInfo->expandInfo.type == RT_EXCEPTION_AICORE) {
            binHandle = exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin;
            kernelInfo = &(exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs);
        } else if (exceptionInfo->expandInfo.type == RT_EXCEPTION_FUSION &&
            exceptionInfo->expandInfo.u.fusionInfo.type == RT_FUSION_AICORE_CCU) {
            binHandle = exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin;
            kernelInfo = &(exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs);
        }
    }
    
    // 场景2：直接使用传入的 binHandle 和 kernelInfo（当 exceptionInfo 为 nullptr 时）
    // 或者使用从 exceptionInfo 中提取的值
    
    if (binHandle != nullptr) {
        Program *program = RtPtrToPtr<Program *>(binHandle);
        CheckKernelMemoryCorruption(program, dev, realDeviceId, kernelInfo);
    }
}
```

**调用方式**：

1. **TaskFailCallBackNotify 中的调用（保持不变）**：
```cpp
void TaskFailCallBackNotify(rtExceptionInfo_t *const exceptionInfo)
{
    // ... 其他处理 ...
    TriggerMemoryCorruptionCheck(exceptionInfo, dev, realDeviceId);
}
```

2. **device_error_proc_c.cc 中的调用（新增）**：
```cpp
// 在 ProcessDavidStarsFusionKernelErrorInfo 中调用
rtExceptionArgsInfo_t kernelInfo;
rtBinHandle binHandle = nullptr;

if (errTaskPtr != nullptr && errTaskPtr->type == TS_TASK_TYPE_FUSION_KERNEL) {
    GetExceptionArgsForFusionKernelTask(errTaskPtr, &kernelInfo);
    binHandle = kernelInfo.exceptionKernelInfo.bin;
}

// 触发 CRC 校验
TriggerMemoryCorruptionCheck(nullptr, dev, dev->Id_(), binHandle, &kernelInfo);
```

#### 4.1.2 Fusion Kernel 子任务异常处理

**修改文件**：
- `src/runtime/core/src/device/v200_base/device_error_proc_c.cc`

**实现逻辑**：
```cpp
rtError_t ProcessDavidStarsFusionKernelErrorInfo(const StarsDeviceErrorInfo * const info,
    const uint64_t errorNumber, const Device * const dev, const DeviceErrorProc * const insPtr)
{
    if (info == nullptr) {
        return RT_ERROR_NONE;
    }

    TaskInfo *errTaskPtr = GetTaskInfo(dev, 
        static_cast<uint32_t>(info->u.fusionKernelErrorInfo.comm.streamId),
        static_cast<uint32_t>(info->u.fusionKernelErrorInfo.comm.taskId));
    if (errTaskPtr != nullptr) {
        errTaskPtr->isRingbufferGet = true;
    }

    // ... 原有的日志打印代码 ...

    /* 处理子任务 */
    const StarsDeviceErrorInfo *errInfo = nullptr;
    
    // 获取 kernelInfo 用于 CRC 校验
    rtExceptionArgsInfo_t kernelInfo;
    rtBinHandle binHandle = nullptr;
    
    if (errTaskPtr != nullptr && errTaskPtr->type == TS_TASK_TYPE_FUSION_KERNEL) {
        GetExceptionArgsForFusionKernelTask(errTaskPtr, &kernelInfo);
        binHandle = kernelInfo.exceptionKernelInfo.bin;
    }
    
    if (info->u.fusionKernelErrorInfo.aicpuError == 1U) {
        errInfo = RtPtrToPtr<const StarsDeviceErrorInfo *>(&(info->u.fusionKernelErrorInfo.u.aicpuInfo));
        // AICPU 异常不需要 CRC 校验，因为 AICPU 执行的是独立程序，不涉及设备端 kernel 内存
        (void)ProcessStarsAicpuErrorInfo(errInfo, errorNumber, dev, insPtr);
    } else if (info->u.fusionKernelErrorInfo.ccuError == 1U) {
        errInfo = RtPtrToPtr<const StarsDeviceErrorInfo *>(&(info->u.fusionKernelErrorInfo.u.ccuInfo));
        // CCU 异常不需要 CRC 校验
        (void)ProcessDavidStarsCcuErrorInfo(errInfo, errorNumber, dev, insPtr);
    } else {
        // 分别处理aicpuerror和ccuerror，其他情况不处理
    }

    if (info->u.fusionKernelErrorInfo.aicError == 1U) {
        errInfo = RtPtrToPtr<const StarsDeviceErrorInfo *>(&(info->u.fusionKernelErrorInfo.u.aicInfo));
        // AICORE 异常需要 CRC 校验
        TriggerMemoryCorruptionCheck(nullptr, dev, dev->Id_(), binHandle, &kernelInfo);
        CheckAixErrorClassInFusionKernel(errInfo, info, RtPtrToUnConstPtr<Device *>(dev), errTaskPtr);
        (void)ProcessDavidStarsCoreErrorInfo(errInfo, errorNumber, dev, insPtr);
    }
    if (info->u.fusionKernelErrorInfo.aivError == 1U) {
        errInfo = RtPtrToPtr<const StarsDeviceErrorInfo *>(&(info->u.fusionKernelErrorInfo.u.aivInfo));
        // AIVECTOR 异常需要 CRC 校验
        TriggerMemoryCorruptionCheck(nullptr, dev, dev->Id_(), binHandle, &kernelInfo);
        CheckAixErrorClassInFusionKernel(errInfo, info, RtPtrToUnConstPtr<Device *>(dev), errTaskPtr);
        (void)ProcessDavidStarsCoreErrorInfo(errInfo, errorNumber, dev, insPtr);
    }
    return RT_ERROR_NONE;
}
```

**流程图**：
```mermaid
flowchart TD
    subgraph 场景1_RT_FUSION_AICORE_CCU
        A[TaskFailCallBackForFusionKernelTask] --> B[设置 fusionInfo.type = RT_FUSION_AICORE_CCU]
        B --> C[TaskFailCallBackNotify]
        C --> D[TriggerMemoryCorruptionCheck]
        D --> E{exceptionInfo != nullptr?}
        E -->|是| F{fusionInfo.type == RT_FUSION_AICORE_CCU?}
        F -->|是| G[从 exceptionInfo 提取 binHandle/kernelInfo]
        G --> H[CheckKernelMemoryCorruption]
    end
    
    subgraph 场景2_Fusion子任务异常
        I[ProcessDavidStarsFusionKernelErrorInfo] --> J[GetExceptionArgsForFusionKernelTask]
        J --> K[获取 binHandle 和 kernelInfo]
        K --> L[TriggerMemoryCorruptionCheck]
        L --> M{exceptionInfo == nullptr?}
        M -->|是| N[使用传入的 binHandle/kernelInfo]
        N --> H
    end
    
    H --> O[CRC 校验完成]
```

### 4.2 Kernel查找逻辑

```cpp
const char *kernelName = "unknown";
const Kernel *kernel = nullptr;

if (kernelInfo != nullptr && kernelInfo->exceptionKernelInfo.kernelName != nullptr) {
    kernelName = kernelInfo->exceptionKernelInfo.kernelName;
    
    // 优先从program的kernelNameMap_查找
    kernel = program->GetKernelByName(kernelName);
    
    // 如果找不到，尝试从全局kernelTable查找（兼容旧API）
    if (kernel == nullptr) {
        Runtime *runtime = Runtime::Instance();
        if (runtime != nullptr) {
            const void *stubFunc = runtime->StubFuncLookup(kernelName);
            if (stubFunc != nullptr) {
                kernel = runtime->KernelLookup(stubFunc);
            }
        }
    }
}
```

### 4.3 内存段校验

```cpp
static bool CheckMemorySegment(Program *program, const Device *device, 
    uint32_t deviceId, uint32_t offset, uint32_t length)
{
    // 1. 计算校验大小
    uint32_t memoryCheckSize = CalculateCheckSize(length);
    
    // 2. 获取内存地址
    const void *textData = program->Data();
    void *deviceBaseAddr = program->GetBinBaseAddr(deviceId);
    
    // 3. 有效性检查
    if (textData == nullptr || deviceBaseAddr == nullptr) {
        return true;  // 跳过校验
    }
    
    // 4. 计算Host端CRC
    const uint8_t *hostAddr = static_cast<const uint8_t *>(textData) + offset;
    uint32_t hostCrcValue = CalculateCrc32(hostAddr, memoryCheckSize);
    
    // 5. 计算Device端CRC
    uint32_t deviceCrcValue = CalcDeviceCrc32(device, program, deviceId, offset, memoryCheckSize);
    
    // 6. CRC对比
    if (deviceCrcValue != 0U && hostCrcValue != deviceCrcValue) {
        RT_LOG(RT_LOG_ERROR, "Memory corruption! offset=%u, len=%u, hostCrc=0x%x, devCrc=0x%x",
            offset, length, hostCrcValue, deviceCrcValue);
        return false;
    }
    return true;
}
```

### 4.4 诊断信息输出

```cpp
RT_LOG(RT_LOG_INFO, 
    "[CRC Debug] ========== Memory Layout Analysis ==========");
RT_LOG(RT_LOG_INFO, 
    "[CRC Debug] Program Info: program=%p, programId=%u, binary_=%p, textData=%p, binarySize=%u",
    program, program->Id_(), binaryData, textData, binarySize);
RT_LOG(RT_LOG_INFO, 
    "[CRC Debug] Device Memory: deviceId=%u, deviceBaseAddr=%p",
    deviceId, deviceBaseAddr);
RT_LOG(RT_LOG_INFO, 
    "[CRC Debug] Kernel Segment: offset=%u, length=%u, checkSize=%u",
    offset, length, memoryCheckSize);
RT_LOG(RT_LOG_INFO, 
    "[CRC Debug] CRC Result: hostCrc=0x%x, deviceCrc=0x%x, match=%s",
    hostCrcValue, deviceCrcValue, (hostCrcValue == deviceCrcValue) ? "yes" : "no");
```

## 5. 测试方案

### 5.1 单元测试

**测试文件**：
- `tests/ut/runtime/runtime/test/platform/910_95/rt_utest_david_task.cc`

**测试用例**：

1. **TaskFailCallBackNotify_MemoryCorruptionCheck**
   - 测试正常的内存校验流程
   - 验证CRC计算和对比逻辑

2. **TaskFailCallBackNotify_ZeroKernelLength**
   - 测试kernel长度为0的场景
   - 验证跳过校验逻辑

3. **TaskFailCallBackNotify_CrcMismatch**
   - 测试CRC不匹配场景
   - 验证错误诊断输出

4. **TaskFailCallBackNotify_NullKernel**
   - 测试kernel为nullptr场景
   - 验证异常处理逻辑

5. **TaskFailCallBackNotify_NullBinaryData**
   - 测试binary数据为nullptr场景
   - 验证有效性检查

6. **TaskFailCallBackNotify_HostMemAllocFail**
   - 测试Host内存分配失败场景
   - 验证错误处理逻辑

7. **TaskFailCallBackNotify_MemCopySyncFail**
   - 测试内存拷贝失败场景
   - 验证错误处理逻辑

8. **TaskFailCallBackNotify_FusionException**
   - 测试Fusion异常场景
   - 验证Fusion类型处理

### 5.2 覆盖率要求

- 代码行覆盖率：≥ 80%
- 分支覆盖率：≥ 75%
- 函数覆盖率：100%

### 5.3 性能测试

**测试场景**：
1. 正常流程性能开销（应为0）
2. 异常流程性能开销（< 10ms）
3. 不同kernel大小的校验时间

**性能指标**：
- 全校验（≤256KB）：< 1ms
- 50%校验（256KB-1MB）：< 5ms
- 25%校验（>1MB）：< 10ms

## 6. 风险分析

### 6.1 技术风险

| 风险项 | 风险等级 | 影响范围 | 缓解措施 |
|--------|---------|---------|---------|
| CRC计算性能开销 | 低 | 异常流程 | 动态校验策略，限制最大校验大小 |
| 内存分配失败 | 低 | 异常流程 | 完善错误处理，跳过校验 |
| MemCopySync失败 | 低 | 异常流程 | 完善错误处理，跳过校验 |
| 兼容性问题 | 低 | 所有场景 | 仅在异常时触发，不影响正常流程 |

### 6.2 性能影响

1. **正常流程**：零开销（不执行CRC校验）
2. **异常流程**：
   - 小kernel（≤256KB）：全校验，开销< 1ms
   - 中等kernel（256KB-1MB）：50%校验，开销< 5ms
   - 大kernel（>1MB）：25%校验，开销< 10ms

### 6.3 兼容性保证

1. **API兼容**：不修改任何公共API
2. **行为兼容**：不影响现有功能
3. **性能兼容**：正常流程无性能影响

## 7. 部署方案

### 7.1 代码变更

**新增文件**：
- `src/runtime/core/src/task/v200/memory_corruption_checker.cc`
- `src/runtime/core/src/task/v201/memory_corruption_checker.cc`
- `src/runtime/core/src/task/v100/memory_corruption_checker.cc`

**修改文件**：
- `src/runtime/core/src/task/task_fail_callback_manager.cc`
- `src/runtime/core/src/task/inc/task_fail_callback_manager.hpp`
- `src/runtime/cmake/v200.cmake`

### 7.2 编译配置

在`src/runtime/cmake/v200.cmake`中添加：
```cmake
set(RUNTIME_V200_SRCS
    # ... 其他源文件 ...
    core/src/task/v200/memory_corruption_checker.cc
)
```

### 7.3 验证方案
1. **编译验证**：确保代码编译通过
2. **单元测试**：运行所有UT用例，确保通过
3. **功能测试**：验证异常场景的CRC校验功能
4. **性能测试**：验证性能开销符合预期
5. **Fusion Kernel 场景测试**：
   - 验证 RT_FUSION_AICORE_CCU 场景的 CRC 校验
   - 验证 Fusion Kernel 子任务异常（aicError/aivError/aicpuError）的 CRC 校验
   - 验证 RT_FUSION_AICORE_AICPU 场景的 CRC 校验（需补充上游调用）

## 8. 未来优化方向

### 8.1 短期优化

1. **优化CRC算法**：使用硬件加速或SIMD指令优化CRC计算
2. **增强诊断信息**：输出更详细的内存布局信息
3. **完善测试用例**：增加更多边界场景测试

### 8.2 长期优化

1. **增量校验**：对大kernel实现增量校验机制
2. **预测性校验**：在kernel执行前进行预测性校验
3. **自适应策略**：根据系统负载动态调整校验策略

## 9. 参考资料

### 9.1 相关文档

- CANN Runtime架构文档
- Kernel加载机制文档
- 异常处理机制文档

### 9.2 技术标准

- CRC32算法标准：IEEE 802.3
- 内存管理规范：CANN内存管理设计文档

## 10. 附录

### 10.1 常量定义

```cpp
constexpr uint32_t CRC_CHECK_RATIO_LARGE = 25U;      // 大kernel校验比例
constexpr uint32_t CRC_CHECK_RATIO_MEDIUM = 50U;     // 中等kernel校验比例
constexpr uint32_t MAX_CHECK_SIZE = 1024U * 1024U;   // 最大校验大小：1MB
constexpr uint32_t FULL_CHECK_THRESHOLD = 256U * 1024U;    // 全校验阈值：256KB
constexpr uint32_t MEDIUM_CHECK_THRESHOLD = 1024U * 1024U; // 中等校验阈值：1MB
```

### 10.2 错误码定义

- `RT_ERROR`：成功
- `ACL_ERROR_RT_DRV_INTERNAL_ERROR`：驱动内部错误
- 其他错误码参考`rt_error_codes.h`

### 10.3 日志级别

- `RT_LOG_ERROR`：错误日志，记录内存损坏等严重问题
- `RT_LOG_INFO`：信息日志，记录校验过程和结果
- `RT_LOG_DEBUG`：调试日志，记录详细的内存布局信息

## 11. 单元测试设计

### 11.1 测试目标

确保只读内存风险优化功能的正确性和完整性，覆盖所有需求涉及的代码路径。

### 11.2 测试文件

- **测试文件**：`tests/ut/runtime/runtime/test/platform/910_95/rt_utest_david_task.cc`
- **被测文件**：
  - `src/runtime/core/src/task/task_fail_callback_manager.cc`
  - `src/runtime/core/src/task/v200/memory_corruption_checker.cc`
  - `src/runtime/core/src/device/v200_base/device_error_proc_c.cc`

### 11.3 测试用例设计

#### 11.3.1 TriggerMemoryCorruptionCheck 函数测试

**测试场景1：RT_EXCEPTION_AICORE 异常**
```cpp
TEST_F(TaskFailCallBackTest, TriggerMemoryCorruptionCheck_AicoreException)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = mockBinHandle;
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x12345678));
    
    // 执行测试
    TriggerMemoryCorruptionCheck(&exceptionInfo, &mockDevice, deviceId);
    
    // 验证结果
    // 检查是否调用了CRC校验函数
}
```

**测试场景2：RT_EXCEPTION_FUSION + RT_FUSION_AICORE_CCU 异常**
```cpp
TEST_F(TaskFailCallBackTest, TriggerMemoryCorruptionCheck_FusionAicoreCcuException)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_CCU;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin = mockBinHandle;
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x12345678));
    
    // 执行测试
    TriggerMemoryCorruptionCheck(&exceptionInfo, &mockDevice, deviceId);
    
    // 验证结果
}
```

**测试场景3：直接传入 binHandle 和 kernelInfo**
```cpp
TEST_F(TaskFailCallBackTest, TriggerMemoryCorruptionCheck_DirectParameters)
{
    // 准备测试数据
    rtExceptionArgsInfo_t kernelInfo;
    memset(&kernelInfo, 0, sizeof(kernelInfo));
    kernelInfo.exceptionKernelInfo.bin = mockBinHandle;
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x12345678));
    
    // 执行测试（传入 nullptr 和直接参数）
    TriggerMemoryCorruptionCheck(nullptr, &mockDevice, deviceId, mockBinHandle, &kernelInfo);
    
    // 验证结果
}
```

**测试场景4：其他异常类型（不触发CRC校验）**
```cpp
TEST_F(TaskFailCallBackTest, TriggerMemoryCorruptionCheck_OtherException)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_UB;  // 其他异常类型
    
    // 执行测试
    TriggerMemoryCorruptionCheck(&exceptionInfo, &mockDevice, deviceId);
    
    // 验证结果：不应该调用CRC校验函数
}
```

**测试场景5：binHandle 为 nullptr**
```cpp
TEST_F(TaskFailCallBackTest, TriggerMemoryCorruptionCheck_NullBinHandle)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;
    
    // 执行测试
    TriggerMemoryCorruptionCheck(&exceptionInfo, &mockDevice, deviceId);
    
    // 验证结果：不应该调用CRC校验函数
}
```

#### 11.3.2 TaskFailCallBackNotify 函数测试

**测试场景1：正常调用流程**
```cpp
TEST_F(TaskFailCallBackTest, TaskFailCallBackNotify_NormalFlow)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.deviceid = deviceId;
    
    // 设置期望
    EXPECT_CALL(mockRuntime, GetUserDevIdByDeviceId(_, _))
        .WillOnce(Return(RT_ERROR_NONE));
    EXPECT_CALL(mockRuntime, GetDevice(_, _, _))
        .WillOnce(Return(&mockDevice));
    
    // 执行测试
    TaskFailCallBackNotify(&exceptionInfo);
    
    // 验证结果
}
```

**测试场景2：Device 为 nullptr**
```cpp
TEST_F(TaskFailCallBackTest, TaskFailCallBackNotify_NullDevice)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.deviceid = deviceId;
    
    // 设置期望
    EXPECT_CALL(mockRuntime, GetUserDevIdByDeviceId(_, _))
        .WillOnce(Return(RT_ERROR_NONE));
    EXPECT_CALL(mockRuntime, GetDevice(_, _, _))
        .WillOnce(Return(nullptr));
    
    // 执行测试
    TaskFailCallBackNotify(&exceptionInfo);
    
    // 验证结果：应该提前返回
}
```

#### 11.3.3 OpTaskFailCallbackNotify 函数测试

**测试场景1：RT_EXCEPTION_AICORE 异常，有回调**
```cpp
TEST_F(TaskFailCallBackTest, OpTaskFailCallbackNotify_AicoreWithCallback)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = mockBinHandle;
    
    // 设置期望
    EXPECT_CALL(mockProgram, opExceptionCallback_)
        .WillOnce(Return(mockCallback));
    EXPECT_CALL(mockCallback, Call(_, _))
        .Times(1);
    
    // 执行测试
    OpTaskFailCallbackNotify(&exceptionInfo);
    
    // 验证结果：应该调用回调函数
}
```

**测试场景2：RT_EXCEPTION_FUSION + RT_FUSION_AICORE_CCU 异常**
```cpp
TEST_F(TaskFailCallBackTest, OpTaskFailCallbackNotify_FusionAicoreCcu)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_CCU;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin = mockBinHandle;
    
    // 设置期望
    EXPECT_CALL(mockProgram, opExceptionCallback_)
        .WillOnce(Return(mockCallback));
    EXPECT_CALL(mockCallback, Call(_, _))
        .Times(1);
    
    // 执行测试
    OpTaskFailCallbackNotify(&exceptionInfo);
    
    // 验证结果：应该调用回调函数
}
```

**测试场景3：binHandle 为 nullptr**
```cpp
TEST_F(TaskFailCallBackTest, OpTaskFailCallbackNotify_NullBinHandle)
{
    // 准备测试数据
    rtExceptionInfo_t exceptionInfo;
    memset(&exceptionInfo, 0, sizeof(exceptionInfo));
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;
    
    // 执行测试
    OpTaskFailCallbackNotify(&exceptionInfo);
    
    // 验证结果：应该提前返回
}
```

#### 11.3.4 ProcessDavidStarsFusionKernelErrorInfo 函数测试

**测试场景1：aicpuError 场景**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_AicpuError)
{
    // 准备测试数据
    StarsDeviceErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(errorInfo));
    errorInfo.u.fusionKernelErrorInfo.aicpuError = 1U;
    errorInfo.u.fusionKernelErrorInfo.comm.streamId = streamId;
    errorInfo.u.fusionKernelErrorInfo.comm.taskId = taskId;
    
    // Mock TaskInfo
    TaskInfo mockTaskInfo;
    mockTaskInfo.type = TS_TASK_TYPE_FUSION_KERNEL;
    
    // 设置期望
    EXPECT_CALL(mockDevice, GetTaskInfo(_, _))
        .WillOnce(Return(&mockTaskInfo));
    EXPECT_CALL(mockDevice, Id_())
        .WillOnce(Return(deviceId));
    
    // 执行测试
    ProcessDavidStarsFusionKernelErrorInfo(&errorInfo, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：应该调用 TriggerMemoryCorruptionCheck
}
```

**测试场景2：aicError 场景**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_AicError)
{
    // 准备测试数据
    StarsDeviceErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(errorInfo));
    errorInfo.u.fusionKernelErrorInfo.aicError = 1U;
    errorInfo.u.fusionKernelErrorInfo.comm.streamId = streamId;
    errorInfo.u.fusionKernelErrorInfo.comm.taskId = taskId;
    
    // Mock TaskInfo
    TaskInfo mockTaskInfo;
    mockTaskInfo.type = TS_TASK_TYPE_FUSION_KERNEL;
    
    // 设置期望
    EXPECT_CALL(mockDevice, GetTaskInfo(_, _))
        .WillOnce(Return(&mockTaskInfo));
    EXPECT_CALL(mockDevice, Id_())
        .WillOnce(Return(deviceId));
    
    // 执行测试
    ProcessDavidStarsFusionKernelErrorInfo(&errorInfo, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：应该调用 TriggerMemoryCorruptionCheck
}
```

**测试场景3：aivError 场景**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_AivError)
{
    // 准备测试数据
    StarsDeviceErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(errorInfo));
    errorInfo.u.fusionKernelErrorInfo.aivError = 1U;
    errorInfo.u.fusionKernelErrorInfo.comm.streamId = streamId;
    errorInfo.u.fusionKernelErrorInfo.comm.taskId = taskId;
    
    // Mock TaskInfo
    TaskInfo mockTaskInfo;
    mockTaskInfo.type = TS_TASK_TYPE_FUSION_KERNEL;
    
    // 设置期望
    EXPECT_CALL(mockDevice, GetTaskInfo(_, _))
        .WillOnce(Return(&mockTaskInfo));
    EXPECT_CALL(mockDevice, Id_())
        .WillOnce(Return(deviceId));
    
    // 执行测试
    ProcessDavidStarsFusionKernelErrorInfo(&errorInfo, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：应该调用 TriggerMemoryCorruptionCheck
}
```

**测试场景4：ccuError 场景（不触发CRC校验）**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_CcuError)
{
    // 准备测试数据
    StarsDeviceErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(errorInfo));
    errorInfo.u.fusionKernelErrorInfo.ccuError = 1U;
    errorInfo.u.fusionKernelErrorInfo.comm.streamId = streamId;
    errorInfo.u.fusionKernelErrorInfo.comm.taskId = taskId;
    
    // Mock TaskInfo
    TaskInfo mockTaskInfo;
    mockTaskInfo.type = TS_TASK_TYPE_FUSION_KERNEL;
    
    // 设置期望
    EXPECT_CALL(mockDevice, GetTaskInfo(_, _))
        .WillOnce(Return(&mockTaskInfo));
    
    // 执行测试
    ProcessDavidStarsFusionKernelErrorInfo(&errorInfo, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：不应该调用 TriggerMemoryCorruptionCheck
}
```

**测试场景5：errTaskPtr 为 nullptr**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_NullTaskPtr)
{
    // 准备测试数据
    StarsDeviceErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(errorInfo));
    errorInfo.u.fusionKernelErrorInfo.aicError = 1U;
    errorInfo.u.fusionKernelErrorInfo.comm.streamId = streamId;
    errorInfo.u.fusionKernelErrorInfo.comm.taskId = taskId;
    
    // 设置期望
    EXPECT_CALL(mockDevice, GetTaskInfo(_, _))
        .WillOnce(Return(nullptr));
    
    // 执行测试
    ProcessDavidStarsFusionKernelErrorInfo(&errorInfo, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：不应该调用 TriggerMemoryCorruptionCheck
}
```

**测试场景6：info 为 nullptr**
```cpp
TEST_F(DeviceErrorProcTest, ProcessDavidStarsFusionKernelErrorInfo_NullInfo)
{
    // 执行测试
    rtError_t ret = ProcessDavidStarsFusionKernelErrorInfo(nullptr, errorNumber, &mockDevice, &mockInsPtr);
    
    // 验证结果：应该返回 RT_ERROR_NONE
    EXPECT_EQ(ret, RT_ERROR_NONE);
}
```

#### 11.3.5 CheckKernelMemoryCorruption 函数测试

**测试场景1：内存正常（CRC匹配）**
```cpp
TEST_F(MemoryCorruptionCheckerTest, CheckKernelMemoryCorruption_Normal)
{
    // 准备测试数据
    rtExceptionArgsInfo_t kernelInfo;
    memset(&kernelInfo, 0, sizeof(kernelInfo));
    kernelInfo.exceptionKernelInfo.kernelName = "test_kernel";
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockKernel, Offset_())
        .WillOnce(Return(0));
    EXPECT_CALL(mockKernel, AicKernelLength_())
        .WillOnce(Return(1024));
    EXPECT_CALL(mockProgram, Data())
        .WillOnce(Return(mockData));
    EXPECT_CALL(mockProgram, GetBinBaseAddr(_))
        .WillOnce(Return(mockDeviceAddr));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x12345678));  // 与Host端CRC相同
    
    // 执行测试
    CheckKernelMemoryCorruption(&mockProgram, &mockDevice, deviceId, &kernelInfo);
    
    // 验证结果：不应该输出错误日志
}
```

**测试场景2：内存损坏（CRC不匹配）**
```cpp
TEST_F(MemoryCorruptionCheckerTest, CheckKernelMemoryCorruption_Corruption)
{
    // 准备测试数据
    rtExceptionArgsInfo_t kernelInfo;
    memset(&kernelInfo, 0, sizeof(kernelInfo));
    kernelInfo.exceptionKernelInfo.kernelName = "test_kernel";
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockKernel, Offset_())
        .WillOnce(Return(0));
    EXPECT_CALL(mockKernel, AicKernelLength_())
        .WillOnce(Return(1024));
    EXPECT_CALL(mockProgram, Data())
        .WillOnce(Return(mockData));
    EXPECT_CALL(mockProgram, GetBinBaseAddr(_))
        .WillOnce(Return(mockDeviceAddr));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x87654321));  // 与Host端CRC不同
    
    // 执行测试
    CheckKernelMemoryCorruption(&mockProgram, &mockDevice, deviceId, &kernelInfo);
    
    // 验证结果：应该输出错误日志
}
```

**测试场景3：kernel 为 nullptr**
```cpp
TEST_F(MemoryCorruptionCheckerTest, CheckKernelMemoryCorruption_NullKernel)
{
    // 准备测试数据
    rtExceptionArgsInfo_t kernelInfo;
    memset(&kernelInfo, 0, sizeof(kernelInfo));
    kernelInfo.exceptionKernelInfo.kernelName = "test_kernel";
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(nullptr));
    
    // 执行测试
    CheckKernelMemoryCorruption(&mockProgram, &mockDevice, deviceId, &kernelInfo);
    
    // 验证结果：应该提前返回
}
```

**测试场景4：kernelInfo 为 nullptr**
```cpp
TEST_F(MemoryCorruptionCheckerTest, CheckKernelMemoryCorruption_NullKernelInfo)
{
    // 执行测试
    CheckKernelMemoryCorruption(&mockProgram, &mockDevice, deviceId, nullptr);
    
    // 验证结果：应该提前返回
}
```

**测试场景5：大kernel（部分校验）**
```cpp
TEST_F(MemoryCorruptionCheckerTest, CheckKernelMemoryCorruption_LargeKernel)
{
    // 准备测试数据
    rtExceptionArgsInfo_t kernelInfo;
    memset(&kernelInfo, 0, sizeof(kernelInfo));
    kernelInfo.exceptionKernelInfo.kernelName = "test_kernel";
    
    // 设置期望
    EXPECT_CALL(mockProgram, GetKernelByName(_))
        .WillOnce(Return(&mockKernel));
    EXPECT_CALL(mockKernel, Offset_())
        .WillOnce(Return(0));
    EXPECT_CALL(mockKernel, AicKernelLength_())
        .WillOnce(Return(2 * 1024 * 1024));  // 2MB，大于1MB阈值
    EXPECT_CALL(mockProgram, Data())
        .WillOnce(Return(mockData));
    EXPECT_CALL(mockProgram, GetBinBaseAddr(_))
        .WillOnce(Return(mockDeviceAddr));
    EXPECT_CALL(mockDevice, CalcDeviceCrc32(_, _, _, _))
        .WillOnce(Return(0x12345678));
    
    // 执行测试
    CheckKernelMemoryCorruption(&mockProgram, &mockDevice, deviceId, &kernelInfo);
    
    // 验证结果：应该只校验部分内存
}
```

### 11.4 测试覆盖率要求

#### 11.4.1 代码覆盖率目标

- **行覆盖率**：≥ 90%
- **分支覆盖率**：≥ 85%
- **函数覆盖率**：100%

#### 11.4.2 覆盖范围

**task_fail_callback_manager.cc**：
- ✅ `TriggerMemoryCorruptionCheck` 函数：所有分支
- ✅ `TaskFailCallBackNotify` 函数：正常流程和异常流程
- ✅ `OpTaskFailCallbackNotify` 函数：所有异常类型
- ✅ `TaskFailCallBackReg` 函数：基本功能
- ✅ `OpTaskFailCallbackReg` 函数：基本功能

**memory_corruption_checker.cc (v200)**：
- ✅ `CheckKernelMemoryCorruption` 函数：所有分支
- ✅ `CalculateCrc32` 函数：边界条件
- ✅ `CalculateCheckSize` 函数：不同kernel大小
- ✅ `CalcDeviceCrc32` 函数：正常和异常流程

**device_error_proc_c.cc**：
- ✅ `ProcessDavidStarsFusionKernelErrorInfo` 函数：所有子任务错误类型
- ✅ `GetExceptionArgsForFusionKernelTask` 函数：正常流程

### 11.5 测试执行

#### 11.5.1 编译测试

```bash
cd /mnt/workspace/gitCode/Jett_Woo/runtime
bash build.sh --ut -v v200
```

#### 11.5.2 运行测试

```bash
cd build/v200/tests/ut/runtime/runtime/test/platform/910_95
./runtime_utest_task_david --gtest_filter="*TaskFailCallBack*:*MemoryCorruption*:*FusionKernelError*"
```

#### 11.5.3 生成覆盖率报告

```bash
cd /mnt/workspace/gitCode/Jett_Woo/runtime
bash build.sh --coverage -v v200
```

### 11.6 测试数据准备

#### 11.6.1 Mock 对象

- `MockDevice`：模拟 Device 类
- `MockProgram`：模拟 Program 类
- `MockKernel`：模拟 Kernel 类
- `MockRuntime`：模拟 Runtime 类

#### 11.6.2 测试数据

- 正常的 kernel 二进制数据
- 损坏的 kernel 二进制数据
- 不同大小的 kernel（小、中、大）
- 各种异常类型的 exceptionInfo

---

**文档版本**：v1.0  
**创建日期**：2026-03-26  
**最后更新**：2026-03-26  
**作者**：Jett_Woo
