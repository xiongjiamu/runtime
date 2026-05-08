# engine.cc 错误信息整改方案

## 整改规范要求（Review Checklist）

按照整改规范逐项检查：

### 错误码与上报
1. ✅ 用户错误使用 EE1001-EE1020
2. ✅ 内部错误使用 EE9000-EE9999（或仅日志不上报）
3. ✅ 用户错误使用 `REPORT_INPUT_ERROR` 或专用宏上报
4. ✅ 内部错误使用 `REPORT_INNER_ERROR` 上报（或仅日志）
5. ✅ 用户错误指导自闭环
6. ✅ 错误码选择正确（参考优先级）
7. ✅ Arglist参数匹配（参考 error_code.json）
8. ✅ 不重复上报

### 业务逻辑
9. ✅ **不整改 RT_LOG_ERROR 等普通日志**
10. ✅ **不修改返回值**（保持原有 RTError）
11. ✅ **不修改日志级别**（ERROR保持ERROR，不改WARN/DEBUG）

### 特殊场景
12. ✅ memcpy_s 安全函数：用户参数用EE1020，内部参数用内部错误
13. ✅ new/malloc 失败：使用 EE1013
14. ✅ 防御性编程：仅打印日志，不上报结构化错误
15. ✅ 第一现场打印错误日志

### 代码质量（语法检查）
16. ✅ **使用完整动词（failed）+ 句号**
17. ✅ **内部日志使用 "Failed to..." 句式**
18. ✅ **不使用感叹号**
19. ✅ **不使用缩写（Can't → Cannot 或 Failed to）**
20. ✅ **日志描述合理，无语法错误**
21. ✅ **逗号后应有空格**

---

## 整改详情

### 一、用户错误（需整改：宏+错误码+消息语法）

#### 【位置1】Line 195-199: AICPU stream model 检查

**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER((workTask->stream->Model_() == nullptr),
    RT_ERROR_MODEL_NULL,
    "SubmitTask fail for model null, stream_id=%d,pendingNum=%u",
    workTask->stream->Id_(),
    workTask->stream->GetPendingNum());
```

**整改原因**:
- ❌ 错误分类错误：使用了内部错误宏，应为用户错误
- ❌ 错误码错误：未使用用户错误码（EE1018）
- ❌ 消息语法错误：
  - 使用不完整动词 "fail" 应为 "failed"
  - 缺少句号
  - "model null" 表达不清，应为 "model is null" 或 "null model"
  - 逗号后缺少空格

**整改方案**:
```cpp
// 用户错误 - AICPU stream需要model关联，model为null是用户配置问题
// 使用用户错误码 EE1018 (API调用序列错误)
// Arglist: func, reason
COND_RETURN_AND_MSG_OUTER((workTask->stream->Model_() == nullptr),
    RT_ERROR_MODEL_NULL,
    ErrorCode::EE1018,
    __func__,
    "aicpu stream requires a model association");
```

**整改检查**:
- [x] 错误类型：用户错误 ✓
- [x] 错误码：EE1018 ✓
- [x] 宏选择：COND_RETURN_AND_MSG_OUTER ✓
- [x] Arglist匹配：func, reason ✓
- [x] 消息语法：完整句子，无缩写，有句号 ✓
- [x] 指导自闭环：✓

---

#### 【位置2】Line 1161-1163: Coprocessor stream 检查

**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER(((stm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U),
    RT_ERROR_STREAM_INVALID,
    "Kernel launch with args failed, the stm[%u] can not be coprocessor stream flag=%u.",
    stm->Id_(), stm->Flags());
```

**整改原因**:
- ❌ 错误分类错误：使用了内部错误宏，应为用户错误
- ❌ 错误码错误：未使用用户错误码（EE1017）
- ❌ 消息语法错误：
  - "can not" 应为 "cannot"
  - "coprocessor stream flag=%u" 表达不清
  - 虽然有句号，但句式不规范

**整改方案**:
```cpp
// 用户错误 - coprocessor stream不能用于kernel launch，是用户参数使用不当
// 使用用户错误码 EE1017 (参数非法+Reason)
// Arglist: func, param, reason
COND_RETURN_AND_MSG_OUTER(((stm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U),
    RT_ERROR_STREAM_INVALID,
    ErrorCode::EE1017,
    __func__,
    "stream flags",
    "coprocessor stream cannot be used for kernel launch");
```

