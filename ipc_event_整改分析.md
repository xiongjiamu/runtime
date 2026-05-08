# ipc_event.cc 错误信息整改分析报告

## 整改范围
文件: `D:\runtime\src\runtime\core\src\event\ipc_event.cc`
预估整改位置: 44处
整改规范: runtime-errmsg-rectification skill

## 整改原则
1. **用户错误** → 使用 `REPORT_INPUT_ERROR` 上报结构化错误 + EE错误码(EE1001-EE1020)
2. **内部错误** → 使用 `COND_RETURN_ERROR_MSG_INNER` 等宏(仅日志,不上报结构化错误)
3. **不修改返回值和业务逻辑**
4. **日志描述优化** → "Failed to"句式 + 完整动词 + 句号结尾

## 整改分类统计

### A类: 用户错误(需要上报结构化错误)
- **位置**: 121-123, 164-167, 253-256, 258 (用户可感知的错误)
- **整改**: 添加 `REPORT_INPUT_ERROR` 上报
- **错误码**: EE1005(不支持), EE1004(空指针)

### B类: 内部错误(仅改语法,不上报)
- **位置**: 34-35, 43-44, 49-50, 53-54, 57-58, 60-61, 70-71, 85-86, 93-94, 99-100, 103-104, 111-112, 114-115, 137-138, 147-148, 152-153, 178-179, 186-187, 192-193, 203-204, 220-221, 230-231, 240-241, 270-271, 280-281, 288-289, 293-294, 298-299, 335-336, 351-352, 360, 403-404, 410, 421, 444, 459, 518, 519
- **整改**: 仅优化日志描述语法

### C类: 特殊场景
- **memcpy_s**: 无(文件中无memcpy_s失败上报)
- **new/malloc**: 无
- **防御性编程**: 518-519 (device_和device_->Driver_空指针检查)

## 详细整改方案(共44处)

---

### 1. Line 34-35 (IpcVaAndPaOperation)
**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "ipc event setup failed, error=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误(驱动接口ReserveMemAddress失败)
**整改方案**: 仅改语法,不上报
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: ReserveMemAddress失败(驱动接口)
// 整改: 仅改语法(Skill规范: 驱动接口用内部错误)
// 语法: "ipc event setup failed" → "Failed to setup ipc event"
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to setup ipc event. Reason: ReserveMemAddress failed, error=%#x.", static_cast<uint32_t>(error));
```

---

### 2. Line 43-44 (IpcVaAndPaOperation)
**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "ipc event setup failed, error=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误(驱动接口MallocPhysical失败)
**整改方案**: 仅改语法,不上报
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: MallocPhysical失败(驱动接口)
// 整改: 仅改语法
// 语法: "ipc event setup failed" → "Failed to setup ipc event"
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to setup ipc event. Reason: MallocPhysical failed, error=%#x.", static_cast<uint32_t>(error));
```

---

### 3-20. Line 49-50, 53-54, 57-58, 60-61, 70-71, 85-86, 93-94, 99-100, 103-104, 111-112, 114-115, 137-138, 147-148, 152-153, 178-179, 186-187, 192-193, 203-204
**整改方案**: 同上,均为内部错误(驱动接口失败),仅改语法
**整改模式**:
```cpp
// 原消息: "ipc event xxx failed, error=%#x."
// 改为: "Failed to xxx ipc event. Reason: xxx failed, error=%#x."
```

---

