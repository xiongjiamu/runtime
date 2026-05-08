# notify 目录深度分析 - 调用链与错误处理

## 1. 目录结构概览

```
src/runtime/core/src/notify/
├── notify.cc      # Notify 类实现（核心逻辑）
└── notify_c.cc    # Notify C接口实现（David平台）
```

## 2. 用户错误统计（EE1004/EE1018）

### 2.1 notify.cc 错误分布（9处）

#### EE1004 错误（7处 - 空指针检查）

| 函数 | 行号 | 检查对象 | 错误码 | 说明 |
|------|------|----------|--------|------|
| `Record` | 132 | `streamIn` | EE1004 | 用户传入的 stream 参数为 null |
| `Record` | 137 | `notifyTask` | EE1004 | 任务分配失败（资源不足） |
| `Reset` | 179 | `streamIn` | EE1004 | 用户传入的 stream 参数为 null |
| `Reset` | 187 | `notifyTask` | EE1004 | 任务分配失败（资源不足） |
| `RevisedWait` | 254 | `waitTask` | EE1004 | 任务分配失败（资源不足） |
| `RevisedWait` | 266 | `resetTask` | EE1004 | 任务分配失败（资源不足） |
| `Wait` | 295 | `waitTask` | EE1004 | 任务分配失败（资源不足） |

#### EE1018 错误（2处 - API调用序列错误）

| 函数 | 行号 | 检查条件 | 错误码 | 说明 |
|------|------|----------|--------|------|
| `CreateIpcNotify` | 328 | `isIpcNotify_` | EE1018 | IPC notify 已创建，不能重复创建 |
| `OpenIpcNotify` | 397 | `isIpcNotify_` | EE1018 | IPC notify 已打开，不能重复打开 |

### 2.2 notify_c.cc 错误分布（4处）

#### EE1004 错误（1处 - 空指针检查）

| 函数 | 行号 | 检查对象 | 错误码 | 说明 |
|------|------|----------|--------|------|
| `NtyRecord` | 72 | `streamIn` | EE1004 | 用户传入的 stream 参数为 null |

#### EE1018 错误（3处 - 流状态检查）

| 函数 | 行号 | 检查条件 | 错误码 | 说明 |
|------|------|----------|--------|------|
| `NtyWait` | 29 | `CheckTaskCanSend` | EE1018 | 流状态不正确（abort/invalid） |
| `NtyRecord` | 86 | `CheckTaskCanSend` | EE1018 | 流状态不正确（abort/invalid） |
| `NtyReset` | 137 | `CheckTaskCanSend` | EE1018 | 流状态不正确（abort/invalid） |

### 2.3 总计

- **notify.cc**: 9 处用户错误（7 处 EE1004 + 2 处 EE1018）
- **notify_c.cc**: 4 处用户错误（1 处 EE1004 + 3 处 EE1018）
- **合计**: 13 处用户错误

**注意**: 用户提到的"9处用户错误"特指 **notify.cc** 文件中的错误，不包括 notify_c.cc。

## 3. 调用链深度分析

### 3.1 NotifyCreate 调用链

```
用户调用链:
rtNotifyCreate(deviceId, &notifyHandle)
  ↓
api_c.cc:1883 - rtNotifyCreate()
  ↓
Api::Instance()->NotifyCreate()
  ↓
api_impl.cc:4461 - ApiImpl::NotifyCreate()
  ├─ CurrentContext(true, deviceId)  // 获取或创建 Context
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN  // Context 验证（内部检查）
  ├─ dev = curCtx->Device_()         // 从 Context 获取 Device
  ├─ COND_RETURN_ERROR(dev == nullptr) // Device 空指针检查（防御性）
  ├─ new Notify(deviceId, dev->DevGetTsId()) // 创建 Notify 对象
  ├─ COND_RETURN_AND_MSG_OUTER(EE1013) // 内存分配失败（用户错误）
  ├─ notify->SetNotifyFlag(flag)
  └─ notify->Setup()                   // Notify 初始化
      ↓
notify.cc:88 - Notify::Setup()
  ├─ Runtime::Instance()              // 获取 Runtime 单例
  ├─ NULL_PTR_RETURN_MSG(runtime)     // Runtime 空指针检查（防御性）
  ├─ curCtx = runtime->CurrentContext()
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN  // Context 验证
  ├─ dev = curCtx->Device_()         // 获取 Device
  ├─ driver_ = dev->Driver_()        // 获取 Driver
  ├─ driver_->GetDevicePhyIdByIndex() // 获取物理设备ID
  ├─ driver_->NotifyIdAlloc()        // 分配 notify ID（驱动层）
  ├─ dev_ = dev
  ├─ dev_->PushNotify(this)          // 注册到 Device
  └─ InitEmbeddedInnerHandle()       // 初始化 handle guard
```