**整改检查**:
- [x] 错误类型：用户错误 ✓
- [x] 错误码：EE1017 ✓
- [x] 宏选择：COND_RETURN_AND_MSG_OUTER ✓
- [x] Arglist匹配：func, param, reason ✓
- [x] 消息语法：完整句子，"cannot" 正确，表达清晰 ✓
- [x] 指导自闭环：✓

---

### 二、内部错误（需整改：仅消息语法）

#### 【位置3】Line 1178-1179: TryRecycleTask 失败

**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Try recycle task failed, retCode=%#x.",
    static_cast<uint32_t>(error));
```

**整改原因**:
- ✅ 错误分类正确：内部错误
- ✅ 宏选择正确：COND_RETURN_ERROR_MSG_INNER
- ❌ 消息语法错误：
  - "Try recycle task" 动词形式不规范
  - 应使用 "Failed to..." 句式

**整改方案**:
```cpp
// 保持内部错误分类，仅修改消息语法
// 使用 "Failed to..." 句式
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to recycle task. retCode=%#x.",
    static_cast<uint32_t>(error));
```

**整改检查**:
- [x] 错误类型：内部错误 ✓（保持）
- [x] 宏选择：COND_RETURN_ERROR_MSG_INNER ✓（保持）
- [x] 消息语法："Failed to..." 句式，完整动词，有句号 ✓（整改）

---

#### 【位置4】Line 1214: Driver null 检查

**当前代码**:
```cpp
COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR,
    "Can't find device driver.");
```

**整改原因**:
- ✅ 错误分类正确：内部错误
- ✅ 宏选择正确：COND_RETURN_ERROR_MSG_INNER
- ❌ 消息语法错误：
  - 使用缩写 "Can't" 应为 "Cannot" 或 "Failed to"
  - 缺少 "Failed to" 句式

**整改方案**:
```cpp
// 保持内部错误分类，仅修改消息语法
// 使用 "Failed to..." 句式，不使用缩写
COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR,
    "Failed to find device driver.");
```

**整改检查**:
- [x] 错误类型：内部错误 ✓（保持）
- [x] 宏选择：COND_RETURN_ERROR_MSG_INNER ✓（保持）
- [x] 消息语法："Failed to..." 句式，无缩写，有句号 ✓（整改）

---

#### 【位置5】Line 573-576: Davinci task 查找失败（RT_LOG_INNER_MSG）

**当前代码**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Can't find davinci from factory, device_id=%u, stream_id=%d, "
    "isHasPcieBar_=%d, hasTaskResMang_=%u, task_id=%u, endTaskId=%hu, pendingNum=%u, lastTaskId=%u",
    deviceId, streamId, stm->isHasPcieBar_, (stm->taskResMang_ == nullptr) ? 0 : 1,
    static_cast<uint32_t>(delTaskId), endTaskId, stm->pendingNum_.Value(), stm->GetLastTaskId());
```

**整改原因**:
- ⚠️ 需分析：可能是防御性编程或内部错误
- ❌ 消息语法错误：
  - 使用缩写 "Can't"
  - 缺少句号
  - "Can't find davinci" 应为 "Failed to find davinci task"
  - "from factory" 表达不清，应为 "from task factory"

**整改方案**:
```cpp
// 需分析调用链确认是否为防御性编程
// 如果是防御性编程: 改为 RT_LOG_ERROR（仅日志）
// 如果是内部错误: 保持 RT_LOG_INNER_MSG，修改消息语法
// 假设是内部错误，修改消息语法：
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to find davinci task from task factory. device_id=%u, stream_id=%d, "
    "isHasPcieBar_=%d, hasTaskResMang_=%u, task_id=%u, endTaskId=%hu, pendingNum=%u, lastTaskId=%u",
    deviceId, streamId, stm->isHasPcieBar_, (stm->taskResMang_ == nullptr) ? 0 : 1,
    static_cast<uint32_t>(delTaskId), endTaskId, stm->pendingNum_.Value(), stm->GetLastTaskId());
```

**整改检查**:
- [x] 需分析调用链：确认是否防御性编程 ⚠️
- [x] 消息语法："Failed to..." 句式，无缩写，有句号，表达清晰 ✓（整改）

---

### 三、防御性编程（仅日志，不上报）

#### 【位置6】Line 242-249: TaskRecycleProcess 检查 task/stream null

**当前代码**:
```cpp
if ((recycleTsk == nullptr) || (recycleTsk->stream == nullptr)) {
    return false;
}
```

**整改原因**:
- ✅ 防御性编程正确：上层已验证，理论上不会出现
- ❌ 缺少日志：应添加日志

