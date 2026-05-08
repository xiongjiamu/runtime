# IpcEvent 调用链深度分析报告

## 文件信息
- **文件路径**: `D:\runtime\src\runtime\core\src\event\ipc_event.cc`
- **分析日期**: 2026-05-08
- **分析工具**: runtime-errmsg-rectification skill

---

## 一、调用链分析总览

### 1.1 IpcEvent 核心函数调用关系

```
┌─────────────────────────────────────────────────────────┐
│                    用户层 API调用                        │
│  rtEventCreateExWithFlag(RT_EVENT_IPC)                  │
│  rtIpcGetEventHandle(event, &handle)                    │
│  rtIpcOpenEventHandle(handle, &event)                  │
│  rtEventRecord(event, stream)                          │
│  rtEventWait(event, stream)                            │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│              API层参数校验 (ApiErrorDecorator)          │
│  - 空指针检查                                            │
│  - 参数合法性检查                                        │
│  - 特性支持检查 (RT_FEATURE_IPC_EVENT)                 │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│            实现层 (ApiImpl / ApiImplDavid)              │
│  - 资源创建                                              │
│  - IpcEvent 对象构造                                     │
│  - Setup() 初始化调用                                   │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│               IpcEvent 核心实现                          │
│  - Setup(): 驱动特性检查 (FEATURE_SVM_VMM_NORMAL_GRANULARITY) │
│  - IpcGetEventHandle(): handle 导出                     │
│  - IpcOpenEventHandle(): handle 导入                    │
│  - IpcEventRecord(): event 记录                         │
│  - IpcEventWait(): event 等待                           │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│               驱动层 (NpuDriver)                         │
│  - ReserveMemAddress                                    │
│  - MallocPhysical                                       │
│  - MapMem                                               │
│  - ExportToShareableHandle                              │
└─────────────────────────────────────────────────────────┘
```

### 1.2 关键发现

1. **特性检查分层**: 上层检查芯片特性 (`RT_FEATURE_IPC_EVENT`)，下层检查驱动特性 (`FEATURE_SVM_VMM_NORMAL_GRANULARITY`)
2. **参数校验分层**: 上层已做空指针、参数合法性拦截
3. **错误上报存在重复**: 同一错误在不同层级重复上报结构化错误
4. **防御性编程场景**: 多处检查理论上不应出现的错误

---

## 二、详细调用链分析

### 2.1 Setup() 调用链分析

#### 调用路径
```
用户调用 rtEventCreateExWithFlag(RT_EVENT_IPC)
  └─→ api_c.cc: rtEventCreateExWithFlag (Line 661)
    └─→ Api::Instance()->EventCreateEx()
      └─→ ApiErrorDecorator::EventCreateEx (api_error.cc:1205)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(evt) (Line 1206)
        ├─ [上层拦截] 芯片特性检查 (Line 1219-1222):
        │    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RT_FEATURE_IPC_EVENT)) {
        │        return RT_ERROR_FEATURE_NOT_SUPPORT;
        │    }
        └─→ ApiImpl::EventCreateEx (api_impl.cc:1896)
          ├─ [上下文检查] CHECK_CONTEXT_VALID_WITH_RETURN(curCtx)
          ├─ [设备检查] NULL_PTR_RETURN_MSG(dev)
          ├─ IpcEvent 构造函数
          └─→ IpcEvent::Setup() (ipc_event.cc:159, 被调用于 api_impl.cc:1907)
            ├─ [驱动特性检查] Line 166-170:
            │    if (!NpuDriver::CheckIsSupportFeature(FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
            │        REPORT_INPUT_ERROR("EE1005", ...);
            │        return RT_ERROR_FEATURE_NOT_SUPPORT;
            │    }
            └─→ IpcVaAndPaOperation (Line 197)
              ├─ [内部错误] Line 38-39: ReserveMemAddress 失败
              │    COND_RETURN_ERROR_MSG_INNER(error, ...)
              ├─ [内部错误] Line 50-51: MallocPhysical 失败
              ├─ [内部错误] Line 59-60: MapMem 失败
              ├─ ... (其他驱动接口错误)
```

