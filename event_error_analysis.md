# Event.cc 错误信息整改分析

## 整改规范（runtime-errmsg-rectification）

### 核心原则
1. **用户错误指导自闭环**：使用 EE1001-EE1020，通过 REPORT_INPUT_ERROR 上报
2. **内部错误精确定位**：使用 EE9000-EE9999，通过 REPORT_INNER_ERROR 上报或仅日志
3. **不修改业务逻辑**：保持返回值和函数逻辑不变

### 错误分类标准
- **用户错误**：参数非法、空指针、API调用序列错误、资源不足、系统不支持等
- **内部错误**：驱动失败、内部逻辑错误、网络异常、创建资源失败等
- **防御性编程**：理论上不应出现，仅打印日志不上报

### Runtime 错误码速查表
- **EE1001**：参数非法（兜底）
- **EE1003**：参数非法+期望值
- **EE1004**：空指针
- **EE1013**：内存分配失败
- **EE1018**：API调用序列错误
- **EE1020**：标准函数失败

## 错误处理点分析（25处）

### 第1处 - Line 314: ERROR_RETURN (context abort)
```cpp
ERROR_RETURN(errorAbort, "context is abort, status=%#x.", static_cast<uint32_t>(errorAbort));
```
**分析**：
- 位置：AllocEventIdResource 函数
- 场景：Context 状态异常（abort）
- 错误性质：**内部错误** - Context 内部状态异常，由 Runtime 内部管理
- 整改方案：保持内部错误，使用 RT_LOG_INNER_MSG，不上报结构化错误（非第一现场）

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第2处 - Line 367: ERROR_RETURN (Event id alloc error)
```cpp
ERROR_RETURN(error, "Event id alloc error, device_id=%u, tsId=%u, retCode=%#x!", deviceId, tsId, error);
```
**分析**：
- 位置：GenEventId 函数
- 场景：Event ID 分配失败（驱动接口）
- 错误性质：**内部错误** - 驱动接口调用失败
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第3处 - Line 386: ERROR_RETURN (Realloc event id failed)
```cpp
ERROR_RETURN(error, "Realloc event id failed, eventId=%d, deviceId=%u, retCode=%d.",
    eventId_, device_->Id_(), error);
```
**分析**：
- 位置：ReAllocId 函数
- 场景：重新分配 Event ID 失败
- 错误性质：**内部错误** - 驱动资源重新分配失败
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第4处 - Line 422: COND_RETURN_ERROR_MSG_INNER (task alloc fail)
```cpp
COND_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
                            "Failed to alloc task when event record, stream_id=%d.", stm->Id_());
```
**分析**：
- 位置：Record 函数
- 场景：任务分配失败
- 错误性质：**内部错误** - Runtime 内部任务分配失败
- 整改方案：保持内部错误，使用 RT_LOG_INNER_MSG

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第5处 - Line 428: ERROR_GOTO_MSG_INNER (Event id alloc error)
```cpp
ERROR_GOTO_MSG_INNER(error, TASK_RECYCLE, "Event id alloc error, deviceId=%u, tsId=%u, retCode=%#x!",
                     device_->Id_(), device_->DevGetTsId(), error);
```
**分析**：
- 位置：Record 函数
- 场景：Event ID 分配失败（驱动）
- 错误性质：**内部错误** - 驱动接口失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第6处 - Line 441: ERROR_GOTO_MSG_INNER (Failed to init record task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to init record task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：Record 函数
- 场景：初始化 record task 失败
- 错误性质：**内部错误** - Runtime 内部初始化失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第7处 - Line 445: ERROR_GOTO_MSG_INNER (Get timeline buffer failed)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Get timeline buffer failed, retCode=%#x.",
    static_cast<uint32_t>(error));
```
**分析**：
- 位置：Record 函数
- 场景：获取 timeline buffer 失败
- 错误性质：**内部错误** - Runtime 内部操作失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第8处 - Line 453: ERROR_GOTO_MSG_INNER (Failed to submit record task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit record task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：Record 函数
- 场景：提交 record task 失败
- 错误性质：**内部错误** - Runtime 内部提交失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第9处 - Line 529: RT_LOG_OUTER_MSG (wait before record) ⭐ 用户错误
```cpp
RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "The wait event cannot be submitted before the record event. device_id=%u, "
    "stream_id=%d, flag=%" PRIu64 ", model=%s.",
    recDevId, stm->Id_(), eventFlag_, stm->GetModelNum() != 0 ? "yes" : "no");
```
**分析**：
- 位置：Wait 函数
- 场景：wait event 在 record event 之前提交
- 错误性质：**用户错误** - API调用序列错误（用户调用顺序错误）
- 整改方案：
  - **错误码**：EE1018（API调用序列错误）
  - **上报方式**：使用 RT_LOG_OUTER_MSG_WITH_FUNC
  - **整改代码**：
```cpp
RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, 
    "The wait event cannot be submitted before the record event.");
