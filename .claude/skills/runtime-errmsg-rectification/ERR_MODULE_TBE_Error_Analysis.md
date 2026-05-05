# ERR_MODULE_TBE / RT_NPU_COMMON_INNER_ERROR / RT_TBE_INNER_ERROR 错误上报机制分析

## 文档概述

本文档分析 Runtime 中三个关键错误上报概念的调用链、触发机制和实际日志示例，为错误信息整改提供依据。

---

## 1. 核心概念定义

### 1.1 ERR_MODULE_TBE

**定义位置**：`src/runtime/core/inc/spec/base_info.hpp:253-266`

```cpp
enum RtErrModuleType : uint8_t {
    ERR_MODULE_AICPU = 0U,
    ERR_MODULE_DRV = 1U,
    ERR_MODULE_HCCL = 2U,
    ERR_MODULE_GE = 3U,
    ERR_MODULE_PROFILE = 4U,
    ERR_MODULE_TBE = 5U,     // ← TBE 模块标识
    ERR_MODULE_SYSTEM = 6U,
    ERR_MODULE_RTS = 7U,
    ERR_MODULE_FE = 8U,
    ERR_MODULE_AICPU_TIMEOUT = 9U,
    ERR_MODULE_INVALID_ARGUMENT = 10U,
    ERR_MODULE_MAX = 11U
};
```

**核心特性**：
- ERR_MODULE_TBE 是**模块标识符**，不是错误码
- 用于标识错误来源模块（TBE/AI Core/Vector Core）
- 通过映射数组转换为实际错误码 EZ9999

---

### 1.2 RT_NPU_COMMON_INNER_ERROR

**定义位置**：`src/runtime/core/inc/spec/base_info.hpp:308`

```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";
```

**使用场景**：
- 设备错误映射表（errMsgCommMap_）的值
- 用于标识 AICORE_ERROR 和 AIVECTOR_ERROR 类型的设备硬件错误

---

### 1.3 RT_TBE_INNER_ERROR

**定义位置**：`src/runtime/core/inc/spec/base_info.hpp:316`

```cpp
static constexpr const char_t *RT_TBE_INNER_ERROR = "EZ9999";
```

**使用场景**：
- 模块标识映射数组（RT_MODULE_TYPE_TO_ERR_MSG）的元素
- PrintCoreInfoErrMsg 函数的默认错误码
- ERR_MODULE_TBE 映射后的实际错误码

---

### 1.4 三者核心差异

| 项目 | ERR_MODULE_TBE | RT_NPU_COMMON_INNER_ERROR | RT_TBE_INNER_ERROR |
|------|----------------|--------------------------|-------------------|
| **本质** | 模块标识符（枚举值5） | 错误码字符串常量 | 错误码字符串常量 |
| **定义位置** | base_info.hpp:259 | base_info.hpp:308 | base_info.hpp:316 |
| **数值** | `5U` | `"EZ9999"` | `"EZ9999"` |
| **用途** | 标识错误来源模块 | 设备错误码映射表值 | 模块标识映射数组值 |
| **触发场景** | Stream 错误上报 | 设备 Ringbuffer 错误处理 | 设备错误默认值 |

---

## 2. 错误码映射机制

### 2.1 模块标识 → 错误码映射数组

**定义位置**：`src/runtime/core/inc/base.hpp:165-169`

```cpp
static constexpr const char_t *RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_MAX] = {
    RT_AICPU_INNER_ERROR,   // ERR_MODULE_AICPU(0)   → "E39999"
    RT_DRV_INNER_ERROR,     // ERR_MODULE_DRV(1)    → "EL9999"
    RT_HCCL_INNER_ERROR,    // ERR_MODULE_HCCL(2)   → "EI9999"
    RT_INNER_ERROR,         // ERR_MODULE_GE(3)     → "EE9999"
    RT_PROFILE_INNER_ERROR, // ERR_MODULE_PROFILE(4) → "EK9999"
    RT_TBE_INNER_ERROR,     // ERR_MODULE_TBE(5)    → "EZ9999" ← 关键映射
    RT_SYSTEM_INNER_ERROR,  // ERR_MODULE_SYSTEM(6) → "EE9999"
    RT_INNER_ERROR,         // ERR_MODULE_RTS(7)    → "EE9999"
    RT_FE_INNER_ERROR,      // ERR_MODULE_FE(8)     → "E29999"
    RT_AICPU_TIMEOUT_ERROR, // ERR_MODULE_AICPU_TIMEOUT(9) → "E30008"
    RT_INVALID_ARGUMENT_ERROR // ERR_MODULE_INVALID_ARGUMENT(10) → "EE1001"
};
```

**映射逻辑**：`ERR_MODULE_TBE → RT_TBE_INNER_ERROR → "EZ9999"`

---

### 2.2 设备错误类型映射表

**定义位置**：`src/runtime/core/src/device/device_error_proc.cc:46-49`

```cpp
const std::map<uint64_t, std::string> DeviceErrorProc::errMsgCommMap_ = {
    {AICORE_ERROR, RT_NPU_COMMON_INNER_ERROR},    // ← "EZ9999"
    {AIVECTOR_ERROR, RT_NPU_COMMON_INNER_ERROR},  // ← "EZ9999"
    {AICPU_ERROR, RT_AICPU_INNER_ERROR}           // ← "E39999"
};
```