#### 参数来源分析
- **device_**: 构造函数内部生成，来自 `curCtx->Device_()`，非用户直接传入
- **eventFlag_**: 构造函数内部生成，固定值 `RT_EVENT_IPC`，非用户直接传入
- **context_**: 构造函数内部生成，来自 `CurrentContext()`，非用户直接传入
- **结论**: Setup() 的参数都是内部生成，无用户直接传入参数

#### 错误上报分析

**Line 166-170: EE1005 特性不支持**
- **错误类型**: 用户错误（EE1005 - 系统/设备不支持）
- **错误原因**: 驱动不支持 `FEATURE_SVM_VMM_NORMAL_GRANULARITY`（VMM 内存分配粒度）
- **上层拦截情况**:
  - ✅ 上层已检查 `RT_FEATURE_IPC_EVENT`（芯片是否支持 IPC Event 功能）
  - ❌ **上层未检查驱动特性** `FEATURE_SVM_VMM_NORMAL_GRANULARITY`
- **是否重复上报**: ❌ **不是重复上报**（检查的是不同的特性）
  - `RT_FEATURE_IPC_EVENT`: 芯片层面是否支持 IPC Event 功能
  - `FEATURE_SVM_VMM_NORMAL_GRANULARITY`: 驱动层面是否支持 VMM 内存分配粒度
- **整改建议**: ✅ **保持现状**，上报合理
  - 驱动特性不支持属于"系统/设备不支持"，用户可感知（用户可更换驱动或设备）
  - 使用 EE1005 合理，符合规范

**Line 38-39 (IpcVaAndPaOperation): 内部错误 ReserveMemAddress**
- **错误类型**: 内部错误（驱动接口调用失败）
- **上层拦截情况**: ❌ **上层未拦截**（驱动接口调用不可预测）
- **整改建议**: ✅ **保持现状**，仅改语法
  - 驱动接口失败属于内部错误，已使用 `COND_RETURN_ERROR_MSG_INNER`
  - 已符合规范：内部错误不上报结构化错误，仅打印日志
  - 语法整改："ipc event setup failed" → "Failed to setup ipc event"

---

### 2.2 IpcGetEventHandle() 调用链分析

#### 调用路径
```
用户调用 rtIpcGetEventHandle(event, &handle)
  └─→ api_c_standard_soc.cc: rtIpcGetEventHandle (Line 1319)
    ├─ [芯片特性检查] Line 1324-1327:
    │    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RT_FEATURE_IPC_EVENT)) {
    │        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_FEATURE_NOT_SUPPORT);
    │    }
    ├─ [对象验证] RT_VALIDATE_AND_UNWRAP_OBJECT(event, Event)
    └─→ Api::Instance()->IpcGetEventHandle()
      └─→ ApiErrorDecorator::IpcGetEventHandle (api_error_standard_soc.cc:435)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(handle) (Line 437)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(evt) (Line 438)
        ├─ [上层拦截] EventFlag 检查 (Line 439-440):
        │    if (evt->GetEventFlag() != RT_EVENT_IPC) {
        │        return RT_ERROR_INVALID_VALUE;
        │    }
        └─→ ApiImpl::IpcGetEventHandle (api_impl_standard_soc.cc:450)
          └─→ IpcEvent::IpcGetEventHandle (ipc_event.cc:219)
            ├─ [驱动特性检查] Line 226-230:
            │    if (!NpuDriver::CheckIsSupportFeature(FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
            │        REPORT_INPUT_ERROR("EE1005", ...);
            │        return RT_ERROR_FEATURE_NOT_SUPPORT;
            │    }
            └─ memcpy_s(handle)
```

#### 参数来源分析
- **event**: 用户传入的 `rtEvent_t`，上层已验证并解包为 `Event*`
- **handle**: 用户传入的 `rtIpcEventHandle_t*`，上层已做空指针检查
- **结论**: 参数来自用户，上层已拦截空指针和类型错误

#### 错误上报分析