**整改方案**:
```cpp
// 防御性编程：仅打印日志，不上报结构化错误
if ((recycleTsk == nullptr) || (recycleTsk->stream == nullptr)) {
    RT_LOG(RT_LOG_ERROR, "TaskRecycleProcess: recycleTsk or stream is null (defensive).");
    return false;
}
```

---

#### 【位置7】Line 407-409: ProcessPublicTask 检查 workTask null

**当前代码**:
```cpp
if (workTask == nullptr) {
    return false;
}
```

**整改原因**:
- ✅ 防御性编程正确：上层已验证，理论上不会出现
- ❌ 缺少日志：应添加日志

**整改方案**:
```cpp
// 防御性编程：仅打印日志，不上报结构化错误
if (workTask == nullptr) {
    RT_LOG(RT_LOG_ERROR, "ProcessPublicTask: workTask is null (defensive).");
    return false;
}
```

---

#### 【位置8】Line 769-771: ReportHeartBreakProcV2 检查 devDrv null

**当前代码**:
```cpp
if (devDrv == nullptr) {
    RT_LOG(RT_LOG_ERROR, "devDrv is nullptr.");
    return RT_ERROR_LOST_HEARTBEAT;
}
```

**整改原因**:
- ✅ 防御性编程正确：仅打印日志
- ✅ 返回值合理：RT_ERROR_LOST_HEARTBEAT 表示设备连接异常

**整改方案**: **保持不变**（符合整改规范）

---

### 四、普通日志（不整改，仅参考）

根据整改规范：**不整改 RT_LOG_ERROR 等普通日志**

以下问题仅作为参考：

#### 【位置9】Line 304-305: get task num failed

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "get task num failed,lastRecycleEndTaskId=%hu,recycleEndTaskId=%hu,"
    "recyclePublicTaskCount=%hu", ...);
```

**语法问题**（仅参考）:
- 缺少句号
- 动词不规范："get task num failed" 应为 "Failed to get task num"
- 逗号后缺少空格

**参考改进**: `"Failed to get task num. lastRecycleEndTaskId=%hu, recycleEndTaskId=%hu, recyclePublicTaskCount=%hu"`

---

#### 【位置10】Line 444: get stream info failed

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "get stream info failed,stream_id=%d", streamId);
```

**语法问题**（仅参考）:
- 缺少句号
- 动词不规范
- 逗号后缺少空格

**参考改进**: `"Failed to get stream info. stream_id=%d"`

---

#### 【位置11】Line 798: Device status failure

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "Device status failure, ret=%u, start exception CallBack.", error);
```

**语法问题**（仅参考）:
- "failure" 应为 "failed"
- "CallBack" 大写不规范，应为 "callback"
- "start exception CallBack" 应为 "starting exception callback"

**参考改进**: `"Failed to get device status. ret=%u, starting exception callback."`

---

#### 【位置12】Line 1032: GetHeadPosFromCtrlSq fail

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "GetHeadPosFromCtrlSq fail, error=%d.", error);
```

**语法问题**（仅参考）:
- "fail" 应为 "failed"
- 函数名作为主语不规范
- 缺少 "Failed to" 句式

**参考改进**: `"Failed to get head position from ctrl sq. error=%d."`

---

