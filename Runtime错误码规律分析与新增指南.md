# Runtime 错误码规律分析与新增指南

## 一、现有错误码完整列表

### RTS Errors（EE系列）

| 错误码 | errTitle | ErrMessage | Arglist | 错误类型 |
|--------|----------|------------|---------|---------|
| EE1001 | Invalid_Argument | The argument is invalid.Reason: %s | extend_info | 参数错误（通用） |
| EE1002 | Execution_Error_Stream_Synchronize_Timeout | Stream synchronize timeout. %s | extend_info | 执行错误（超时） |
| EE1003 | Invalid_Argument | %s failed because value %s for parameter %s is invalid. Expected value: %s. | func, value, param, expect | 参数错误（值+期望） |
| EE1004 | Invalid_Argument_Null_Pointer | %s failed because %s cannot be a NULL pointer. | func, param | 参数错误（空指针） |
| EE1005 | Not_Supported | The current system or device does not support %s. | func | 不支持（系统/设备） |
| EE1006 | Not_Supported | %s execution failed because %s is not supported. | func, type | 不支持（类型） |
| EE1007 | Resource_Error_Bind_Stream | Failed to bind stream with ID %s. Reason: %s. | id, reason | 资源错误（绑定） |
| EE1008 | Execution_Error_Load_OP_Kernel | OP kernel loading failed. Reason: %s. | reason | 执行错误（加载） |
| EE1009 | Execution_Error_Model | Failed to execute model with ID %s. Reason: %s. | id, reason | 执行错误（模型） |
| EE1010 | Execution_Error_Invalid_Context | %s execution failed because %s does not belong to the current context. | func, object | 执行错误（上下文） |
| EE1011 | Invalid_Argument | %s failed. Value %s for parameter %s is invalid. Reason: %s. | func, value, param, reason | 参数错误（值+原因） |
| EE1012 | Invalid_Argument | %s failed. Value %s for %s is invalid. Reason: %s. | func, value, param, reason | 参数错误（值+原因） |
| EE1013 | Resource_Error_Insufficient_Host_Memory | Failed to allocate %s bytes host memory for Runtime. | buf_size | 资源错误（内存） |
| EE1014 | File_Operation_Error_Parse | Failed to parse the binary file of the operator. Reason: %s. | reason | 文件错误（解析） |
| EE1015 | Package_Error_Incorrect_Driver_Version | %s failed. Reason: The driver version capacity is insufficient. %s | func, reason | 包错误（驱动版本） |
| EE1016 | Not_Supported | %s failed. Reason: %s. | func, reason | 不支持（通用） |
| EE1017 | Invalid_Argument | %s failed. Parameter %s is invalid. Reason: %s. | func, param, reason | 参数错误（参数+原因） |
| EE1018 | Invalid_Argument_API_Call_Sequence | %s failed. Reason: %s. | func, reason | 参数错误（调用顺序） |
| EE1019 | Execution_Error | %s (for delivering tasks to the stream) failed. Reason: %s. | func, reason | 执行错误（任务） |
| EE1020 | Invalid_Argument | %s failed. Reason: Standard function %s failed. [Errno %s] %s. %s | func1, func2, ret_code, reason, extend_info | 参数错误（标准函数） |
| EE2002 | Config_Error_Invalid_Environment_Variable | Value %s for environment variable %s is invalid. Expected value: %s. | value, env, expect | 配置错误（环境变量） |
| EE4001 | Model_Binding_Errors | Failed to bind the stream to the model. %s | extend_info | 模型错误（绑定） |
| EE4002 | Model_Unbinding_Errors | Failed to unbind the stream to the model. %s | extend_info | 模型错误（解绑） |
| EE4004 | Profiling_Enable_Errors | Failed to enable profiling. %s | extend_info | Profiling错误 |
| WE0001 | Not_Supported | Failed to %s because %s is not supported. | function, type | 不支持（警告） |

---

## 二、错误码分类规律

### 2.1 按错误类型分类

#### 规律1：errTitle命名规范

**格式**：`<错误大类>_<错误细分>_<具体场景>`