**参数来源分析**:
- `deviceId`: **用户直接传入**，在 `rtNotifyCreate(int32_t deviceId, ...)` 中指定
- `notifyHandle`: **出参**，返回给用户的 opaque handle
- `flag`: **用户传入**（仅 `rtNotifyCreateWithFlag`）

### 3.2 NotifyRecord 调用链（两条路径）

#### 路径1: Stars平台（notify.cc）

```
用户调用链:
rtNotifyRecord(notify, stream)
  ↓
api_c.cc:1959 - rtNotifyRecord()
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(notify) // Handle 解包验证
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(stream) // Handle 解包验证
  ↓
Api::Instance()->NotifyRecord()
  ↓
api_impl.cc:4499 - ApiImpl::NotifyRecord()
  ├─ CurrentContext()
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN
  ├─ curStm = stm (或 default stream)
  ├─ NULL_STREAM_PTR_RETURN_MSG
  ├─ COND_RETURN_AND_MSG_INVALID_CONTEXT // Stream context 匹配检查
  └─ inNotify->Record(curStm)
      ↓
notify.cc:130 - Notify::Record(Stream *streamIn)
  ├─ PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(streamIn, EE1004) // 用户错误
  ├─ dev = streamIn->Device_()
  ├─ streamIn->AllocTask()
  ├─ PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(notifyTask, EE1004) // 用户错误
  ├─ NotifyRecordTaskInit()
  └─ dev->SubmitTask()
```

#### 路径2: David平台（notify_c.cc）

```
用户调用链:
rtNotifyRecord(notify, stream)
  ↓
api_c.cc:1959 - rtNotifyRecord()
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(notify)
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(stream)
  ↓
Api::Instance()->NotifyRecord()
  ↓
api_impl_david.cc:1072 - ApiImplDavid::NotifyRecord()
  ├─ CurrentContext()
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN
  ├─ curStm = stm (或 default stream)
  ├─ NULL_PTR_RETURN_MSG(curStm)
  ├─ COND_RETURN_AND_MSG_OUTER(EE1010) // Stream context 匹配
  └─ NtyRecord(inNotify, curStm)
      ↓
notify_c.cc:69 - NtyRecord(Notify *inNotify, Stream *streamIn)
  ├─ NULL_PTR_RETURN_MSG_OUTER(streamIn, EE1004) // 用户错误
  ├─ CheckTaskCanSend(streamIn)
  ├─ COND_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, EE1018) // 用户错误
  ├─ AllocTaskInfoForCapture()
  ├─ NotifyRecordTaskInit()
  ├─ DavidSendTask()
  └─ SubmitTaskPostProc()
```

**参数来源分析**:
- `notify`: **用户传入**，通过 `rtNotifyCreate` 获得的 handle
- `stream`: **用户传入**，通过 `rtStreamCreate` 获得的 handle
- 如果 stream 为 null，系统会使用当前 Context 的 default stream

### 3.3 NotifyWait 调用链（两条路径）

#### 路径1: Stars平台（notify.cc）