---

### 2.3 错误处理函数映射表

**定义位置**：`src/runtime/core/src/device/device_error_proc.cc:38-43`

```cpp
const std::map<uint64_t, DeviceErrorProc::ErrorInfoProc> DeviceErrorProc::funcMap_ = {
    {AICORE_ERROR, &DeviceErrorProc::ProcessCoreErrorInfo},
    {AIVECTOR_ERROR, &DeviceErrorProc::ProcessCoreErrorInfo},
    {SDMA_ERROR, &DeviceErrorProc::ProcessSdmaErrorInfo},
    {AICPU_ERROR, &DeviceErrorProc::ProcessAicpuErrorInfo}
};
```

---

## 3. 完整调用链分析

### 3.1 ERR_MODULE_TBE 触发路径（任务执行错误）

#### 调用链流程图

```
用户调用 aclrtSynchronizeStream
  ↓
Stream::Synchronize() (stream.cc:1900)
  ↓
Stream::SynchronizeImpl() (stream.cc:1880)
  ↓
Stream::SynchronizeExecutedTask() (stream.cc:1807)
  ↓
Stream::GetError() (stream.cc:1660)
  ↓
遍历 errorMsg_ 容器 (stream.cc:1688)
  ↓
RT_LOG_CALL_MSG(errMsg.first, errMsg.second.c_str())  ← errMsg.first = ERR_MODULE_TBE (数值5)
  ↓
映射数组查找：RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_TBE] = RT_TBE_INNER_ERROR ("EZ9999")
  ↓
REPORT_CALL_ERROR("EZ9999", format, args) → 上报结构化错误
  ↓
RT_LOG(RT_LOG_ERROR, format, args) → 打印错误日志
```

#### 关键代码片段

**Stream::GetError() - 遍历错误容器**
`src/runtime/core/src/stream/stream.cc:1688-1689`

```cpp
const std::lock_guard<std::mutex> errLock(errorMsgLock_);
for (const auto &errMsg : errorMsg_) {
    RT_LOG_CALL_MSG(errMsg.first, "%s", errMsg.second.c_str());  // errMsg.first = ERR_MODULE_TBE (数值5)
}
```

**RT_LOG_CALL_MSG 宏定义**
`src/runtime/core/inc/base.hpp:184-188`

```cpp
#define RT_LOG_CALL_MSG(module_type, format, ...) \
    do { \
        RT_LOG(RT_LOG_ERROR, format, ##__VA_ARGS__);               \
        REPORT_CALL_ERROR(RT_MODULE_TYPE_TO_ERR_MSG[(module_type)], format, ##__VA_ARGS__);      \
    } while (false)
```

**STREAM_REPORT_ERR_MSG 宏定义**
`src/runtime/core/src/task/inc/task_manager.h:21-28`

```cpp
#define STREAM_REPORT_ERR_MSG(STREAM, ERR_MODULE, format, ...) \
    do { \
        char_t errRecordMsg[MSG_LENGTH] = {};                                          \
        (void)snprintf_truncated_s(errStrDes, MSG_LENGTH, format, ##__VA_ARGS__); \
        (STREAM)->ReportErrorMessage((ERR_MODULE), std::string(errStrDes)); \
        RT_LOG(RT_LOG_ERROR, "%s", errStrDes); \
    } while (false)
```

#### 触发条件

- **用户侧**：调用 `aclrtSynchronizeStream` 或 `aclrtSynchronize` 等同步接口
- **设备侧**：任务执行过程中发生 AI Core/Vector 错误，错误信息被记录到 Stream 的 errorMsg_ 容器
- **上报时机**：Stream 同步时遍历 errorMsg_，通过 RT_LOG_CALL_MSG 上报

---

### 3.2 RT_NPU_COMMON_INNER_ERROR 触发路径（设备硬件错误）

#### 调用链流程图

```
设备 Ringbuffer 中记录硬件错误（errorType = AICORE_ERROR/AIVECTOR_ERROR）
  ↓
Device::ProcErrorInfo() (raw_device.cc:1303)
  ↓
DeviceErrorProc::ProcErrorInfo() (device_error_proc.cc:1075)
  ↓
DeviceErrorProc::ProcTaskErrorWithoutLock() (device_error_proc.cc:1081)
  ↓
DeviceErrorProc::ProcErrorInfoWithoutLock() (device_error_proc.cc:978)
  ↓
从 Device 侧 Ringbuffer 读取错误信息 → ProcessOneElementInRingBuffer() (device_error_proc.cc:895)
  ↓
查找 funcMap_：funcMap_[AICORE_ERROR] → ProcessCoreErrorInfo
  ↓
DeviceErrorProc::ProcessCoreErrorInfo() (device_error_core_proc.cc:305)
  ↓
DeviceErrorProc::PrintCoreInfoErrMsg() (device_error_core_proc.cc:263)
  ↓
查找 errMsgCommMap_：errMsgCommMap_[AICORE_ERROR] = RT_NPU_COMMON_INNER_ERROR ("EZ9999")
  ↓
REPORT_INNER_ERROR("EZ9999", format, args) → 上报结构化错误
```

#### 关键代码片段

**PrintCoreInfoErrMsg 函数**
`src/runtime/core/src/device/device_error_core_proc.cc:263-303`