**示例**：
- `Invalid_Argument` → 参数错误大类
- `Invalid_Argument_Null_Pointer` → 参数错误 + 空指针细分
- `Invalid_Argument_API_Call_Sequence` → 参数错误 + API调用顺序细分
- `Resource_Error_Insufficient_Host_Memory` → 资源错误 + 内存不足细分
- `Execution_Error_Stream_Synchronize_Timeout` → 执行错误 + 超时细分

**规律总结**：
```
错误大类（Required）：
  - Invalid_Argument（参数错误）
  - Execution_Error（执行错误）
  - Resource_Error（资源错误）
  - Not_Supported（不支持）
  - Config_Error（配置错误）
  - File_Operation_Error（文件操作错误）
  - Package_Error（包错误）
  - Model_Binding_Errors（模型绑定错误）
  
错误细分（Optional）：
  - Null_Pointer（空指针）
  - API_Call_Sequence（API调用顺序）
  - Stream_Synchronize_Timeout（流同步超时）
  - Insufficient_Host_Memory（主机内存不足）
  - Load_OP_Kernel（加载算子内核）
  - Invalid_Context（无效上下文）
  
具体场景（Optional）：
  - 根据具体业务场景命名
```

---

### 2.2 按错误码编号规律

#### 规律2：编号范围分配

**EE1xxx系列**（通用用户错误）：
- EE1001-EE1020：用户参数错误、执行错误、资源错误
- 用于最常见的用户错误场景

**EE2xxx系列**（配置错误）：
- EE2002：环境变量配置错误
- 用于配置类错误

**EE4xxx系列**（特定功能错误）：
- EE4001-EE4004：模型绑定、Profiling等特定功能
- 用于特定业务场景错误

**WE0xxx系列**（警告错误）：
- WE0001：不支持警告
- 用于非致命错误

**规律总结**：
```
EE1001-EE1020：通用用户错误（高频使用）
EE2001-EE2999：配置错误（环境变量、配置文件）
EE4001-EE4999：特定功能错误（模型、Profiling）
WE0001-WE9999：警告错误（非致命）
```

---

### 2.3 按Arglist规律

#### 规律3：Arglist参数设计

**基本参数**：
- `func`：函数名（必选）
- `param`：参数名（可选）
- `value`：参数值（可选）
- `reason`：失败原因（可选）
- `extend_info`：扩展信息（可选）

**Arglist组合模式**：

| 模式 | Arglist | 适用场景 | 示例 |
|-----|---------|---------|------|
| 模式1 | `func, param` | 空指针检查 | EE1004 |
| 模式2 | `func, value, param, expect` | 参数值+期望值 | EE1003 |
| 模式3 | `func, value, param, reason` | 参数值+原因 | EE1011, EE1012 |
| 模式4 | `func, param, reason` | 参数+原因（无值） | EE1017 |
| 模式5 | `func, reason` | 函数失败+原因 | EE1016, EE1018, EE1019 |
| 模式6 | `reason` | 仅原因 | EE1008, EE1014 |
| 模式7 | `extend_info` | 扩展信息 | EE1001, EE1002 |
| 模式8 | `buf_size` | 内存大小 | EE1013 |
| 模式9 | `id, reason` | ID+原因 | EE1007, EE1009 |
| 模式10 | `func, object` | 函数+对象 | EE1010 |
| 模式11 | `func1, func2, ret_code, reason, extend_info` | 标准函数失败 | EE1020 |

---

### 2.4 按ErrMessage规律

#### 规律4：错误消息模板

**基本模板**：
```
模板1（空指针）："%s failed because %s cannot be a NULL pointer."
模板2（值+期望）："%s failed because value %s for parameter %s is invalid. Expected value: %s."
模板3（值+原因）："%s failed. Value %s for parameter %s is invalid. Reason: %s."
模板4（参数+原因）："%s failed. Parameter %s is invalid. Reason: %s."
模板5（函数+原因）："%s failed. Reason: %s."
模板6（不支持）："The current system or device does not support %s."
模板7（资源失败）："Failed to allocate %s bytes host memory for Runtime."
模板8（标准函数）：%s failed. Reason: Standard function %s failed. [Errno %s] %s. %s"
```

