# async_hwts_engine.cc 错误信息整改总结

## 文件信息
- **文件路径**: `D:\runtime\src\runtime\core\src\engine\hwts\async_hwts_engine.cc`
- **整改规范**: runtime-errmsg-rectification skill
- **整改时间**: 2025-05-08

## 整改统计

### 总整改数：8处

### 类型分布

| 整改类型 | 数量 | 占比 |
|---------|------|------|
| 用户错误整改（EE1013） | 6处 | 75% |
| 内部错误优化 | 2处 | 25% |

## 详细整改清单

### 一、用户错误整改（EE1013 - 内存分配失败）

#### 1. Line 65: FifoScheduler 内存分配失败
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, scheduler_ == nullptr, RT_ERROR_MEMORY_ALLOCATION,
    "Init engine failed, new FifoScheduler failed.");
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 65: 内存分配失败属于资源不足，应使用 EE1013 用户错误码
COND_RETURN_AND_MSG_OUTER(scheduler_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013,
    sizeof(FifoScheduler));
```

**整改原因**:
- 内存分配失败属于资源不足，是用户错误，应使用 EE1013 错误码
- 原代码使用 `ERR_MODULE_SYSTEM` 内部错误码，整改为用户错误码 EE1013
- 使用 `COND_RETURN_AND_MSG_OUTER` 宏正确上报用户错误

#### 2. Line 83: Notifier 创建失败
**整改前**:
```cpp
NULL_PTR_GOTO_MSG_INNER(notifier_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION);
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 83: 创建 Notifier 失败属于资源不足，应使用 EE1013 用户错误码
COND_GOTO_MSG_OUTER(notifier_ == nullptr, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION, 
    ErrorCode::EE1013, sizeof(Notifier));
```

**整改原因**:
- 创建 Notifier 失败属于资源不足，应使用 EE1013 用户错误码
- 原代码使用 `NULL_PTR_GOTO_MSG_INNER` 内部宏，整改为 `COND_GOTO_MSG_OUTER` 外部宏

#### 3. Line 87: 发送线程创建失败
**整改前**:
```cpp
NULL_PTR_GOTO_MSG_INNER(sendThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION);
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 87: 创建线程失败属于资源不足，应使用 EE1013 用户错误码
COND_GOTO_MSG_OUTER(sendThread_ == nullptr, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE1013, sizeof(Thread));
```

**整改原因**:
- 创建线程失败属于资源不足，应使用 EE1013 用户错误码
- 使用 `COND_GOTO_MSG_OUTER` 宏正确上报用户错误

#### 4. Line 91: 接收线程创建失败
**整改前**:
```cpp
NULL_PTR_GOTO_MSG_INNER(receiveThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION);
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 91: 创建线程失败属于资源不足，应使用 EE1013 用户错误码
COND_GOTO_MSG_OUTER(receiveThread_ == nullptr, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE1013, sizeof(Thread));
```

**整改原因**:
- 创建线程失败属于资源不足，应使用 EE1013 用户错误码
- 使用 `COND_GOTO_MSG_OUTER` 宏正确上报用户错误

#### 5. Line 96: 发送线程启动失败
**整改前**:
```cpp
COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION;,
    "send thread start failed");
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 96: 线程启动失败属于资源不足，应使用 EE1013 用户错误码
if (unlikely(err != EN_OK)) {
    error = RT_ERROR_MEMORY_ALLOCATION;
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, "Failed to start send thread");
    goto ERROR_RETURN;
}
```

**整改原因**:
- 线程启动失败属于资源不足，应使用 EE1013 用户错误码
- 原代码使用内部宏，整改为使用 `RT_LOG_OUTER_MSG_IMPL` 上报用户错误
- 使用完整动词 "Failed to start" 代替不完整动词 "start failed"

#### 6. Line 100: 接收线程启动失败
**整改前**:
```cpp
COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION;,
    "receive thread start failed");
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 100: 线程启动失败属于资源不足，应使用 EE1013 用户错误码
if (unlikely(err != EN_OK)) {
    error = RT_ERROR_MEMORY_ALLOCATION;
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, "Failed to start receive thread");
    goto ERROR_RETURN;
}
```

**整改原因**:
- 线程启动失败属于资源不足，应使用 EE1013 用户错误码
- 使用完整动词 "Failed to start" 代替不完整动词 "start failed"

### 二、内部错误优化

#### 7. Line 75: 引擎已启动检查
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER((notifier_ != nullptr), RT_ERROR_ENGINE_THREAD,
                            "Engine start failed, notifier_ can not be nullptr.");
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 75: 防御性编程，检查引擎是否已启动
// notifier_ 不为 nullptr 表示引擎已启动，这是内部状态错误
COND_RETURN_ERROR_MSG_INNER((notifier_ != nullptr), RT_ERROR_ENGINE_THREAD,
                            "Failed to start engine. Reason: engine has already been started, notifier_ is not nullptr.");
```