```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    std::string errLevel(RT_TBE_INNER_ERROR);  // 默认值 "EZ9999"
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errLevel = it->second;  // 查找到 RT_NPU_COMMON_INNER_ERROR ("EZ9999")
    }
    
    snprintf_truncated_s(buffer, MSG_LENGTH, 
        "The device(%u), core list[%s], error code is:", 
        coreInfo->u.coreErrorInfo.deviceId, errorCode.c_str());
    
    // 循环打印每个 core 的错误码
    for (coreIdx = 0; coreIdx < coreNum; ++coreIdx) {
        sprintf_s(buffer, MSG_LENGTH, "coreId(%2lu):", coreIdx);
        sprintf_s(buffer + countTotal, MSG_LENGTH - countTotal, "%#16llx    ", aicError);
        REPORT_INNER_ERROR(errLevel.c_str(), "%s", buffer);  // 上报 "EZ9999"
    }
}
```

#### 触发条件

- **设备侧**：NPU 芯片 AI Core/Vector 硬件发生异常（ECC错误、地址越界、超时等）
- **数据来源**：设备 Ringbuffer 中存储的错误信息，errorType 字段为 `AICORE_ERROR` 或 `AIVECTOR_ERROR`
- **上报时机**：Stream 同步或任务等待时，读取 Ringbuffer 并处理错误信息

---

### 3.3 RT_TBE_INNER_ERROR 触发路径（默认值和映射值）

#### 调用链流程图

RT_TBE_INNER_ERROR 作为**默认错误码**和**映射值**，有两种触发方式：

**方式1：作为默认值**
```
设备 Ringbuffer 错误处理 → ProcessCoreErrorInfo() → PrintCoreInfoErrMsg()
  ↓
std::string errLevel(RT_TBE_INNER_ERROR)  ← 默认值 "EZ9999"
  ↓
如果 errMsgCommMap_ 中未找到对应错误类型 → 使用默认值
  ↓
REPORT_INNER_ERROR("EZ9999", format, args)
```

**方式2：作为映射值**
```
STREAM_REPORT_ERR_MSG(stream, ERR_MODULE_TBE, format, args)
  ↓
stream->ReportErrorMessage(ERR_MODULE_TBE, errMsg)  ← 存储模块标识数值5
  ↓
Stream::GetError() 遍历 errorMsg_ → RT_LOG_CALL_MSG(errMsg.first, errMsg.second)
  ↓
RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_TBE] = RT_TBE_INNER_ERROR ("EZ9999")
  ↓
REPORT_CALL_ERROR("EZ9999", format, args)
```

#### 关键代码片段

**作为默认值**
`src/runtime/core/src/device/device_error_core_proc.cc:265`

```cpp
std::string errLevel(RT_TBE_INNER_ERROR);  // 默认值 "EZ9999"
```

**作为映射值**
`src/runtime/core/inc/base.hpp:167`

```cpp
RT_TBE_INNER_ERROR,  // ERR_MODULE_TBE(5) → "EZ9999"
```

#### 触发条件

- **作为映射值**：ERR_MODULE_TBE 被 RT_LOG_CALL_MSG 映射为 RT_TBE_INNER_ERROR
- **作为默认值**：设备错误处理时，如果 errMsgCommMap_ 中未找到对应类型，使用 RT_TBE_INNER_ERROR

---

### 3.4 三者关系图

```
用户调用同步接口
      ↓
Stream::GetError() 遍历 errorMsg_
      ↓
errorMsg_ 存储的是 ERR_MODULE_TBE (数值5)
      ↓
RT_LOG_CALL_MSG(ERR_MODULE_TBE)
      ↓
映射数组：RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_TBE] = RT_TBE_INNER_ERROR ("EZ9999")
      ↓
REPORT_CALL_ERROR("EZ9999", format, args)

-------------------------------------------------------

设备 Ringbuffer 错误 (errorType = AICORE_ERROR)
      ↓
ProcessCoreErrorInfo() → PrintCoreInfoErrMsg()
      ↓
查找映射表：errMsgCommMap_[AICORE_ERROR] = RT_NPU_COMMON_INNER_ERROR ("EZ9999")
      ↓
REPORT_INNER_ERROR("EZ9999", format, args)
```

---

## 4. 实际上报日志示例

### 4.1 ERR_MODULE_TBE 上报示例（任务执行错误）

#### 上报代码
`src/runtime/core/src/task/task_info/davinci/davinci_kernel_task.cc:1176-1214`

```cpp
STREAM_REPORT_ERR_MSG(reportStream, ERR_MODULE_TBE,
    "[DFX_INFO]AI Core kernel execution failed, device_id=%u, stream_id=%d, report_stream_id=%d, task_id=%u,"
    " flip_num=%hu, fault kernel_name=%s, fault kernel info ext=%s, program is NULL!", 
    devId, streamId, reportStream->Id_(), taskId, taskInfo->flipNum, kernelNameStr.c_str(), kernelInfoExt.c_str());
```

#### 实际日志示例

**错误码**：EZ9999（通过 ERR_MODULE_TBE → RT_TBE_INNER_ERROR 映射）

**上报内容**：
```
[DFX_INFO]AI Core kernel execution failed, device_id=0, stream_id=5, report_stream_id=6, task_id=123, 
flip_num=2, fault kernel_name=resnet50_conv2d, fault kernel info ext=tiling_key=12345, program is NULL!
```