**规律总结**：
- ✅ 以 "Failed to..." 或 "%s failed" 开头
- ✅ 使用完整动词（"failed"，不是 "fail"）
- ✅ 明确指出失败原因
- ✅ 参数占位符对应 Arglist

---

## 三、新增错误码指南

### 3.1 新增错误码的判断流程

#### Step 1：确认是否需要新增

**判断标准**：
```
1. 当前错误码是否覆盖该场景？
   - 覆盖 → 使用现有错误码
   - 不覆盖 → 需要新增
   
2. 是否属于用户错误？
   - 用户错误 → 新增EE系列
   - 内部错误 → 不新增（不上报ERRMSG）
   
3. 是否高频使用？
   - 高频 → 新增专用错误码
   - 低频 → 使用通用错误码（EE1001/EE1016）
```

**示例判断**：
```cpp
// 场景：驱动接口失败导致IPC Event初始化失败
// 判断1：当前错误码是否覆盖？
//   - EE1001（参数无效）→ 不适合（非参数错误）
//   - EE1015（驱动版本）→ 不适合（非版本问题）
//   - EE1016（不支持）→ 不适合（非不支持问题）
//   结论：不覆盖，需要新增

// 判断2：是否属于用户错误？
//   - 用户可感知：IPC Event初始化失败
//   - 用户可处理：联系技术支持
//   结论：用户错误，新增EE系列

// 判断3：是否高频使用？
//   - IPC Event是跨进程通信关键功能
//   - 驱动接口调用是常见场景
//   结论：高频使用，新增专用错误码
```

---

### 3.2 新增错误码的设计流程

#### Step 1：确定错误大类

**错误大类选择**：

| 错误场景 | 推荐大类 | errTitle前缀 |
|---------|---------|-------------|
| 参数检查失败 | Invalid_Argument | Invalid_Argument |
| 功能执行失败 | Execution_Error | Execution_Error |
| 资源分配失败 | Resource_Error | Resource_Error |
| 特性不支持 | Not_Supported | Not_Supported |
| 配置错误 | Config_Error | Config_Error |
| 驱动接口失败 | **Execution_Error（推荐）** | Execution_Error_Driver_Interface |
| 设备内存失败 | **Resource_Error（推荐）** | Resource_Error_Insufficient_Device_Memory |

**示例**：
```json
// 驱动接口失败 → Execution_Error大类
{
  "errClass": "RTS Errors",
  "errTitle": "Execution_Error_Driver_Interface",  // Execution_Error + Driver_Interface细分
  "ErrCode": "EE1021",
  ...
}
```

---

#### Step 2：确定错误细分

**错误细分命名规范**：
```
格式：<具体错误场景>
示例：
  - Null_Pointer（空指针）
  - API_Call_Sequence（API调用顺序）
  - Stream_Synchronize_Timeout（流同步超时）
  - Insufficient_Host_Memory（主机内存不足）
  - Insufficient_Device_Memory（设备内存不足）
  - Driver_Interface（驱动接口）
  - Driver_Feature（驱动特性）
```

**示例**：
```json
// 驱动接口失败细分
{
  "errTitle": "Execution_Error_Driver_Interface",
  // 大类：Execution_Error
  // 细分：Driver_Interface（驱动接口）
  ...
}
```

---

#### Step 3：确定错误码编号

**编号分配原则**：

| 编号范围 | 用途 | 当前使用情况 |
|---------|------|------------|
| EE1001-EE1020 | 通用用户错误 | 已使用20个（满） |
| EE1021-EE1099 | **扩展通用错误（推荐）** | 未使用 |
| EE2001-EE2999 | 配置错误 | EE2002已使用 |
| EE4001-EE4999 | 特定功能错误 | EE4001/EE4002/EE4004已使用 |

**推荐编号**：
```
EE1021 - 驱动接口调用失败（新增）
EE1022 - 驱动特性不支持（可选）
EE1023 - 设备内存分配失败（可选）
EE1024 - ...（预留）
```

---

#### Step 4：设计ErrMessage

**消息模板选择**：