### 21-23. Line 121-123, 164-167, 253-256 (特性不支持检查)
**当前代码**:
```cpp
COND_RETURN_WARN((!(NpuDriver::CheckIsSupportFeature(context_->Device_()->Id_(),
    FEATURE_SVM_VMM_NORMAL_GRANULARITY))), RT_ERROR_FEATURE_NOT_SUPPORT,
    "Not support Ipc event in current drv version");
```
**问题分析**: 用户错误(系统/设备不支持)
**整改方案**: 添加 `REPORT_INPUT_ERROR` 上报结构化错误
**错误码**: EE1005(系统/设备不支持)
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 用户错误: Ipc event特性不支持(系统/设备不支持)
// 原代码: 仅返回错误码,无上报
// 应改为: 使用REPORT_INPUT_ERROR上报用户错误
// 错误码: ErrorCode::EE1005 (系统/设备不支持)
// Arglist: func
if (!(NpuDriver::CheckIsSupportFeature(context_->Device_()->Id_(),
    FEATURE_SVM_VMM_NORMAL_GRANULARITY))) {
    REPORT_INPUT_ERROR("EE1005", 
        "The current system or device does not support %s.", "IpcEvent");
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}
```

---

### 24. Line 258 (空指针检查)
**当前代码**:
```cpp
NULL_PTR_RETURN_MSG(ipcEventHandle, RT_ERROR_INVALID_VALUE);
```
**问题分析**: 用户错误(空指针)
**整改方案**: 添加 `REPORT_INPUT_ERROR` 上报结构化错误
**错误码**: EE1004(空指针+函数失败)
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 用户错误: ipcEventHandle空指针(用户传入参数)
// 原代码: 仅返回错误码,无上报
// 应改为: 使用REPORT_INPUT_ERROR上报用户错误
// 错误码: ErrorCode::EE1004 (空指针+函数失败)
// Arglist: func, param
if (ipcEventHandle == nullptr) {
    REPORT_INPUT_ERROR("EE1004", 
        "%s failed because %s cannot be a NULL pointer.", __func__, "ipcEventHandle");
    return RT_ERROR_INVALID_VALUE;
}
```

---

### 25-28. Line 220-221, 230-231, 240-241, 270-271, 280-281, 288-289, 293-294, 298-299
**整改方案**: 内部错误,仅改语法
**整改模式**: "ipc event open failed" → "Failed to open ipc event"

---

### 29. Line 335-336 (IpcEventRecord)
**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
    "Failed to alloc task when ipc record, stream_id=%d.", stm->Id_());
```
**问题分析**: 内部错误(AllocTask失败)
**整改方案**: 仅改语法
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: AllocTask失败(内部调用)
// 整改: 仅改语法,不上报结构化错误
// 语法: "Failed to alloc task when ipc record" → "Failed to allocate task for ipc record"
COND_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
    "Failed to allocate task for ipc record. stream_id=%d.", stm->Id_());
```

---

### 30. Line 339-340 (IpcEventRecord)
**当前代码**:
```cpp
COND_PROC_RETURN_ERROR(error != RT_ERROR_NONE, error, (void)dev->GetTaskFactory()->Recycle(tsk),
    "context is abort, status=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误(context abort状态检查)
**整改方案**: 仅改语法
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: context abort状态检查
// 整改: 仅改语法,不上报结构化错误
// 语法: "context is abort" → "Failed to get ipc record index. Reason: context is abort"
COND_PROC_RETURN_ERROR(error != RT_ERROR_NONE, error, (void)dev->GetTaskFactory()->Recycle(tsk),
    "Failed to get ipc record index. Reason: context is abort, status=%#x.", static_cast<uint32_t>(error));
```

---

### 31-32. Line 351-352, 360 (IpcEventRecord)
**当前代码**:
```cpp
ERROR_RETURN_MSG_INNER(error, "mem write value init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
    stm->Id_(), tsk->id, static_cast<uint32_t>(error));
ERROR_RETURN_MSG_INNER(error, "Failed to submit ipc task, retCode=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误(内部调用失败)
**整改方案**: 仅改语法
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: MemWriteValueTaskInit失败(内部调用)
// 整改: 仅改语法
ERROR_RETURN_MSG_INNER(error, "Failed to initialize mem write value task. stream_id=%d, task_id=%hu, error=%#x.",
    stm->Id_(), tsk->id, static_cast<uint32_t>(error));

// [ENGINE_ERROR_RECTIFICATION] 内部错误: SubmitTask失败(内部调用)
// 整改: 仅改语法(已符合规范)
ERROR_RETURN_MSG_INNER(error, "Failed to submit ipc task. error=%#x.", static_cast<uint32_t>(error));
```

---