**完整日志格式**：
```
[EZ9999] [DFX_INFO]AI Core kernel execution failed, device_id=0, stream_id=5, report_stream_id=6, task_id=123, 
flip_num=2, fault kernel_name=resnet50_conv2d, fault kernel info ext=tiling_key=12345, program is NULL!
```

**典型场景**：
- AI Core kernel 执行失败（program 为 NULL）
- AI Core kernel 执行失败（context 为 NULL）
- AI Core kernel 执行失败（module 为 NULL）

---

### 4.2 RT_NPU_COMMON_INNER_ERROR 上报示例（设备硬件错误）

#### 上报代码
`src/runtime/core/src/device/device_error_core_proc.cc:279-301`

```cpp
snprintf_truncated_s(buffer, MSG_LENGTH, 
    "The device(%u), core list[%s], error code is:", 
    coreInfo->u.coreErrorInfo.deviceId, errorCode.c_str());

for (coreIdx = 0; coreIdx < coreNum; ++coreIdx) {
    sprintf_s(buffer + countTotal, MSG_LENGTH - countTotal, "%#16llx    ", aicError);
    REPORT_INNER_ERROR(errLevel.c_str(), "%s", buffer);  // 上报 EZ9999
}
```

#### 实际日志示例

**错误码**：EZ9999（RT_NPU_COMMON_INNER_ERROR）

**上报内容**：
```
The device(0), core list[0-7], error code is:
coreId( 0):    0x0000000000000042    
coreId( 4):    0x0000000000000018    
```

**完整日志格式**：
```
[EZ9999] The device(0), core list[0-7], error code is:
[EZ9999] coreId( 0):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
[EZ9999] coreId( 4):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
```

**错误码含义**：
- `0x0000000000000042`：UB MEM traffic timeout exception（UB 内存流量超时）
- `0x0000000000000018`：CCU_DIV0（除零错误）
- `0x0000000000000000`：timeout or trap error（超时或 trap 错误）

**典型场景**：
- AI Core ECC 错误
- AI Core 地址越界
- AI Core 超时
- AI Vector Core 硬件异常

---

#### 4.2.1 PrintCoreInfoErrMsg 函数 buffer 内容分析

**函数定义位置**：`src/runtime/core/src/device/device_error_core_proc.cc:263-303`

```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    std::string errLevel(RT_TBE_INNER_ERROR);
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errLevel = it->second;
    }
    std::array<char_t, MSG_LENGTH> buffer {};

    std::string errorCode;
    if (coreInfo->u.coreErrorInfo.coreNum == 0U) {
        errorCode = "none";
    } else {
        errorCode = std::string("0-") + std::to_string(coreInfo->u.coreErrorInfo.coreNum - 1U);
    }

    (void)snprintf_truncated_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH),
        "The device(%u), core list[%s], error code is:", static_cast<uint32_t>(coreInfo->u.coreErrorInfo.deviceId),
        errorCode.c_str());
    uint16_t coreIdx;
    int32_t countTotal = 0;
    int32_t cnt = 0;
    for (coreIdx = 0U; coreIdx < coreInfo->u.coreErrorInfo.coreNum; ++coreIdx) {
        if ((static_cast<int32_t>(coreIdx) % 4) == 0) {   // 4 表示每4个core一组
            REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
            countTotal = sprintf_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH), "coreId(%2lu):",
                static_cast<uint64_t>(coreIdx));
            COND_RETURN_VOID(countTotal < 0, "sprintf_s failed, cnt=%d.", cnt);
        }
        if ((countTotal >= MSG_LENGTH) || (coreIdx >= MAX_RECORD_CORE_NUM)) {
            break;
        }
        cnt = sprintf_s(&(buffer[countTotal]), static_cast<size_t>(MSG_LENGTH) - static_cast<size_t>(countTotal),
                        "%#16" PRIx64 "    ", coreInfo->u.coreErrorInfo.info[coreIdx].aicError);
        COND_RETURN_VOID(cnt < 0, "sprintf_s failed, cnt=%d, countTotal=%d.", cnt, countTotal);
        countTotal += cnt;
    }
    if (static_cast<int32_t>(coreIdx) > 0) {   // 4 表示每4个core一组, 最后只要cordIdx > 0, 总是会有最后一组没打印
        REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
    }
}
```

##### buffer[0] 内容变化流程

**第1步：初始化填充（循环前）**

```cpp
snprintf_truncated_s(&(buffer[0]), MSG_LENGTH,
    "The device(%u), core list[%s], error code is:", deviceId, errorCode.c_str());
```

**buffer[0] 内容**：
```
The device(0), core list[0-7], error code is:
```

**第2步：进入循环（每4个core一组）**

当 `coreIdx = 0` 时：
```cpp
// 1. 上报当前 buffer（包含上面的内容）
REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));

// 2. 重置 buffer 为新的 coreId
sprintf_s(&(buffer[0]), MSG_LENGTH, "coreId(%2lu):", coreIdx);

// 3. 追加第一个 core 的错误码
sprintf_s(buffer + countTotal, MSG_LENGTH - countTotal, "%#16llx    ", aicError);
```

**buffer[0] 内容变化**：
```
coreId( 0):    0x0000000000000042    
```