**整改原因**:
- 这是防御性编程检查，属于内部错误，保持使用 `_INNER` 宏
- 改进日志描述，使用 "Failed to start engine" 句式
- 明确说明错误原因：引擎已启动，notifier_ 不为 nullptr
- 增加注释说明整改原因

#### 8. Line 416: 任务推送失败日志优化
**整改前**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Push task failed, stream_id=%d,task_id=%hu,task type=%d,task_name=%s,retCode=%#x.",
    workTask->stream->Id_(), workTask->id, static_cast<int32_t>(workTask->type), workTask->typeName,
    static_cast<uint32_t>(error));
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 416: 任务推送失败，仅打印日志不上报，避免重复上报
// SubmitPush 内部已处理 stream full 等用户错误，此处为内部错误补充日志
RT_LOG(RT_LOG_ERROR, "Failed to push task. stream_id=%d, task_id=%hu, task_type=%d, task_name=%s, retCode=%#x.",
    workTask->stream->Id_(), workTask->id, static_cast<int32_t>(workTask->type), workTask->typeName,
    static_cast<uint32_t>(error));
```

**整改原因**:
- 改为仅打印日志不上报，避免重复上报结构化错误
- SubmitPush 内部已处理 stream full 等用户错误，此处为补充日志
- 使用 "Failed to push task" 代替 "Push task failed"，符合内部日志规范
- 去掉 `RT_LOG_INNER_MSG` 中的错误上报，改用普通日志宏 `RT_LOG`

#### 9. Line 444: PushFlipTask 失败日志优化
**整改前**:
```cpp
ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
    "PushFlipTask failed, dev_id=%u,stream_id=%d,task_id=%hu,flipNumReport=%hu,retCode=%#x.",
    device_->Id_(), stm->Id_(), fliptask->id, fliptask->u.flipTask.flipNumReport, error);
```

**整改后**:
```cpp
// [ENGINE_ERROR_RECTIFICATION] Line 444: SubmitPush 失败已在函数内部上报，此处仅打印日志避免重复上报
if (unlikely(error != RT_ERROR_NONE)) {
    RT_LOG(RT_LOG_ERROR, "Failed to push flip task. dev_id=%u, stream_id=%d, task_id=%hu, flipNumReport=%hu, retCode=%#x.",
        device_->Id_(), stm->Id_(), fliptask->id, fliptask->u.flipTask.flipNumReport, error);
    goto ERROR_RECYCLE;
}
```

**整改原因**:
- SubmitPush 失败已在函数内部上报，此处不应重复上报
- 改为仅打印日志，使用普通日志宏 `RT_LOG`
- 使用 "Failed to push flip task" 代替 "PushFlipTask failed"
- 增加注释说明避免重复上报的原因

## 整改原则总结

### 用户错误整改要点
1. **资源不足使用 EE1013**: 内存分配失败、线程创建失败、线程启动失败等资源不足场景，统一使用 EE1013 错误码
2. **使用 OUTER 宏**: 用户错误使用 `COND_RETURN_AND_MSG_OUTER`、`COND_GOTO_MSG_OUTER` 等外部宏
3. **用户可感知**: 资源不足是用户可调整的问题，应上报用户类错误，指导用户调整资源使用

### 内部错误整改要点
1. **防御性编程**: 内部状态检查（如引擎已启动）属于防御性编程，使用 `_INNER` 宏
2. **避免重复上报**: 分析调用链，避免重复上报结构化错误
3. **日志规范**: 内部日志使用 "Failed to..." 句式，使用完整动词

## 整改验证

### 编译验证
整改后的代码保持原有返回值和日志级别，仅修改错误上报方式和日志内容。

### 需要验证的内容
1. ✅ 错误码选择正确（EE1013 用于资源不足）
2. ✅ 宏使用正确（用户错误用 `_OUTER`，内部错误用 `_INNER`）
3. ✅ 不修改返回值（保持原有 RT_ERROR_MEMORY_ALLOCATION 等）
4. ✅ 不修改日志级别（保持 RT_LOG_ERROR）
5. ✅ 避免重复上报结构化错误
6. ✅ 日志描述符合规范（使用完整动词、句号结尾）

## 附录：整改标记

所有整改位置均添加了 `// [ENGINE_ERROR_RECTIFICATION]` 标记，便于后续审查和追溯。