| 场景 | 推荐模板 | 示例 |
|-----|---------|------|
| 函数失败+原因 | `%s failed. Reason: %s.` | EE1016, EE1018 |
| 函数失败+驱动接口+错误码 | `%s failed. Reason: Driver interface %s failed with error code %#x.` | 新增EE1021 |
| 函数失败+特性+原因 | `%s failed. Reason: Driver feature %s is not supported. %s` | 新增EE1022 |
| 资源分配+大小 | `Failed to allocate %s bytes device memory for %s.` | 新增EE1023 |

**示例**：
```json
// 驱动接口失败
{
  "ErrMessage": "%s failed. Reason: Driver interface %s failed with error code %#x.",
  "Arglist": "func, drv_api, drv_ret"
}

// 驱动特性不支持
{
  "ErrMessage": "%s failed. Reason: Driver feature %s is not supported. %s",
  "Arglist": "func, feature, reason"
}

// 设备内存分配失败
{
  "ErrMessage": "Failed to allocate %s bytes device memory for %s.",
  "Arglist": "size, purpose"
}
```

---

#### Step 5：设计Arglist

**参数设计原则**：

| 参数 | 用途 | 必选/可选 |
|-----|------|---------|
| `func` | 函数名（顶层API） | **必选** |
| `drv_api` | 驱动接口名 | 可选（驱动场景） |
| `drv_ret` | 驱动返回码 | 可选（驱动场景） |
| `feature` | 特性名 | 可选（特性场景） |
| `reason` | 失败原因 | 可选 |
| `size` | 内存大小 | 可选（内存场景） |
| `purpose` | 分配用途 | 可选（内存场景） |

**示例**：
```json
// 驱动接口失败
{
  "Arglist": "func, drv_api, drv_ret",
  // func: "rtEventRecord"（顶层API）
  // drv_api: "ReserveMemAddress"（驱动接口名）
  // drv_ret: "0x1234"（驱动错误码）
}

// 设备内存分配失败
{
  "Arglist": "size, purpose",
  // size: "4096"（内存大小）
  // purpose: "ipc event p2p buffer"（分配用途）
}
```

---

#### Step 6：设计suggestion

**suggestion设计原则**：

```json
{
  "suggestion": {
    "Possible Cause": "可能原因（用户可理解）",
    "Solution": "解决方案（用户可操作）"
  }
}
```

**示例**：
```json
// 驱动接口失败
{
  "suggestion": {
    "Possible Cause": "1. Driver interface call failed. 2. Driver version is insufficient.",
    "Solution": "1. Check the driver log for details. 2. Upgrade driver software version. 3. Contact technical support."
  }
}

// 驱动特性不支持
{
  "suggestion": {
    "Possible Cause": "The current driver version does not support this feature.",
    "Solution": "Upgrade the driver software version to support this feature."
  }
}

// 设备内存分配失败
{
  "suggestion": {
    "Possible Cause": "Allocation failed due to insufficient device memory.",
    "Solution": "Stop unnecessary processes and ensure that the required device memory is available."
  }
}
```

---

### 3.3 新增错误码完整示例

#### 示例1：EE1021（驱动接口调用失败）

```json
{
  "errClass": "RTS Errors",
  "errTitle": "Execution_Error_Driver_Interface_Call_Failed",
  "ErrCode": "EE1021",
  "ErrMessage": "%s failed. Reason: Driver interface %s failed with error code %#x.",
  "Arglist": "func, drv_api, drv_ret",
  "suggestion": {
    "Possible Cause": "1. Driver interface call failed. 2. Driver version is insufficient. 3. Device status is abnormal.",
    "Solution": "1. Check the driver log for details. 2. Upgrade driver software version. 3. Contact technical support at https://www.hiascend.com/support."
  }
}
```

**使用示例**：
```cpp
rtError_t IpcOpenEventHandle() {
    rtError_t error = NpuDriver::ReserveMemAddress(...);
    if (error != RT_ERROR_NONE) {
        REPORT_INPUT_ERROR("EE1021", 
            "%s failed. Reason: Driver interface %s failed with error code %#x.",
            "rtEventRecord", "ReserveMemAddress", static_cast<uint32_t>(error));
        return RT_ERROR_DRV_INTERNAL;
    }
}
```

---

#### 示例2：EE1022（驱动特性不支持）