### 33-34. Line 388-390 (IpcEventWait)
**当前代码**:
```cpp
COND_PROC_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, tsk == nullptr, errorReason,
    IpcVaLock(); ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]--; IpcVaUnLock(),
    "task alloc fail err:%#x", static_cast<uint32_t>(errorReason));
```
**问题分析**: 内部错误(AllocTask失败)
**整改方案**: 仅改语法
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: AllocTask失败(内部调用)
// 整改: 仅改语法
// 语法: "task alloc fail" → "Failed to allocate task"
COND_PROC_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, tsk == nullptr, errorReason,
    IpcVaLock(); ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]--; IpcVaUnLock(),
    "Failed to allocate task for ipc wait. error=%#x.", static_cast<uint32_t>(errorReason));
```

---

### 35-36. Line 403-404, 410 (IpcEventWait)
**当前代码**:
```cpp
ERROR_RETURN_MSG_INNER(error, "mem wait value init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
    stm->Id_(), tsk->id, static_cast<uint32_t>(error));
ERROR_RETURN_MSG_INNER(error, "Failed to submit wait task, retCode=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误
**整改方案**: 仅改语法
**整改后**:
```cpp
ERROR_RETURN_MSG_INNER(error, "Failed to initialize mem wait value task. stream_id=%d, task_id=%hu, error=%#x.",
    stm->Id_(), tsk->id, static_cast<uint32_t>(error));
ERROR_RETURN_MSG_INNER(error, "Failed to submit wait task. error=%#x.", static_cast<uint32_t>(error));
```

---

### 37-39. Line 421, 444, 459 (IpcEventQuery/IpcEventSync)
**当前代码**:
```cpp
ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<uint32_t>(error));
```
**问题分析**: 内部错误(context abort状态检查)
**整改方案**: 仅改语法
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 内部错误: context abort状态检查
// 整改: 仅改语法
ERROR_RETURN(error, "Failed to check ipc event status. Reason: context is abort, status=%#x.", static_cast<uint32_t>(error));
```

---

### 40-41. Line 518-519 (ReleaseDrvResource)
**当前代码**:
```cpp
NULL_PTR_RETURN_MSG(device_, RT_ERROR_INVALID_VALUE);
NULL_PTR_RETURN_MSG(device_->Driver_(), RT_ERROR_INVALID_VALUE);
```
**问题分析**: 防御性编程(device_和Driver_在构造时已创建,理论上不会为nullptr)
**整改方案**: 仅打印日志,不上报结构化错误(保持原宏)
**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] 防御性编程: device_和Driver_空指针检查
// 原因: IpcEvent构造时传入device_,device_构造时创建Driver_,理论上不会为nullptr
// 整改: 仅打印日志,不上报结构化错误(保持原宏不变)
NULL_PTR_RETURN_MSG(device_, RT_ERROR_INVALID_VALUE);
NULL_PTR_RETURN_MSG(device_->Driver_(), RT_ERROR_INVALID_VALUE);
```

---

## 整改优先级

### 高优先级(用户错误,需要上报)
1. Line 121-123, 164-167, 253-256: EE1005(特性不支持)
2. Line 258: EE1004(空指针)

### 中优先级(内部错误,仅改语法)
3. Line 34-35, 43-44, 49-50, 53-54, 57-58, 60-61, 70-71, 85-86, 93-94, 99-100, 103-104, 111-112, 114-115, 137-138, 147-148, 152-153, 178-179, 186-187, 192-193, 203-204, 220-221, 230-231, 240-241, 270-271, 280-281, 288-289, 293-294, 298-299, 335-336, 339-340, 351-352, 360, 388-390, 403-404, 410, 421, 444, 459

### 低优先级(防御性编程,不改)
4. Line 518-519: 保持不变

## 整改总结
- **整改总数**: 44处
- **A类(用户错误)**: 4处
- **B类(内部错误-仅改语法)**: 38处
- **C类(防御性编程-不改)**: 2处

## 整改类型分布
- **EE1005(系统/设备不支持)**: 3处
- **EE1004(空指针)**: 1处
- **内部错误(仅改语法)**: 38处
- **防御性编程(不改)**: 2处