```

**整改判定**：✅ 需整改（用户错误，需要上报结构化错误）

---

### 第10处 - Line 545: COND_PROC_RETURN_ERROR_MSG_INNER (task alloc fail)
```cpp
COND_PROC_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
                                 EventIdCountSub(eventId), "task alloc fail err:%#x",
                                 static_cast<uint32_t>(errorReason));
```
**分析**：
- 位置：Wait 函数
- 场景：任务分配失败
- 错误性质：**内部错误** - Runtime 内部任务分配失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第11处 - Line 554: ERROR_GOTO_MSG_INNER (Failed to submit wait task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit wait task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：Wait 函数
- 场景：提交 wait task 失败
- 错误性质：**内部错误** - Runtime 内部提交失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第12处 - Line 584: COND_PROC_RETURN_ERROR_MSG_INNER (task alloc fail)
```cpp
COND_PROC_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
                                 EventIdCountSub(eventId),
                                 "task alloc fail err:%#x", static_cast<uint32_t>(errorReason));
```
**分析**：
- 位置：Reset 函数
- 场景：任务分配失败
- 错误性质：**内部错误** - Runtime 内部任务分配失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第13处 - Line 592: ERROR_GOTO_MSG_INNER (Failed to submit reset task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit reset task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：Reset 函数
- 场景：提交 reset task 失败
- 错误性质：**内部错误** - Runtime 内部提交失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第14处 - Line 625: COND_RETURN_ERROR (stream abort)
```cpp
COND_RETURN_ERROR((stm->GetFailureMode() == ABORT_ON_FAILURE), stm->GetError(),
                  "device_id=%u, the stream_id=%d is ABORT", device_->Id_(), stm->Id_());
```
**分析**：
- 位置：GetFailureStatus 函数
- 场景：Stream 处于 ABORT 状态
- 错误性质：**内部错误** - Stream 内部状态异常
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第15处 - Line 661: ERROR_RETURN (context abort)
```cpp
ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<int32_t>(error));
```
**分析**：
- 位置：ReclaimTask 函数
- 场景：Context 状态异常
- 错误性质：**内部错误** - Context 内部状态异常
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第16处 - Line 686: COND_RETURN_ERROR_MSG_INNER (Query stream failed)
```cpp
COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) || (stm == nullptr)), error,
                            "Query stream failed, device_id=%u, stream_id=%u, retCode=%#x.",
                            device_->Id_(), streamId, static_cast<uint32_t>(error));
```
**分析**：
- 位置：QueryEventTask 函数
- 场景：查询 stream 失败
- 错误性质：**内部错误** - Runtime 内部查询失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第17处 - Line 690: ERROR_RETURN (context abort)
```cpp
ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<int32_t>(error));
```
**分析**：
- 位置：QueryEventTask 函数
- 场景：Context 状态异常
- 错误性质：**内部错误** - Context 内部状态异常
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第18处 - Line 710: ERROR_RETURN (Query wait status failed)
```cpp
ERROR_RETURN(error, "Query wait status failed.");
```
**分析**：
- 位置：QueryEventTask 函数
- 场景：查询 wait status 失败
- 错误性质：**内部错误** - Runtime 内部查询失败
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第19处 - Line 733: COND_RETURN_ERROR_MSG_INNER (Query stream failed)
```cpp
COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) || (stm == nullptr)), error,
                            "Query stream failed, stream_id=%d, retCode=%#x.",
                            streamId, static_cast<uint32_t>(error));
```
**分析**：
- 位置：WaitTask 函数
- 场景：查询 stream 失败
- 错误性质：**内部错误** - Runtime 内部查询失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第20处 - Line 761: COND_RETURN_NORMAL (Query stream fail)
```cpp
COND_RETURN_NORMAL(((error != RT_ERROR_NONE) || (stm == nullptr)), "Query stream fail, stream_id=%d, retCode=%#x.",
                   latestRecordInfo.streamId, static_cast<uint32_t>(error));
```
**分析**：
- 位置：UpdateTimeline 函数
- 场景：查询 stream 失败（正常返回，不报错）
- 错误性质：**防御性编程** - 非错误场景，正常返回
- 整改方案：保持原有逻辑，不需要整改

**整改判定**：❌ 不整改（防御性编程，非错误）

---

### 第21处 - Line 843: COND_RETURN_ERROR_MSG_INNER (task alloc fail)
```cpp
COND_RETURN_ERROR_MSG_INNER((tsk == nullptr), errorReason,
                            "task alloc fail err:%#x", static_cast<uint32_t>(errorReason));