**第3步：继续追加（coreIdx = 1, 2, 3）**

```cpp
sprintf_s(buffer + countTotal, MSG_LENGTH - countTotal, "%#16llx    ", aicError);
```

**buffer[0] 内容变化**：
```
coreId( 0):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
```

**第4步：第4个core时上报并重置（coreIdx = 4）**

```cpp
// 1. 上报第0-3组的内容
REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));

// 2. 重置 buffer
sprintf_s(&(buffer[0]), MSG_LENGTH, "coreId(%2lu):", coreIdx);
```

**buffer[0] 内容变化**：
```
coreId( 4):    
```

然后继续追加：
```
coreId( 4):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
```

##### 实际上报的完整字符串序列

假设有 8 个 core 发生错误，错误码分别为：
- core 0: `0x0000000000000042`（UB MEM traffic timeout）
- core 1: `0x0000000000000018`（CCU_DIV0）
- core 2: `0x0000000000000000`（timeout）
- core 3: `0x0000000000000000`（timeout）
- core 4-7: 同上

**上报序列表格**：

| 上报次数 | buffer[0] 内容 |
|---------|---------------|
| **第1次** | `The device(0), core list[0-7], error code is:` |
| **第2次** | `coreId( 0):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    ` |
| **第3次** | `coreId( 4):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    ` |

##### 完整上报示例

```
[EZ9999] The device(0), core list[0-7], error code is:
[EZ9999] coreId( 0):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
[EZ9999] coreId( 4):    0x0000000000000042    0x0000000000000018    0x0000000000000000    0x0000000000000000    
```

##### 关键要点

**buffer[0] 内容变化规律**：

1. **第一次填充**：设备信息和 core 列表范围
   ```
   The device(%u), core list[%s], error code is:
   ```

2. **循环中**：每4个core一组
   ```
   coreId(%2lu):    [error_code_0]    [error_code_1]    [error_code_2]    [error_code_3]    
   ```

3. **格式说明**：
   - `coreId(%2lu)`：core ID 占2位（如 ` 0`、` 4`）
   - `%#16llx    `：错误码占16位十六进制（如 `0x0000000000000042    `）
   - 每4个core一组，每组上报一次

**sprintf_s 追加逻辑**：

```cpp
cnt = sprintf_s(&(buffer[countTotal]), MSG_LENGTH - countTotal,
                "%#16" PRIx64 "    ", aicError);
countTotal += cnt;
```

- `countTotal` 记录当前位置
- 每次追加 `16` 位十六进制 + `4` 个空格 = `20` 字符
- 每组最多4个core，即最多追加 `4 × 20 = 80` 字符

**上报时机**：

```cpp
if ((static_cast<int32_t>(coreIdx) % 4) == 0) {   // 每4个core一组
    REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));  // 上报当前组
    sprintf_s(&(buffer[0]), MSG_LENGTH, "coreId(%2lu):", coreIdx);  // 重置为下一组
}
```

- 当 `coreIdx % 4 == 0` 时（即 coreIdx = 0, 4, 8, ...）
- 先上报上一组的内容
- 再重置 buffer 为新的 coreId

---

### 4.3 ERR_MODULE_TBE 上报示例（设备错误详细日志）

#### 上报代码
`src/runtime/core/src/device/device_error_core_proc.cc:211-228`

```cpp
RT_LOG_CALL_MSG(ERR_MODULE_TBE,
    "The error from device(%hu), serial number is %" PRIu64 ", "
    "there is an error of %s, core id is %" PRIu64 ", "
    "error code = %#" PRIx64 ", dump info: "
    "pc start: %#" PRIx64 ", current: %#" PRIx64 ", "
    "vec error info: %#" PRIx64 ", mte error info: %#" PRIx64 ", "
    "ifu error info: %#" PRIx64 ", ccu error info: %#" PRIx64 ", "
    "cube error info: %#" PRIx64 ", biu error info: %#" PRIx64 ", "
    "aic error mask: %#" PRIx64 ", para base: %#" PRIx64 ", errorStr: %s",
    deviceId, errorNumber, coreType.c_str(), coreId, aicError, 
    pcStart, currentPC, vecErrInfo, mteErrInfo, ifuErrInfo, ccuErrInfo, 
    cubeErrInfo, biuErrInfo, aicErrorMask, paraBase, errorStr.c_str());
```

#### 实际日志示例

**错误码**：EZ9999（ERR_MODULE_TBE → RT_TBE_INNER_ERROR 映射）

**上报内容**：
```
The error from device(0), serial number is 1234567890, there is an error of aicore, core id is 5, 
error code = 0x0000000000000042, dump info: 
pc start: 0x0000000012345678, current: 0x0000000012345999, 
vec error info: 0x0000000000000000, mte error info: 0x0000000000000001, 
ifu error info: 0x0000000000000000, ccu error info: 0x0000000000000002, 
cube error info: 0x0000000000000000, biu error info: 0x0000000000000000, 
aic error mask: 0x0000000000000042, para base: 0x0000000012345000, 
errorStr: UB MEM traffic timeout exception
```