**Line 226-230: EE1005 特性不支持**
- **错误类型**: 用户错误（EE1005 - 系统/设备不支持）
- **错误原因**: 驱动不支持 `FEATURE_SVM_VMM_NORMAL_GRANULARITY`
- **上层拦截情况**:
  - ✅ 上层已检查芯片特性 `RT_FEATURE_IPC_EVENT` (api_c_standard_soc.cc:1324)
  - ❌ **上层未检查驱动特性** `FEATURE_SVM_VMM_NORMAL_GRANULARITY`
- **是否重复上报**: ❌ **不是重复上报**（检查的是不同的特性）
- **整改建议**: ✅ **保持现状**，上报合理
  - 与 Setup() 的特性检查一致，属于系统特性不支持

---

### 2.3 IpcOpenEventHandle() 调用链分析

#### 调用路径
```
用户调用 rtIpcOpenEventHandle(handle, &event)
  └─→ api_c_standard_soc.cc: rtIpcOpenEventHandle (Line 1338)
    ├─ [芯片特性检查] Line 1344-1347:
    │    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RT_FEATURE_IPC_EVENT)) {
    │        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_FEATURE_NOT_SUPPORT);
    │    }
    └─→ Api::Instance()->IpcOpenEventHandle()
      └─→ ApiErrorDecorator::IpcOpenEventHandle (api_error_standard_soc.cc:444)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(event) (Line 446)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(handle) (Line 447)
        └─→ ApiImpl::IpcOpenEventHandle (api_impl_standard_soc.cc:455)
          ├─ [上下文检查] CHECK_CONTEXT_VALID_WITH_RETURN(curCtx)
          ├─ [设备检查] NULL_PTR_RETURN_MSG(dev)
          ├─ IpcEvent 构造 (new IpcEvent)
          └─→ IpcEvent::IpcOpenEventHandle (ipc_event.cc:336)
            ├─ [驱动特性检查] Line 343-347:
            │    if (!NpuDriver::CheckIsSupportFeature(FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
            │        REPORT_INPUT_ERROR("EE1005", ...);
            │        return RT_ERROR_FEATURE_NOT_SUPPORT;
            │    }
            ├─ [参数校验] Line 355-358:
            │    if (ipcEventHandle == nullptr) {
            │        REPORT_INPUT_ERROR("EE1004", ...);
            │        return RT_ERROR_INVALID_VALUE;
            │    }
            └─→ IpcHandleAllocAndImport (Line 383)
```

#### 参数来源分析
- **ipcEventHandle**: 用户传入的 `rtIpcEventHandle_t*`
- **event**: 用户传入的 `rtEvent_t*`，上层已做空指针检查

#### 错误上报分析

**Line 343-347: EE1005 特性不支持**
- **错误类型**: 用户错误（EE1005）
- **上层拦截情况**:
  - ✅ 上层已检查芯片特性 `RT_FEATURE_IPC_EVENT` (api_c_standard_soc.cc:1344)
  - ❌ **上层未检查驱动特性** `FEATURE_SVM_VMM_NORMAL_GRANULARITY`
- **整改建议**: ✅ **保持现状**，上报合理

**Line 355-358: EE1004 空指针**
- **错误类型**: 用户错误（EE1004 - 空指针）
- **上层拦截情况**: ✅ **上层已拦截**
  - `ApiErrorDecorator::IpcOpenEventHandle` (api_error_standard_soc.cc:447) 已检查 `handle` 空指针
- **参数传递**: `ipcEventHandle` 来自用户参数 `handle`，上层已检查
- **问题分析**: ⚠️ **存在重复上报**
  - 上层：`ApiErrorDecorator` 已拦截空指针（Line 447）
  - 下层：`IpcEvent::IpcOpenEventHandle` 再次检查并上报 EE1004（Line 356-358）
- **整改建议**: ❌ **应该删除下层检查**
  - **防御性编程场景**: 上层已拦截，理论上不应出现 `ipcEventHandle == nullptr`
  - **整改方案**: 删除 Line 355-358 的错误上报，仅保留防御性编程的空指针检查（使用 `NULL_PTR_RETURN_MSG` 仅打印日志）
  - **理由**: 遵循 Skill 规范：防御性编程不重复上报结构化错误