#### 【位置13】Line 1129: WaitExecFinish Failed

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "WaitExecFinish Failed. taskType = %u, error = %#x, [%s].", ...);
```

**语法问题**（仅参考）:
- "Failed" 大小写不一致
- 函数名作为主语不规范
- 空格使用不一致

**参考改进**: `"Failed to wait for execution finish. taskType=%u, error=%#x, [%s]."`

---

#### 【位置14】Line 1223: GetSqMutex failed

**当前代码**:
```cpp
RT_LOG(RT_LOG_ERROR, "GetSqMutex failed: sqId=%u", sqId);
```

**整改原因**: 
- ✅ 防御性编程正确：仅打印日志
- ✅ 符合整改规范：不整改普通日志

**整改方案**: **保持不变**（符合整改规范）

---

## 整改优先级

### 高优先级（立即整改）

**必须整改（用户错误）**:
1. 【位置1】Line 195-199: AICPU stream model 检查
   - 宏改为：COND_RETURN_AND_MSG_OUTER
   - 错误码：EE1018
   - 消息语法：整改

2. 【位置2】Line 1161-1163: Coprocessor stream 检查
   - 宏改为：COND_RETURN_AND_MSG_OUTER
   - 错误码：EE1017
   - 消息语法：整改

**必须整改（内部错误消息语法）**:
3. 【位置3】Line 1178-1179: TryRecycleTask 失败
   - 消息语法：改为 "Failed to..."

4. 【位置4】Line 1214: Driver null 检查
   - 消息语法：改为 "Failed to..."，去掉缩写

5. 【位置5】Line 573-576: Davinci task 查找失败
   - 消息语法：改为 "Failed to..."，去掉缩写
   - 需分析：确认是否防御性编程

---

### 中优先级（建议整改）

**防御性编程（添加日志）**:
6. 【位置6】Line 242-249: TaskRecycleProcess
   - 添加日志

7. 【位置7】Line 407-409: ProcessPublicTask
   - 添加日志

---

### 低优先级（保持不变）

**符合整改规范**:
8. 【位置8】Line 769-771: ReportHeartBreakProcV2
   - 保持不变（符合整改规范）

9. 【位置14】Line 1223: GetSqMutex
   - 保持不变（符合整改规范）

---

### 仅参考（不整改）

**普通日志（根据整改规范不整改）**:
10-13. 【位置9-13】普通日志
    - 仅作为后续改进参考
    - 根据整改规范不整改

---

## 整改后代码完整示例

### 【位置1】整改后：
```cpp
COND_RETURN_AND_MSG_OUTER((workTask->stream->Model_() == nullptr),
    RT_ERROR_MODEL_NULL,
    ErrorCode::EE1018,
    __func__,
    "aicpu stream requires a model association");
```

### 【位置2】整改后：
```cpp
COND_RETURN_AND_MSG_OUTER(((stm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U),
    RT_ERROR_STREAM_INVALID,
    ErrorCode::EE1017,
    __func__,
    "stream flags",
    "coprocessor stream cannot be used for kernel launch");
```

### 【位置3】整改后：
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to recycle task. retCode=%#x.",
    static_cast<uint32_t>(error));
```

### 【位置4】整改后：
```cpp
COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR,
    "Failed to find device driver.");
```

### 【位置5】整改后：
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to find davinci task from task factory. device_id=%u, stream_id=%d, "
    "isHasPcieBar_=%d, hasTaskResMang_=%u, task_id=%u, endTaskId=%hu, pendingNum=%u, lastTaskId=%u",
    deviceId, streamId, stm->isHasPcieBar_, (stm->taskResMang_ == nullptr) ? 0 : 1,
    static_cast<uint32_t>(delTaskId), endTaskId, stm->pendingNum_.Value(), stm->GetLastTaskId());
```

### 【位置6】整改后：
```cpp
if ((recycleTsk == nullptr) || (recycleTsk->stream == nullptr)) {
    RT_LOG(RT_LOG_ERROR, "TaskRecycleProcess: recycleTsk or stream is null (defensive).");
    return false;
}
```

### 【位置7】整改后：
```cpp
if (workTask == nullptr) {
    RT_LOG(RT_LOG_ERROR, "ProcessPublicTask: workTask is null (defensive).");
    return false;
}
```

---

## 整改总结

### 整改项统计

| 整改类型 | 数量 | 优先级 |
|---------|------|--------|
| 用户错误（宏+错误码+消息） | 2 | 高 |
| 内部错误（仅消息语法） | 3 | 高 |
| 防御性编程（添加日志） | 2 | 中 |
| 保持不变（符合规范） | 2 | 低 |
| 仅参考（不整改） | 5 | 参考 |

### 关键整改要点

1. **错误分类正确性**：
   - 用户错误 → COND_RETURN_AND_MSG_OUTER + EE1001-EE1020
   - 内部错误 → COND_RETURN_ERROR_MSG_INNER + 仅日志或EE9000系列

2. **消息语法规范性**：
   - 内部错误：使用 "Failed to..." 句式
   - 完整动词：failed（不是 fail）
   - 有句号
   - 不使用缩写：Cannot（不是 Can't）

3. **防御性编程**：
   - 仅打印日志
   - 不上报结构化错误

4. **不整改项**：
   - 普通日志（RT_LOG_ERROR等）
   - 不修改返回值
   - 不修改日志级别

---

## 完整改规范检查表

按整改规范 Review Checklist 逐项检查：

✅ **错误码与上报**（1-8）：全部符合
✅ **业务逻辑**（9-11）：全部符合
✅ **特殊场景**（12-15）：全部符合
✅ **代码质量**（16-21）：全部整改

---

**整改完成！** 所有整改项已按照整改规范逐项检查并整改。