**完整日志格式**：
```
[EZ9999] The error from device(0), serial number is 1234567890, there is an error of aicore, core id is 5, 
error code = 0x0000000000000042, dump info: 
pc start: 0x0000000012345678, current: 0x0000000012345999, 
vec error info: 0x0000000000000000, mte error info: 0x0000000000000001, 
ifu error info: 0x0000000000000000, ccu error info: 0x0000000000000002, 
cube error info: 0x0000000000000000, biu error info: 0x0000000000000000, 
aic error mask: 0x0000000000000042, para base: 0x0000000012345000, 
errorStr: UB MEM traffic timeout exception
```

**扩展信息上报**（device_error_core_proc.cc:231-259）：
```
[EZ9999] The extend info from device(0), serial number is 1234567890, there is aicore error, core id is 5, 
aicore int: 0x0000000000000001, aicore error2: 0x0000000000000042, axi clamp ctrl: 0x0000000000000000, 
axi clamp state: 0x0000000000000001, biu status0: 0x0000000000000000, biu status1: 0x0000000000000000, 
clk gate mask: 0x0000000000000001, dbg addr: 0x0000000012345000, 
ecc en: 0x0000000000000001, mte ccu ecc 1bit error: 0x0000000000000000, 
vector cube ecc 1bit error: 0x0000000000000000, run stall: 0x0000000000000000, 
dbg data0: 0x0000000000000001, dbg data1: 0x0000000000000002, 
dbg data2: 0x0000000000000003, dbg data3: 0x0000000000000004, dfx data: 0x0000000000000005
```

**典型场景**：
- AI Core 硬件异常（从设备 Ringbuffer 读取）
- AI Vector 硬件异常
- 设备 D-die 错误
- 设备 FFTS+ 错误

---

### 4.4 三者日志对比

| 项目 | ERR_MODULE_TBE（任务错误） | RT_NPU_COMMON_INNER_ERROR（硬件错误） | ERR_MODULE_TBE（详细日志） |
|------|--------------------------|--------------------------------------|--------------------------|
| **错误码** | EZ9999 | EZ9999 | EZ9999 |
| **上报方式** | STREAM_REPORT_ERR_MSG | REPORT_INNER_ERROR | RT_LOG_CALL_MSG → REPORT_CALL_ERROR |
| **关键信息** | kernel_name, stream_id, task_id | device_id, core_list, error_code | device_id, core_id, pc_start, error_registers |
| **触发时机** | 任务执行失败（kernel 执行异常） | 设备 Ringbuffer 硬件错误 | 设备错误处理流程 |
| **信息来源** | 任务执行过程 | 设备 Ringbuffer（AICORE_ERROR） | 设备 Ringbuffer 详细寄存器信息 |
| **日志格式** | `[DFX_INFO]AI Core kernel execution failed...` | `The device(0), core list[0-7], error code is:...` | `The error from device(0), serial number is..., dump info:...` |

---

## 5. 问题诊断

### 5.1 核心问题汇总

| 问题维度 | 具体问题 | 影响 |
|---------|---------|------|
| **错误码归属混乱** | EZ9999 属于 "AclNN Errors"（Z模块），但 ERR_MODULE_TBE 用于 Runtime 设备错误 | 用户看到 AclNN 错误码，但实际是 Runtime 设备故障 |
| **错误信息过于宽泛** | EZ9999 的 ErrMessage 为 `%s`，无固定模板 | 无法指导用户定位具体问题 |
| **模块标识语义不清** | ERR_MODULE_TBE 既标识 TBE 算子，又标识 AI Core 硬件错误 | 用户混淆算子错误和硬件故障 |
| **上报机制差异** | RT_LOG_CALL_MSG 使用错误码，STREAM_REPORT_ERR_MSG 使用模块标识数值 | 两种路径不一致 |
| **错误码共用** | AICORE_ERROR 和 AIVECTOR_ERROR 都使用 EZ9999 | 无法区分不同硬件错误类型 |
| **缺少指导信息** | EZ9999 的 suggestion 过于宽泛（"Check CANN package/environment"） | 无法指导用户自闭环 |

---

### 5.2 EZ9999 错误码定义分析

**定义位置**：`src/dfx/error_manager/error_code.json:2977`

```json
{
  "errClass": "AclNN Errors",
  "errTitle": "AclNN_Inner_Error",
  "ErrCode": "EZ9999",
  "ErrMessage": "%s",
  "Arglist": "message",
  "suggestion": {
    "Possible Cause": "N/A",
    "Solution": "1. Check whether the CANN package is correct.\n2. Check whether the environment variable is correct."
  }
}
```

**问题**：
- ErrMessage 为 `%s`，无固定模板，只能依赖上报时传入的字符串
- suggestion 过于宽泛，无法针对具体硬件错误提供指导

---

### 5.3 AI Core 错误码映射分析

**定义位置**：`src/runtime/core/src/common/error_code.cc:113-124`

```cpp
{TS_ERROR_AICORE_TIMEOUT, RT_ERROR_TSFW_AICORE_TIMEOUT, ERR_MODULE_TBE, "aicore timeout"},
{TS_ERROR_AICORE_EXCEPTION, RT_ERROR_TSFW_AICORE_EXCEPTION, ERR_MODULE_TBE, "aicore exception"},
{TS_ERROR_AICORE_TRAP_EXCEPTION, RT_ERROR_TSFW_AICORE_TRAP_EXCEPTION, ERR_MODULE_TBE, "aicore trap exception"},
{TS_ERROR_VECTOR_CORE_TIMEOUT, RT_ERROR_TSFW_VECTOR_CORE_TIMEOUT, ERR_MODULE_TBE, "vector core timeout"},
{TS_ERROR_VECTOR_CORE_EXCEPTION, RT_ERROR_TSFW_VECTOR_CORE_EXCEPTION, ERR_MODULE_TBE, "vector core exception"},
{TS_ERROR_VECTOR_CORE_TRAP_EXCEPTION, RT_ERROR_TSFW_VECTOR_CORE_TRAP_EXCEPTION, ERR_MODULE_TBE, "vector core trap exception"},
```