```
用户调用链:
rtNotifyWait(notify, stream)
  ↓
api_c.cc:1978 - rtNotifyWait()
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(notify)
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(stream)
  ↓
Api::Instance()->NotifyWait()
  ↓
api_impl.cc:4574 - ApiImpl::NotifyWait()
  ├─ CurrentContext()
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN
  ├─ curStm = stm (或 default stream)
  ├─ NULL_STREAM_PTR_RETURN_MSG
  ├─ COND_RETURN_AND_MSG_INVALID_CONTEXT
  ├─ COND_RETURN_AND_MSG_OUTER(EE1012) // IPC notify 设备ID检查
  └─ NtyWait(inNotify, curStm, timeOutTmp) // 实际调用 notify_c.cc 的实现！
```

**关键发现**: Stars 平台的 `ApiImpl::NotifyWait` 最终调用 `notify_c.cc` 的 `NtyWait`，两者共享底层实现！

#### 路径2: David平台（notify_c.cc）

```
用户调用链:
rtNotifyWait(notify, stream)
  ↓
api_c.cc:1978 - rtNotifyWait()
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(notify)
  ├─ RT_VALIDATE_AND_UNWRAP_OBJECT(stream)
  ↓
Api::Instance()->NotifyWait()
  ↓
api_impl_david.cc:1047 - ApiImplDavid::NotifyWait()
  ├─ CurrentContext()
  ├─ CHECK_CONTEXT_VALID_WITH_RETURN
  ├─ curStm = stm (或 default stream)
  ├─ NULL_PTR_RETURN_MSG(curStm)
  ├─ COND_RETURN_AND_MSG_OUTER(EE1010) // Stream context 匹配
  ├─ COND_RETURN_AND_MSG_OUTER(EE1012) // IPC notify 设备ID检查
  └─ NtyWait(inNotify, curStm, timeOutTmp)
      ↓
notify_c.cc:23 - NtyWait(Notify *inNotify, Stream *streamIn, ...)
  ├─ CheckTaskCanSend(streamIn)
  ├─ COND_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, EE1018) // 用户错误
  ├─ AllocTaskInfoForCapture()
  ├─ NotifyWaitTaskInit()
  ├─ DavidSendTask()
  └─ SubmitTaskPostProc()
```

**参数来源分析**:
- `notify`: **用户传入**
- `stream`: **用户传入**（可为 null，使用 default stream）
- `timeOut`: 系统配置或用户传入（`rtNotifyWaitWithTimeOut`）

## 4. 参数来源深度分析

### 4.1 Notify 对象来源

| 阶段 | 来源 | 验证机制 |
|------|------|----------|
| 用户层 | `rtNotifyCreate` 返回的 handle | 用户负责保存和使用 |
| API 层 | opaque handle (`rtNotify_t`) | `RT_VALIDATE_AND_UNWRAP_OBJECT` 解包验证 |
| 实现层 | `Notify *` 指针 | Handle guard 双层校验（`runtime_handle_guard.h`） |

**Handle Guard 机制**:
```cpp
// api_handle_guard.h:47
#define RT_VALIDATE_AND_UNWRAP_OBJECT(_handle, _Type, _outPtr, ...)
    _Type *_outPtr = nullptr;
    do {
        const rtError_t _ret = cce::runtime::Validate##_Type##HandleForApi((_handle), (_outPtr), __func__);
        if (_ret != RT_ERROR_NONE) {
            return _ret;
        }
    } while (false)
```

这个宏调用 `ValidateNotifyHandleForApi` 函数，执行：
1. 空指针检查（handle 本身是否为 null）
2. Handle guard 验证（检查 handle 是否有效、是否已被销毁）
3. 解包为真实对象指针

### 4.2 Stream 对象来源

| 阶段 | 来源 | 验证机制 |
|------|------|----------|
| 用户层 | `rtStreamCreate` 返回的 handle | 用户负责保存和使用 |
| API 层 | opaque handle (`rtStream_t`) | `RT_VALIDATE_AND_UNWRAP_OBJECT` 解包验证 |
| 实现层 | `Stream *` 指针 | Handle guard + `CheckTaskCanSend` 流状态检查 |

**特殊情况**: 如果用户传入 `stream = nullptr`，系统会使用当前 Context 的 default stream：
```cpp
// api_impl.cc:4506
Stream *curStm = stm;
if (curStm == nullptr) {
    curStm = curCtx->DefaultStream_();
    NULL_STREAM_PTR_RETURN_MSG(curStm);
}
```