```json
{
  "errClass": "RTS Errors",
  "errTitle": "Not_Supported_Driver_Feature",
  "ErrCode": "EE1022",
  "ErrMessage": "%s failed. Reason: Driver feature %s is not supported. %s",
  "Arglist": "func, feature, reason",
  "suggestion": {
    "Possible Cause": "The current driver version does not support this feature.",
    "Solution": "Upgrade the driver software version to support this feature."
  }
}
```

**使用示例**：
```cpp
if (!Device::FeatureIsSupport(FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
    REPORT_INPUT_ERROR("EE1022", 
        "%s failed. Reason: Driver feature %s is not supported. %s",
        "rtEventRecord", "VMM normal granularity", "Driver version is too old.");
    return RT_ERROR_NOT_SUPPORT;
}
```

---

#### 示例3：EE1023（设备内存分配失败）

```json
{
  "errClass": "RTS Errors",
  "errTitle": "Resource_Error_Insufficient_Device_Memory",
  "ErrCode": "EE1023",
  "ErrMessage": "Failed to allocate %s bytes device memory for %s.",
  "Arglist": "size, purpose",
  "suggestion": {
    "Possible Cause": "Allocation failed due to insufficient device memory.",
    "Solution": "Stop unnecessary processes and ensure that the required device memory is available."
  }
}
```

**使用示例**：
```cpp
rtError_t error = NpuDriver::MallocPhysical(&deviceMemPa, p2pSize, prop, 0);
if (error != RT_ERROR_NONE) {
    REPORT_INPUT_ERROR("EE1023", 
        "Failed to allocate %s bytes device memory for %s.",
        std::to_string(p2pSize).c_str(), "ipc event p2p buffer");
    return RT_ERROR_DRV_MEMORY;
}
```

---

## 四、新增错误码验收清单

### 4.1 错误码设计验收

- [ ] **errClass**：RTS Errors（Runtime错误）
- [ ] **errTitle**：遵循命名规范（`<大类>_<细分>_<场景>`）
- [ ] **ErrCode**：遵循编号规律（EE1xxx/EE2xxx/EE4xxx）
- [ ] **ErrMessage**：遵循消息模板（"Failed to..."或"%s failed"）
- [ ] **Arglist**：参数匹配 ErrMessage 占位符
- [ ] **suggestion**：包含 Possible Cause 和 Solution

---

### 4.2 错误码使用验收

- [ ] 用户错误场景（用户可感知、可处理）
- [ ] 当前错误码不覆盖
- [ ] 高频使用或关键功能
- [ ] Arglist参数来源正确（用户参数）
- [ ] 第一现场（上层未拦截）
- [ ] 使用 `_MSG_OUTER` 宏上报ERRMSG

---

## 五、新增错误码最佳实践

### 5.1 不要新增过多错误码

**原则**：
- 高频使用场景 → 新增专用错误码
- 低频使用场景 → 使用通用错误码（EE1001/EE1016）

**示例**：
```cpp
// 高频：驱动接口失败（IPC Event、Memory等） → 新增EE1021
REPORT_INPUT_ERROR("EE1021", ...);

// 低频：某罕见参数错误 → 使用通用EE1001
REPORT_INPUT_ERROR("EE1001", "The argument is invalid. Reason: %s.", reason);
```

---

### 5.2 错误码命名要清晰

**原则**：
- errTitle要清晰描述错误场景
- 用户一看就知道是什么错误

**示例**：
```json
// 清晰命名 ✅
{
  "errTitle": "Execution_Error_Driver_Interface_Call_Failed",
  // 用户一看就知道：驱动接口调用失败
}

// 不清晰命名 ❌
{
  "errTitle": "Execution_Error",
  // 太泛泛，用户不知道具体什么失败
}
```

---

### 5.3 ErrMessage要完整

**原则**：
- 包含所有关键信息（函数名、接口名、错误码）
- 用户可以根据消息定位问题

**示例**：
```json
// 完整消息 ✅
{
  "ErrMessage": "%s failed. Reason: Driver interface %s failed with error code %#x.",
  // 包含：函数名、驱动接口名、错误码
}

// 不完整消息 ❌
{
  "ErrMessage": "%s failed. Reason: %s.",
  // 缺少驱动接口名、错误码，用户无法定位问题
}
```

---