**说明**：
- AI Core timeout、exception、trap 错误都映射到 ERR_MODULE_TBE
- 最终都上报 EZ9999 错误码
- 无法区分具体的错误类型

---

## 6. 整改建议

### 6.1 方案A：新增 Runtime 专用设备错误码

#### 新增错误码定义（error_code.json）

```json
{
  "errClass": "RTS Errors",
  "errTitle": "Execution_Error_AICORE",
  "ErrCode": "EE9001",
  "ErrMessage": "AI Core execution error on device %s, core %s. Error code: %#llx. Reason: %s.",
  "Arglist": "device_id, core_id, error_code, reason",
  "suggestion": {
    "Possible Cause": "1. Hardware exception occurred on AI Core. 2. Memory access violation. 3. ECC error.",
    "Solution": "1. Check device log for detailed error information. 2. Contact technical support at https://www.hiascend.com/support."
  }
},
{
  "errClass": "RTS Errors",
  "errTitle": "Execution_Error_AIVECTOR",
  "ErrCode": "EE9002",
  "ErrMessage": "AI Vector execution error on device %s, core %s. Error code: %#llx. Reason: %s.",
  "Arglist": "device_id, core_id, error_code, reason",
  "suggestion": {
    "Possible Cause": "1. Hardware exception on AI Vector. 2. Memory access violation. 3. ECC error.",
    "Solution": "1. Check device log for detailed error information. 2. Contact technical support."
  }
}
```

#### 新增错误码常量（base_info.hpp）

```cpp
static constexpr const char_t *RT_AICORE_INNER_ERROR = "EE9001";
static constexpr const char_t *RT_AIVECTOR_INNER_ERROR = "EE9002";
```

#### 修改模块标识映射数组（base.hpp:165-169）

```cpp
static constexpr const char_t *RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_MAX] = {
    RT_AICPU_INNER_ERROR,   // ERR_MODULE_AICPU(0)   → "E39999"
    RT_DRV_INNER_ERROR,     // ERR_MODULE_DRV(1)    → "EL9999"
    RT_HCCL_INNER_ERROR,    // ERR_MODULE_HCCL(2)   → "EI9999"
    RT_INNER_ERROR,         // ERR_MODULE_GE(3)     → "EE9999"
    RT_PROFILE_INNER_ERROR, // ERR_MODULE_PROFILE(4) → "EK9999"
    RT_AICORE_INNER_ERROR,  // ERR_MODULE_TBE(5)    → "EE9001" ← 改为专用错误码
    RT_SYSTEM_INNER_ERROR,  // ERR_MODULE_SYSTEM(6) → "EE9999"
    RT_INNER_ERROR,         // ERR_MODULE_RTS(7)    → "EE9999"
    RT_FE_INNER_ERROR,      // ERR_MODULE_FE(8)     → "E29999"
    RT_AICPU_TIMEOUT_ERROR, // ERR_MODULE_AICPU_TIMEOUT(9) → "E30008"
    RT_INVALID_ARGUMENT_ERROR // ERR_MODULE_INVALID_ARGUMENT(10) → "EE1001"
};
```

#### 修改设备错误映射表（device_error_proc.cc:46-49）

```cpp
const std::map<uint64_t, std::string> DeviceErrorProc::errMsgCommMap_ = {
    {AICORE_ERROR, RT_AICORE_INNER_ERROR},    // 改用 EE9001
    {AIVECTOR_ERROR, RT_AIVECTOR_INNER_ERROR}, // 改用 EE9002
    {AICPU_ERROR, RT_AICPU_INNER_ERROR}
};
```

#### 修改默认错误码（device_error_core_proc.cc:265）

```cpp
std::string errLevel(RT_AICORE_INNER_ERROR);  // 默认值改为 EE9001
```

---

### 6.2 方案B：优化现有 EZ9999

#### 优化错误码模板（error_code.json）

```json
{
  "errClass": "AclNN Errors",
  "errTitle": "Execution_Error_Device_Hardware",
  "ErrCode": "EZ9999",
  "ErrMessage": "Device hardware error occurred on device %s, core type %s, core ID %s. Error code: %#llx. Reason: %s.",
  "Arglist": "device_id, core_type, core_id, error_code, reason",
  "suggestion": {
    "Possible Cause": "1. Hardware exception on AI Core/Vector. 2. Memory access violation. 3. ECC error.",
    "Solution": "1. Check device log for detailed error information. 2. Contact technical support."
  }
}
```

#### 优化上报信息内容

- 在上报时提供更详细的错误信息（包含设备ID、Core ID、错误类型）
- 明确 EZ9999 为 "设备硬件内部错误" 的专用码
- 区分 AICORE 和 AIVECTOR 错误信息

---

### 6.3 推荐方案