### 4.3 Driver/Runtime/Device 参数来源

这些参数 **不是用户传入**，而是系统内部获取：

| 参数 | 获取方式 | 空指针可能性分析 |
|------|----------|------------------|
| `Runtime::Instance()` | 单例模式 | **理论上不会为 null**，但代码中有防御性检查 |
| `Driver` | `dev->Driver_()` | **理论上不会为 null**，Device 构造时已初始化 |
| `Device` | `curCtx->Device_()` | **理论上不会为 null**，Context 构造时已初始化 |

**防御性编程验证**:

#### notify.cc:90-91 - Runtime 空指针检查
```cpp
Runtime* runtime = Runtime::Instance();
NULL_PTR_RETURN_MSG(runtime, RT_ERROR_INSTANCE_NULL);  // 使用 EE1004
```

**为什么检查？** Runtime 是单例，初始化失败时可能返回 nullptr（极端情况）。

#### notify.cc:77 - Notify::AllocId() Device/Driver 检查
```cpp
COND_PROC((dev_ == nullptr || driver_ == nullptr), return RT_ERROR_NOTIFY_NULL);
```

**为什么检查？** Notify 对象可能在 Setup 之前被错误调用（防御性编程）。

#### notify.cc:330,356 - Driver 空指针检查
```cpp
NULL_PTR_RETURN_MSG(driver_, RT_ERROR_DRV_NULL);
```

**为什么检查？** IPC notify 特殊场景，driver_ 可能未初始化。

## 5. NotifyWait/NotifyRecord 是否需要用户初始化？

### 5.1 Notify 对象初始化流程

**用户视角**:
```cpp
rtNotify_t notify;
rtError_t ret = rtNotifyCreate(device_id, &notify);  // 必须先创建
// 此时 notify 已完全初始化，包括：
//   - notifyid_ 已分配
//   - driver_ 已设置
//   - dev_ 已注册
//   - handle guard 已初始化

ret = rtNotifyRecord(notify, stream);  // 可直接使用
ret = rtNotifyWait(notify, stream);    // 可直接使用
```

**内部视角**: `Notify::Setup()` 完成所有初始化：
```cpp
rtError_t Notify::Setup() {
    // 1. 获取 Runtime/Context/Device/Driver
    // 2. 分配 notify ID (driver_->NotifyIdAlloc)
    // 3. 注册到 Device (dev_->PushNotify)
    // 4. 初始化 handle guard
    return RT_ERROR_NONE;
}
```

**结论**: Notify 对象 **不需要用户手动初始化**，`rtNotifyCreate` 已完成所有初始化工作。

### 5.2 Stream 对象初始化流程

**用户视角**:
```cpp
rtStream_t stream;
rtError_t ret = rtStreamCreate(&stream, priority);  // 必须先创建
// 此时 stream 已完全初始化

ret = rtNotifyRecord(notify, stream);  // 可直接使用
ret = rtNotifyWait(notify, stream);    // 可直接使用
```

**特殊场景**: stream 参数可以为 null，系统使用 default stream。

## 6. CheckTaskCanSend 深度分析

### 6.1 实现机制

```cpp
// task_david.cc:582
rtError_t CheckTaskCanSend(Stream * const stm) {
    // 1. Context abort 检查
    errorCode = stm->CheckContextStatus(false);
    
    // 2. Stream abort 检查
    const rtError_t streamAbortStatus = stm->GetAbortStatus();
    COND_RETURN_ERROR((streamAbortStatus == RT_ERROR_STREAM_ABORT),
        RT_ERROR_STREAM_ABORT_SEND_TASK_FAIL, ...);
    
    // 3. Stream 任务发送能力检查
    TaskResManageDavid *taskResMang = ...;
    if (unlikely(taskResMang == nullptr) && ...) {
        return RT_ERROR_STREAM_INVALID;
    }
    
    return RT_ERROR_NONE;
}
```

### 6.2 为什么 notify_c.cc 使用 EE1018（用户错误）？