---

### 2.4 IpcEventRecord() 调用链分析

#### 调用路径
```
用户调用 rtEventRecord(event, stream)
  └─→ api_c.cc: rtEventRecord (Line 717)
    ├─ [对象验证] RT_VALIDATE_AND_UNWRAP_OBJECT(evt, Event)
    ├─ [对象验证] RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream)
    └─→ Api::Instance()->EventRecord()
      └─→ ApiErrorDecorator::EventRecord (api_error.cc:1248)
        ├─ [上层拦截] NULL_PTR_RETURN_MSG_OUTER(evt) (Line 1250)
        ├─ [上层拦截] EventFlag 检查 (Line 1252-1255)
        ├─ [上层拦截] IPC Event + Capture 检查 (Line 1256-1257)
        └─→ ApiImpl::EventRecord (api_impl.cc:1980)
          ├─ [上下文检查] CHECK_CONTEXT_VALID_WITH_RETURN
          ├─ [Stream 检查] NULL_STREAM_PTR_RETURN_MSG
          └─→ EventFlag 判断 (Line 1991-1992)
            if (evt->GetEventFlag() == RT_EVENT_IPC) {
                return (dynamic_cast<IpcEvent *>(evt))->IpcEventRecord(curStm);
            }
          └─→ IpcEvent::IpcEventRecord (ipc_event.cc:444)
            ├─ AllocTask (内部调用)
            ├─ GetIpcRecordIndex (内部调用)
            └─ MemWriteValueTaskInit (内部调用)
```

#### 参数来源分析
- **evt**: 用户传入，上层已验证并解包
- **stm**: 用户传入，上层已验证并解包

#### 错误上报分析

**内部错误（Line 454-455, 461-462, 476-477, 487等）**
- **错误类型**: 内部错误（内部调用失败）
- **上层拦截情况**: ❌ **上层未拦截**（内部调用不可预测）
- **整改建议**: ✅ **保持现状**，仅改语法
  - 已使用 `COND_RETURN_ERROR_MSG_INNER`，符合规范
  - 语法整改：统一使用 "Failed to..." 句式

---

### 2.5 ReleaseDrvResource() 调用链分析

#### 调用路径
```
IpcEvent 销毁流程
  └─→ IpcEvent::~IpcEvent()
  └─→ IpcEvent::ReleaseDrvResource() (ipc_event.cc:659)
    ├─ [防御性编程] Line 665: device_ 空指针检查
    │    NULL_PTR_RETURN_MSG(device_, RT_ERROR_INVALID_VALUE);
    ├─ [防御性编程] Line 666: device_->Driver_() 空指针检查
    │    NULL_PTR_RETURN_MSG(device_->Driver_(), RT_ERROR_INVALID_VALUE);
```

#### 参数来源分析
- **device_**: IpcEvent 构造时传入，内部成员变量
- **Driver_**: Device 对象内部成员，通过 `device_->Driver_()` 获取

#### 错误上报分析

**Line 665-666: 空指针检查**
- **错误类型**: 防御性编程（理论上不应出现的错误）
- **上层拦截情况**: ✅ **理论上不会出现**
  - `device_`: 构造时传入（来自 `curCtx->Device_()`），上层 `ApiImpl::EventCreateEx` 已检查设备非空
  - `device_->Driver_()`: Device 构造时创建 Driver，理论上不为 nullptr
- **整改建议**: ✅ **保持现状**，仅打印日志不上报结构化错误
  - 已使用 `NULL_PTR_RETURN_MSG`（仅打印日志），符合 Skill 规范
  - **理由**: 防御性编程场景，上层已拦截，不需要上报结构化错误
  - 注释已标注 `[ENGINE_ERROR_RECTIFICATION] 防御性编程`

---

## 三、深度整改建议

### 3.1 关键整改点总结