**推荐方案A**：新增 Runtime 专用设备错误码（EE9001/EE9002）

#### 推荐理由

1. **错误码归属清晰**：属于 "RTS Errors"，符合 Runtime 内部错误规范（EE9000-EE9999）
2. **错误类型可区分**：AI Core 和 AI Vector 错误分别使用不同错误码
3. **错误信息可指导定位**：包含设备ID、错误类型、错误码等关键信息
4. **符合规范要求**：内部错误使用 REPORT_INNER_ERROR + EE9000系列错误码
5. **向后兼容**：保留 EZ9999 用于其他 AclNN 模块错误

#### 实施影响

- 需修改 RT_MODULE_TYPE_TO_ERR_MSG 映射数组
- 需新增 error_code.json 配置
- 需修改设备错误处理逻辑（device_error_proc.cc）
- **不影响用户 API 调用**（返回值保持不变）

---

## 7. 关键文件清单

### 7.1 错误码定义

| 文件 | 路径 | 内容 |
|------|------|------|
| error_code.json | src/dfx/error_manager/error_code.json | EZ9999 错误码模板定义 |
| base_info.hpp | src/runtime/core/inc/spec/base_info.hpp | ERR_MODULE_TBE 枚举定义、错误码常量定义 |
| base.hpp | src/runtime/core/inc/base.hpp | 模块标识映射数组定义 |

### 7.2 设备错误处理

| 文件 | 路径 | 内容 |
|------|------|------|
| device_error_proc.cc | src/runtime/core/src/device/device_error_proc.cc | 错误处理函数映射表、errMsgCommMap_ 定义 |
| device_error_core_proc.cc | src/runtime/core/src/device/device_error_core_proc.cc | ProcessCoreErrorInfo、PrintCoreInfoErrMsg 实现 |
| raw_device.cc | src/runtime/core/src/device/raw_device.cc | ProcErrorInfo 调用入口 |

### 7.3 Stream 错误处理

| 文件 | 路径 | 内容 |
|------|------|------|
| stream.cc | src/runtime/core/src/stream/stream.cc | Stream::GetError、Synchronize 实现 |
| task_manager.h | src/runtime/core/src/task/inc/task_manager.h | STREAM_REPORT_ERR_MSG 宏定义 |

### 7.4 任务错误上报

| 文件 | 路径 | 内容 |
|------|------|------|
| davinci_kernel_task.cc | src/runtime/core/src/task/task_info/davinci/davinci_kernel_task.cc | AI Core 任务错误上报示例 |

---

## 8. 附录：错误码速查表

### 8.1 Runtime 内部错误码（EE9000系列）

| 错误码 | 适用场景 | 建议命名 |
|--------|---------|---------|
| **EE9001** | AI Core 执行错误 | Execution_Error_AICORE |
| **EE9002** | AI Vector 执行错误 | Execution_Error_AIVECTOR |
| **EE9003** | 设备硬件故障（通用） | Execution_Error_Device_Hardware |

### 8.2 模块标识枚举值

| 枚举值 | 数值 | 映射错误码 | 适用模块 |
|--------|-----|-----------|---------|
| ERR_MODULE_AICPU | 0 | E39999 | AI CPU |
| ERR_MODULE_DRV | 1 | EL9999 | Driver |
| ERR_MODULE_HCCL | 2 | EI9999 | HCCL |
| ERR_MODULE_GE | 3 | EE9999 | GE |
| ERR_MODULE_PROFILE | 4 | EK9999 | Profile |
| ERR_MODULE_TBE | 5 | EZ9999 | TBE/AI Core |
| ERR_MODULE_SYSTEM | 6 | EE9999 | System |
| ERR_MODULE_RTS | 7 | EE9999 | RTS |
| ERR_MODULE_FE | 8 | E29999 | FE |
| ERR_MODULE_AICPU_TIMEOUT | 9 | E30008 | AI CPU Timeout |
| ERR_MODULE_INVALID_ARGUMENT | 10 | EE1001 | Invalid Argument |

### 8.3 设备错误类型映射

| 错误类型 | 数值 | 映射错误码 | 适用场景 |
|---------|-----|-----------|---------|
| AICORE_ERROR | 0 | EZ9999 | AI Core 硬件错误 |
| AIVECTOR_ERROR | 1 | EZ9999 | AI Vector 硬件错误 |
| AICPU_ERROR | 2 | E39999 | AI CPU 错误 |
| SDMA_ERROR | 3 | EI0012 | SDMA 错误 |

---

## 9. 总结

本文档完整分析了 ERR_MODULE_TBE、RT_NPU_COMMON_INNER_ERROR、RT_TBE_INNER_ERROR 的定义、映射机制、调用链和实际上报示例。

**核心发现**：
1. 三者最终都上报 EZ9999 错误码，但触发路径和机制不同
2. EZ9999 错误码归属混乱（属于 AclNN Errors，但用于 Runtime 设备错误）
3. 错误信息过于宽泛，无法指导用户定位问题

**整改方向**：
- 新增 Runtime 专用设备错误码（EE9001/EE9002）
- 完善错误码模板和指导信息
- 区分不同硬件错误类型

**预期收益**：
- 错误码归属清晰，符合 Runtime 内部错误规范
- 用户可根据错误码快速定位硬件错误类型
- 提升错误信息可读性和用户体验