```
**分析**：
- 位置：RecordForNotify 函数
- 场景：任务分配失败
- 错误性质：**内部错误** - Runtime 内部任务分配失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第22处 - Line 847: ERROR_GOTO_MSG_INNER (Failed to init record task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to init record task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：RecordForNotify 函数
- 场景：初始化 record task 失败
- 错误性质：**内部错误** - Runtime 内部初始化失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第23处 - Line 852: ERROR_GOTO_MSG_INNER (Failed to submit record task)
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit record task, retCode=%#x.",
                     static_cast<uint32_t>(error));
```
**分析**：
- 位置：RecordForNotify 函数
- 场景：提交 record task 失败
- 错误性质：**内部错误** - Runtime 内部提交失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第24处 - Line 912: COND_RETURN_ERROR_MSG_INNER (Notifier create failed)
```cpp
COND_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error,
                            "Notifier create failed, stream_id=%d, task_id=%u, retCode=%#x",
                            streamId, taskId, static_cast<uint32_t>(error));
```
**分析**：
- 位置：Synchronize 函数
- 场景：Notifier 创建失败
- 错误性质：**内部错误** - Runtime 内部创建失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

### 第25处 - Line 965: ERROR_RETURN (context abort)
```cpp
ERROR_RETURN(error, "context is abort, status=%#x.", static_cast<int32_t>(error));
```
**分析**：
- 位置：Query 函数
- 场景：Context 状态异常
- 错误性质：**内部错误** - Context 内部状态异常
- 整改方案：保持内部错误日志

**整改判定**：❌ 不整改（内部错误，已有日志）

---

### 第26处 - Line 1016: COND_RETURN_ERROR_MSG_INNER (Query wait status failed)
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query wait status failed, "
"device_id=%u, retCode=%#x.", device_->Id_(), static_cast<uint32_t>(error));
```
**分析**：
- 位置：QueryEventWaitStatus 函数
- 场景：查询 wait status 失败
- 错误性质：**内部错误** - Runtime 内部查询失败
- 整改方案：保持内部错误，已使用 INNER 宏

**整改判定**：❌ 不整改（内部错误，已使用 INNER 宏）

---

## 整改总结

### 需整改位置：1处

**Line 529 - Wait函数中的API调用序列错误**

- **当前代码**：
```cpp
RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "The wait event cannot be submitted before the record event. device_id=%u, "
    "stream_id=%d, flag=%" PRIu64 ", model=%s.",
    recDevId, stm->Id_(), eventFlag_, stm->GetModelNum() != 0 ? "yes" : "no");
```

- **整改后代码**：
```cpp
RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, 
    "The wait event cannot be submitted before the record event.");
```

### 整改原则说明

1. **内部错误已正确处理**：大部分错误使用 `ERROR_RETURN`、`ERROR_GOTO_MSG_INNER`、`COND_RETURN_ERROR_MSG_INNER` 等宏，这些都是内部错误，仅打印日志不上报结构化错误，符合规范。

2. **用户错误需要上报**：Line 529 是用户错误（API调用序列错误），需要使用 `RT_LOG_OUTER_MSG_WITH_FUNC` 上报结构化错误，使用错误码 EE1018。

3. **防御性编程不整改**：Line 761 是防御性编程场景，正常返回不报错，不需要整改。

4. **宏使用正确性**：所有 INNER 类型的宏使用正确，不需要替换。

### 统计数据

- **总错误处理点**：26处
- **需整改位置**：1处（Line 529）
- **内部错误**：24处（已正确处理）
- **用户错误**：1处（需整改）
- **防御性编程**：1处（不整改）

### 整改类型分布

| 类型 | 数量 | 占比 | 整改状态 |
|------|------|------|---------|
| 内部错误（仅日志） | 24 | 92.3% | ✅ 已正确 |
| 用户错误（需上报） | 1 | 3.8% | ❌ 需整改 |
| 防御性编程 | 1 | 3.8% | ✅ 不需整改 |

## 整改实施

### 整改代码修改

**文件**：D:\runtime\src\runtime\core\src\event\event.cc
**行号**：Line 529-533
**整改类型**：用户错误 → API调用序列错误（EE1018）

**修改前**：
```cpp
RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "The wait event cannot be submitted before the record event. device_id=%u, "
    "stream_id=%d, flag=%" PRIu64 ", model=%s.",
    recDevId, stm->Id_(), eventFlag_, stm->GetModelNum() != 0 ? "yes" : "no");
EventIdCountSub(eventId);
return RT_ERROR_INVALID_VALUE;
```

**修改后**：
```cpp
RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, 
    "The wait event cannot be submitted before the record event.");
EventIdCountSub(eventId);
return RT_ERROR_INVALID_VALUE;
```

## 整改验证

### 验证要点
1. ✅ 错误码选择正确：EE1018（API调用序列错误）
2. ✅ 上报方式正确：RT_LOG_OUTER_MSG_WITH_FUNC
3. ✅ 返回值保持不变：RT_ERROR_INVALID_VALUE
4. ✅ 业务逻辑不变：EventIdCountSub(eventId) 仍然执行
5. ✅ 错误信息清晰：用户可自闭环（需要先调用 record event）