| 位置 | 错误类型 | 上层拦截 | 是否重复上报 | 整改建议 |
|------|---------|---------|------------|---------|
| **Setup() Line 166-170** | EE1005 特性不支持 | ✅ 上层检查芯片特性<br/>❌ 未检查驱动特性 | ❌ 不重复<br/>（检查不同特性） | ✅ **保持现状**<br/>上报合理（系统特性不支持） |
| **IpcGetEventHandle() Line 226-230** | EE1005 特性不支持 | ✅ 上层检查芯片特性<br/>❌ 未检查驱动特性 | ❌ 不重复 | ✅ **保持现状**<br/>上报合理 |
| **IpcOpenEventHandle() Line 343-347** | EE1005 特性不支持 | ✅ 上层检查芯片特性<br/>❌ 未检查驱动特性 | ❌ 不重复 | ✅ **保持现状**<br/>上报合理 |
| **IpcOpenEventHandle() Line 355-358** | EE1004 空指针 | ✅ **上层已拦截**<br/>api_error_standard_soc.cc:447 | ⚠️ **存在重复上报** | ❌ **应该删除上报**<br/>改为仅日志（防御性编程） |
| **IpcVaAndPaOperation Line 38-39** | 内部错误（驱动接口） | ❌ 上层未拦截 | ❌ 不重复 | ✅ **保持现状**<br/>仅改语法 |
| **ReleaseDrvResource Line 665-666** | 防御性编程空指针 | ✅ **理论上不会出现** | ❌ 不重复 | ✅ **保持现状**<br/>仅日志不上报 |

### 3.2 补充整改建议

#### 整改1: IpcOpenEventHandle() Line 355-358 重复上报

**问题**: 上层 `ApiErrorDecorator::IpcOpenEventHandle` (api_error_standard_soc.cc:447) 已拦截空指针，下层重复上报 EE1004

**整改方案**:
```cpp
// 原代码 (ipc_event.cc:355-358):
if (ipcEventHandle == nullptr) {
    REPORT_INPUT_ERROR("EE1004", 
        "%s failed because %s cannot be a NULL pointer.", __func__, "ipcEventHandle");
    return RT_ERROR_INVALID_VALUE;
}

// 整改后 (删除上报，改为仅日志):
if (ipcEventHandle == nullptr) {
    RT_LOG_ERROR("ipcEventHandle is nullptr in %s. This should not happen as upper layer has checked.", __func__);
    return RT_ERROR_INVALID_VALUE;
}
```

**理由**: 
- 符合 Skill 规范：防御性编程不重复上报结构化错误
- 上层已拦截，理论上不应出现
- 第一现场在上层，下层不应重复上报

#### 整改2: 特性检查分层优化（建议）

**现状**: 
- 上层检查芯片特性 `RT_FEATURE_IPC_EVENT`
- 下层检查驱动特性 `FEATURE_SVM_VMM_NORMAL_GRANULARITY`

**建议**: 在上层统一检查所有特性，避免分散检查
```cpp
// 建议：在 ApiErrorDecorator::EventCreateEx 统一检查
if (flag == RT_EVENT_IPC) {
    // 检查芯片特性
    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RT_FEATURE_IPC_EVENT)) {
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }
    // 检查驱动特性（可选，如果驱动特性检查轻量）
    if (!NpuDriver::CheckIsSupportFeature(curCtx->Device_()->Id_(), FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
        REPORT_INPUT_ERROR("EE1005", "The current system or device does not support %s.", "IpcEvent");
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }
}
```

**优点**:
- 用户错误统一在上层上报，符合"第一现场"原则
- 减少下层重复检查
- 提升性能（避免下层多次调用驱动检查接口）

**缺点**:
- 需要上层获取 Device 信息（可能需要修改调用链）

**权衡**: 当前分层检查也合理，上层检查芯片特性（轻量），下层检查驱动特性（需要 Device 信息），整改优先级：**低**

#### 整改3: 驱动接口错误语法整改（所有驱动接口）

**整改范围**: 所有 `COND_RETURN_ERROR_MSG_INNER` 的驱动接口错误