**原因**: CheckTaskCanSend 检查的是 **用户可控制的状态**：

| 检查项 | 用户控制因素 | 错误类型 |
|--------|--------------|----------|
| Context abort | 用户调用 `rtCtxAbort` | 用户错误 |
| Stream abort | 用户调用 `rtStreamAbort` | 用户错误 |
| Stream invalid | 用户使用错误的 stream 类型 | 用户错误 |

**对比 event_c.cc**: event_c.cc 将 CheckTaskCanSend 失败标记为 **内部错误**（不使用 EE 系列），这是设计差异：
- notify_c.cc: 使用 EE1018，明确告知用户"流状态不正确"
- event_c.cc: 仅内部日志，不向用户暴露错误码

**设计选择理由**: notify_c.cc 更积极地向用户反馈错误，帮助用户快速定位问题。

## 7. 防御性编程有效性验证

### 7.1 Runtime::Instance() 是否真的不会为 null？

**理论分析**:
- Runtime 是单例模式，第一次调用时创建
- 创建失败（内存不足）可能返回 nullptr

**代码验证**:
```cpp
// notify.cc:90
Runtime* runtime = Runtime::Instance();
NULL_PTR_RETURN_MSG(runtime, RT_ERROR_INSTANCE_NULL);
```

**实际可能性**: **极低**，但代码保留检查是合理的防御性编程。

### 7.2 Driver 是否真的不会为 null？

**理论分析**:
- Driver 在 Device 构造时初始化
- 通过 `DriverFactory::GetDriver()` 获取

**代码验证**:
```cpp
// notify.cc:96
driver_ = dev->Driver_();  // Device 构造时已初始化 driver_

// notify.cc:330
NULL_PTR_RETURN_MSG(driver_, RT_ERROR_DRV_NULL);  // 但仍有检查
```

**实际可能性**: **理论上不会为 null**，但代码检查覆盖：
1. Device 构造失败场景
2. IPC notify 特殊场景（driver_ 可能未通过 Setup 初始化）

### 7.3 Device 是否真的不会为 null？

**理论分析**:
- Device 在 Context 构造时初始化
- 通过 `CurrentContext()->Device_()` 获取

**代码验证**:
```cpp
// notify.cc:95
Device * const dev = curCtx->Device_();
driver_ = dev->Driver_();  // 未检查 dev 是否为 null

// notify.cc:77
COND_PROC((dev_ == nullptr || driver_ == nullptr), return RT_ERROR_NOTIFY_NULL);
```

**实际可能性**: **理论上不会为 null**，但部分代码缺少检查（潜在风险点）。

### 7.4 风险点总结

| 风险点 | 代码位置 | 问题 | 建议 |
|--------|----------|------|------|
| Device 空指针未检查 | notify.cc:95 | 直接使用 `curCtx->Device_()` 未验证 | 添加 NULL_PTR_RETURN_MSG |
| AllocTask 返回值语义 | notify.cc:137,187,254,266,295 | 使用 EE1004 标记任务分配失败 | 确认是用户错误还是内部错误 |
| IPC notify 特殊路径 | notify.cc:330,356 | driver_ 可能未初始化 | 保持现有检查 |

## 8. EE1018 vs EE1004 使用场景总结

### 8.1 EE1004 - 空指针检查

**使用场景**: 检查用户直接传入的参数是否为 null。

**示例**:
```cpp
// notify.cc:132
PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(streamIn, RT_ERROR_STREAM_NULL);
// 错误消息: "Notify::Record failed because streamIn cannot be a NULL pointer. ErrorCode=EE1004."
```

**用户责任**: 用户必须传入有效的对象 handle。

### 8.2 EE1018 - API调用序列错误

**使用场景**: 检查 API 调用的时序、状态是否符合预期。

**示例**:
```cpp
// notify.cc:328
COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER(isIpcNotify_, RT_ERROR_NOTIFY_TYPE, ErrorCode::EE1018,
    __func__, "ipc notify already created");
// 错误消息: "CreateIpcNotify failed. Reason: ipc notify already created. ErrorCode=EE1018."
```