### 5.4 suggestion要可操作

**原则**：
- Solution要包含具体操作步骤
- 用户可以按照Solution解决问题

**示例**：
```json
// 可操作Solution ✅
{
  "Solution": "1. Check the driver log for details. 2. Upgrade driver software version. 3. Contact technical support."
}

// 不可操作Solution ❌
{
  "Solution": "N/A"
}
```

---

## 六、新增错误码常见误区

### 误区1：过度细分错误码

**错误示例**：
```json
// 过度细分 ❌
{
  "ErrCode": "EE1021",
  "errTitle": "Execution_Error_Driver_Interface_ReserveMemAddress_Failed"
}

{
  "ErrCode": "EE1022",
  "errTitle": "Execution_Error_Driver_Interface_MallocPhysical_Failed"
}

{
  "ErrCode": "EE1023",
  "errTitle": "Execution_Error_Driver_Interface_MapMem_Failed"
}
```

**问题**：
- 错误码过多（每个驱动接口都新增）
- 维护成本高

**正确做法**：
```json
// 合理细分 ✅
{
  "ErrCode": "EE1021",
  "errTitle": "Execution_Error_Driver_Interface_Call_Failed",
  "ErrMessage": "%s failed. Reason: Driver interface %s failed with error code %#x.",
  // drv_api参数可以传入具体接口名（ReserveMemAddress/MallocPhysical/MapMem）
}
```

---

### 误区2：Arglist参数过多

**错误示例**：
```json
// 参数过多 ❌
{
  "Arglist": "func, drv_api, drv_ret, drv_version, drv_status, device_id, stream_id, extend_info1, extend_info2",
  "ErrMessage": "%s failed. Driver %s with version %s returned %#x. Device %s status %s. Stream %s. %s %s."
}
```

**问题**：
- 参数过多，消息冗长
- 用户难以理解

**正确做法**：
```json
// 参数适中 ✅
{
  "Arglist": "func, drv_api, drv_ret",
  "ErrMessage": "%s failed. Reason: Driver interface %s failed with error code %#x."
}
```

---

### 误区3：内部错误新增错误码

**错误示例**：
```cpp
// 内部错误不应新增错误码 ❌
int32_t streamId = stm->Id_();
if (streamId < 0) {
    REPORT_INPUT_ERROR("EE1024", 
        "Internal streamId check failed. streamId=%d.", streamId);
}
```

**问题**：
- streamId是内部参数（非用户传入）
- 内部错误不应上报ERRMSG
- 不应新增错误码

**正确做法**：
```cpp
// 内部错误仅日志不上报 ✅
int32_t streamId = stm->Id_();
if (streamId < 0) {
    RT_LOG_ERROR("Invalid streamId. This should not happen.");
    // 仅日志不上报，不新增错误码
}
```

---

## 七、新增错误码流程总结

### 新增流程

```
1. 判断是否需要新增
   ├─ 当前错误码不覆盖？
   ├─ 属于用户错误？
   └─ 高频使用？
   
2. 设计错误码
   ├─ 确定错误大类（Invalid_Argument/Execution_Error/...）
   ├─ 确定错误细分（Null_Pointer/Driver_Interface/...）
   ├─ 确定编号（EE1021/EE1022/...）
   ├─ 设计ErrMessage（遵循模板）
   ├─ 设计Arglist（匹配占位符）
   └─ 设计suggestion（可操作）
   
3. 实施修改
   ├─ 添加到error_code.json
   ├─ 修改ErrorCode枚举（rt_log.h）
   ├─ 实施代码整改（使用新错误码）
   └─ 测试验证
   
4. 验收
   ├─ 错误码设计验收
   └─ 错误码使用验收
```

---

## 八、参考资料

- `D:\runtime\src\dfx\error_manager\error_code.json` - 错误码定义文件
- `D:\runtime\src\runtime\core\inc\common\rt_log.h` - ErrorCode枚举定义
- `D:\runtime\.claude\skills\runtime-errmsg-rectification\SKILL.md` - 整改规范
- `D:\runtime\用户错误码vs内部错误码判断框架.md` - 错误类型判断框架
- `D:\runtime\需要新增错误码的场景分析.md` - 新增场景分析