**整改示例**:
```cpp
// Line 38-39 原代码:
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "ipc event setup failed. Reason: ReserveMemAddress failed, error=%#x.", static_cast<uint32_t>(error));

// 整改后:
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to setup ipc event. Reason: ReserveMemAddress failed, error=%#x.", static_cast<uint32_t>(error));
```

**整改规则**:
- 语法："xxx failed" → "Failed to xxx"（符合英文规范）
- 保持：`COND_RETURN_ERROR_MSG_INNER`（内部错误不上报结构化错误）

---

## 四、调用链遗漏分析

### 4.1 上游调用链检查

**已检查的上游调用**:
1. ✅ `rtEventCreateExWithFlag` → `ApiErrorDecorator::EventCreateEx`
2. ✅ `rtIpcGetEventHandle` → `ApiErrorDecorator::IpcGetEventHandle`
3. ✅ `rtIpcOpenEventHandle` → `ApiErrorDecorator::IpcOpenEventHandle`
4. ✅ `rtEventRecord` → `ApiErrorDecorator::EventRecord`
5. ✅ `rtEventWait` → `ApiImpl::EventWait`

**结论**: 已覆盖所有上游调用链，未发现遗漏的拦截点

### 4.2 下游调用链检查

**下游驱动接口调用**:
- ✅ `NpuDriver::ReserveMemAddress`
- ✅ `NpuDriver::MallocPhysical`
- ✅ `NpuDriver::MapMem`
- ✅ `NpuDriver::ExportToShareableHandle`
- ✅ `NpuDriver::ImportFromShareableHandle`
- ✅ `NpuDriver::SetMemShareHandleDisablePidVerify`

**下游内部函数调用**:
- ✅ `IpcVaAndPaOperation`
- ✅ `IpcHandleAllocAndExport`
- ✅ `IpcHandleAllocAndImport`
- ✅ `IpcMemHandleImport`
- ✅ `EnableP2PForIpc`
- ✅ `MemWriteValueTaskInit`
- ✅ `MemWaitValueTaskInit`

**结论**: 已覆盖所有下游调用，所有内部错误均使用 `COND_RETURN_ERROR_MSG_INNER`，符合规范

---

## 五、整改验收Checklist

### 5.1 错误码与上报检查

| 检查项 | 状态 | 说明 |
|--------|------|------|
| 用户错误使用 EE1001-EE1020 | ✅ 通过 | EE1004、EE1005 使用正确 |
| 内部错误使用 EE9000-EE9999 或仅日志 | ✅ 通过 | 驱动接口错误使用 `COND_RETURN_ERROR_MSG_INNER`（仅日志） |
| 用户错误使用 `REPORT_INPUT_ERROR` | ✅ 通过 | EE1004、EE1005 使用正确 |
| 内部错误使用 `REPORT_INNER_ERROR` 或仅日志 | ✅ 通过 | 驱动接口错误仅日志不上报 |
| 用户错误指导自闭环 | ✅ 通过 | EE1005 提示"系统/设备不支持 IpcEvent" |
| 错误码选择正确 | ⚠️ 需整改 | Line 355-358 重复上报 EE1004 |
| Arglist参数匹配 | ✅ 通过 | EE1004、EE1005 Arglist 符合 error_code.json |
| 不重复上报结构化错误 | ⚠️ 需整改 | Line 355-358 与上层重复上报 |

### 5.2 业务逻辑检查

| 检查项 | 状态 | 说明 |
|--------|------|------|
| 不整改 RT_LOG_ERROR 等普通日志 | ✅ 通过 | 未修改日志宏 |
| 不修改返回值 | ✅ 通过 | 返回值保持 RT_ERROR_INVALID_VALUE 等 |
| 不修改日志级别 | ✅ 通过 | 未修改 RT_LOG 级别 |

### 5.3 特殊场景检查

| 检查项 | 状态 | 说明 |
|--------|------|------|
| memcpy_s 安全函数处理 | ✅ 通过 | Line 232、251 使用内部参数，无用户参数 |
| new/malloc 失败处理 | ✅ 通过 | api_impl.cc:461 使用 EE1013 |
| 防御性编程处理 | ⚠️ 需整改 | Line 355-358 应改为仅日志 |
| 第一现场打印错误日志 | ✅ 通过 | 驱动接口错误第一现场打印日志 |