**用户责任**: 用户必须按正确的 API 调用序列使用（如不能重复创建 IPC notify）。

### 8.3 其他错误码

| 错误码 | notify.cc | notify_c.cc | 说明 |
|--------|-----------|-------------|------|
| EE1004 | 7处 | 1处 | 空指针检查 |
| EE1018 | 2处 | 3处 | API调用序列/流状态错误 |
| EE1012 | 0处 | 2处 | IPC notify 设备ID不匹配（api_impl层） |
| EE1010 | 0处 | 4处 | Stream context 不匹配（api_impl层） |
| EE1013 | 1处 | 3处 | 内存分配失败 |
| EE1005 | 0处 | 1处 | 功能不支持（IPC notify reset） |

## 9. 调用链关键发现

### 9.1 Stars与David平台共享底层实现

**发现**: `ApiImpl::NotifyWait`（Stars平台）调用 `NtyWait`（notify_c.cc），两者共享底层实现。

**影响**: Stars 平台的错误处理逻辑与 David 平台一致，便于统一维护。

### 9.2 Handle Guard 双层校验机制

**机制**: `RT_VALIDATE_AND_UNWRAP_OBJECT` 执行：
1. Handle 空指针检查
2. Handle guard 验证（检查 handle 是否有效、是否已被销毁）
3. 解包为真实对象指针

**代码位置**: `api_handle_guard.h:47`

**安全性**: 防止用户传入已销毁的 handle 或无效 handle。

### 9.3 Default Stream 隐式使用

**机制**: 如果用户传入 `stream = nullptr`，系统自动使用当前 Context 的 default stream。

**代码示例**:
```cpp
// api_impl.cc:4506
Stream *curStm = stm;
if (curStm == nullptr) {
    curStm = curCtx->DefaultStream_();
    NULL_STREAM_PTR_RETURN_MSG(curStm);
}
```

**用户友好性**: 降低用户使用难度，但可能导致流依赖混乱（需文档明确说明）。

## 10. 总结与建议

### 10.1 错误处理设计总结

| 层级 | 错误类型 | 错误码 | 用户可见性 |
|------|----------|--------|-----------|
| API 层（api_c.cc） | Handle 验证失败 | EE1004 | 高（返回错误码 + 日志） |
| 实现层（notify.cc） | 参数空指针 | EE1004 | 高 |
| 实现层（notify_c.cc） | 流状态错误 | EE1018 | 高 |
| 内部层 | 资源分配失败 | EE1013 | 中（内部错误，但用户可见） |
| 防御性编程 | Runtime/Driver/Device | EE1004 | 低（极端场景） |

### 10.2 设计优点

1. **清晰的错误码分类**: EE1004（参数错误）vs EE1018（时序/状态错误）
2. **Handle Guard 双层校验**: 防止 UAF 和无效 handle
3. **共享底层实现**: Stars/David 平台一致性
4. **防御性编程**: Runtime/Driver/Device 空指针检查覆盖极端场景

### 10.3 潜在风险

1. **notify.cc:95**: Device 空指针未检查（虽然理论不会为 null）
2. **AllocTask 失败**: 使用 EE1004 标记，可能混淆"用户错误"和"系统资源不足"
3. **Default Stream 隐式使用**: 可能导致流依赖混乱

### 10.4 改进建议

1. **补充 Device 空指针检查**: notify.cc:95 添加 `NULL_PTR_RETURN_MSG(dev, ...)`
2. **明确 AllocTask 失败语义**: 如果是系统资源不足，使用 EE1013 而非 EE1004
3. **文档明确 Default Stream 行为**: 在 API 文档中说明 stream 参数可为 null 时的行为
4. **统一 CheckTaskCanSend 错误码**: notify_c.cc 和 event_c.cc 使用相同的错误码策略

---

**生成时间**: 2026-05-08  
**分析范围**: `src/runtime/core/src/notify/notify.cc` + `notify_c.cc`  
**错误码统计**: notify.cc (9处), notify_c.cc (4处), 合计 13 处用户错误