---

## 六、最终整改方案总结

### 6.1 高优先级整改（必须）

**整改项1**: 删除 Line 355-358 的结构化错误上报
- **位置**: `IpcEvent::IpcOpenEventHandle()` ipc_event.cc:355-358
- **原因**: 上层已拦截空指针，重复上报违反"第一现场"原则
- **整改**: 改为 `RT_LOG_ERROR` 仅打印日志

### 6.2 中优先级整改（建议）

**整改项2**: 驱动接口错误语法整改
- **位置**: 所有 `COND_RETURN_ERROR_MSG_INNER`（Line 38-39, 50-51, 59-60, 73-74, 等）
- **整改**: "ipc event xxx failed" → "Failed to xxx ipc event"
- **影响**: 仅改语法，不改业务逻辑

### 6.3 低优先级整改（可选）

**整改项3**: 特性检查分层优化
- **位置**: 上层 `ApiErrorDecorator::EventCreateEx`
- **建议**: 统一检查所有特性（芯片 + 驱动）
- **权衡**: 当前分层检查合理，整改优先级低

---

## 七、附录

### 7.1 特性检查对比表

| 特性名称 | 检查位置 | 检查层级 | 检查内容 | 检查时机 |
|---------|---------|---------|---------|---------|
| `RT_FEATURE_IPC_EVENT` | api_error.cc:1219<br/>api_c_standard_soc.cc:1324 | 上层（API层） | 芯片是否支持 IPC Event 功能 | 创建 IpcEvent 时 |
| `FEATURE_SVM_VMM_NORMAL_GRANULARITY` | ipc_event.cc:166, 227, 344 | 下层（实现层） | 驱动是否支持 VMM 内存分配粒度 | Setup/GetHandle/OpenHandle 时 |

### 7.2 错误码定义参考

**EE1004 - 空指针+函数失败**
```json
{
  "EE1004": {
    "description": "%s failed because %s cannot be a NULL pointer.",
    "arglist": ["func", "param"]
  }
}
```

**EE1005 - 系统/设备不支持**
```json
{
  "EE1005": {
    "description": "The current system or device does not support %s.",
    "arglist": ["func"]
  }
}
```

### 7.3 相关文件路径

- `src/runtime/core/src/event/ipc_event.cc` - IpcEvent 实现
- `src/runtime/core/inc/event/ipc_event.hpp` - IpcEvent 头文件
- `src/runtime/core/src/api_impl/api_impl.cc` - ApiImpl 实现
- `src/runtime/core/src/api_impl/api_error.cc` - ApiErrorDecorator 实现
- `src/runtime/api/api_c.cc` - C API 实现
- `src/runtime/api/api_c_standard_soc.cc` - Standard SOC API 实现
- `src/dfx/error_manager/error_code.json` - 错误码定义

---

## 八、结论

本次深度分析发现：

1. **特性检查分层合理**: 芯片特性在上层检查，驱动特性在下层检查，符合分层设计原则
2. **存在一处重复上报**: `IpcOpenEventHandle()` Line 355-358 与上层重复上报 EE1004，需整改
3. **防御性编程处理正确**: `ReleaseDrvResource()` Line 665-666 仅打印日志不上报，符合规范
4. **内部错误处理规范**: 所有驱动接口错误使用 `COND_RETURN_ERROR_MSG_INNER`（仅日志），符合规范
5. **语法整改**: 需统一整改驱动接口错误日志语法（"Failed to..."句式）

**整改优先级**:
- **高优先级**: Line 355-358 重复上报（影响用户体验，必须整改）
- **中优先级**: 驱动接口错误语法整改（提升日志规范性）
- **低优先级**: 特性检查分层优化（可选，当前设计合理）

---

**分析完成日期**: 2026-05-08  
**分析工具**: runtime-errmsg-rectification skill  
**分析深度**: 全调用链深度分析（上游 + 下游）  
**整改建议**: 1个高优先级 + 6个语法整改