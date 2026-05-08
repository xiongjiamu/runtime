# 用户错误码 vs 内部错误码判断框架

## 核心原则

**用户错误码（EE1001-EE1020）**：用户可感知、可处理，上报ERRMSG  
**内部错误码（无ERRMSG上报）**：用户不可感知、不可处理，仅日志  

---

## 判断框架（5步法）

### Step 1: 参数来源判断

| 参数来源 | 判断 | 错误码类型 |
|---------|------|-----------|
| **用户直接传入** | 用户参数 | 用户错误码（上报） |
| **Runtime内部生成** | 内部参数 | 内部错误（不上报） |
| **系统资源分配** | 内部对象 | 内部错误（不上报） |

**示例**：
```cpp
// 用户参数 → 用户错误码
rtError_t rtEventRecord(rtEvent_t evt, rtStream_t stm) {
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);  // evt是用户传入 → 上报EE1004
}

// 内部参数 → 内部错误（不上报）
rtError_t AllocTaskInfo(Stream* stm) {
    int32_t streamId = stm->Id_();  // streamId是内部生成
    if (streamId < 0) {
        RT_LOG_ERROR("Invalid streamId. This should not happen.");  // 仅日志不上报
    }
}
```

---

### Step 2: 用户可感知判断

| 用户可感知性 | 判断 | 错误码类型 |
|-------------|------|-----------|
| **用户直接调用** | 用户可感知 | 用户错误码（上报） |
| **用户间接调用** | 用户可感知 | 用户错误码（上报） |
| **内部调用** | 用户不可感知 | 内部错误（不上报） |

**调用链分析**：
```
用户API调用链：
用户API: rtEventRecord(evt, stm)
  ↓
Api层: Api::EventRecord()
  ↓
Event层: Event::Record()
  ↓
内部函数: IpcOpenEventHandle() ← 用户可感知（间接调用）

内部调用链：
Runtime内部: Stream创建 → AllocTaskInfo(streamId)
  ↓
参数来源: streamId = stm->Id_() ← 用户不可感知（内部调用）
```

**关键点**：
- 用户调用链 → 用户可感知 → 用户错误码
- 内部调用链 → 用户不可感知 → 内部错误

---

### Step 3: 用户可处理判断

| 用户可处理性 | 判断 | 错误码类型 |
|-------------|------|-----------|
| **用户可修正参数** | 用户可处理 | 用户错误码（上报） |
| **用户可调整资源** | 用户可处理 | 用户错误码（上报） |
| **用户可升级驱动** | 用户可处理 | 用户错误码（上报） |
| **用户无法处理** | 用户不可处理 | 内部错误（不上报） |

**示例**：
```cpp
// 用户可处理 → 用户错误码
if (evt == nullptr) {
    REPORT_INPUT_ERROR("EE1004", "evt cannot be null.");  // 用户可修正参数
}

if (memory_size > MAX_MEMORY) {
    REPORT_INPUT_ERROR("EE1003", "memory_size exceeds limit.");  // 用户可调整资源
}

// 用户无法处理 → 内部错误（不上报）
if (streamId < 0) {
    RT_LOG_ERROR("Invalid streamId. This should not happen.");  // 用户无法处理内部ID
}
```

---

### Step 4: 上层拦截判断

| 上层拦截情况 | 判断 | 错误码类型 |
|-------------|------|-----------|
| **上层未拦截** | 第一现场 | 用户错误码（上报） |
| **上层已拦截** | 重复检查 | 内部错误（不上报） |

**调用链分析**：
```cpp
// 上层已拦截 → 删除重复上报
// api_error_standard_soc.cc:447
rtError_t ApiErrorDecorator::IpcOpenEventHandle(...) {
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);  // 上层已上报EE1004
    return impl_->IpcOpenEventHandle(...);
}

// ipc_event.cc:355（整改前）
rtError_t IpcOpenEventHandle(...) {
    if (ipcEventHandle == nullptr) {
        REPORT_INPUT_ERROR("EE1004", ...);  // 重复上报 ❌
    }
}

// ipc_event.cc:355（整改后）
rtError_t IpcOpenEventHandle(...) {
    if (ipcEventHandle == nullptr) {
        RT_LOG_ERROR("This should not happen as upper layer has checked.");  // 仅日志不上报 ✅
    }
}
```

---

### Step 5: 防御性编程判断

| 场景类型 | 判断 | 错误码类型 |
|---------|------|-----------|
| **理论上会出现** | 用户错误场景 | 用户错误码（上报） |
| **理论上不应出现** | 防御性编程 | 内部错误（不上报） |

**示例**：
```cpp
// 理论上会出现 → 用户错误码
if (evt == nullptr) {
    REPORT_INPUT_ERROR("EE1004", ...);  // 用户可能传空指针
}

// 理论上不应出现 → 仅日志不上报
if (this == nullptr) {
    RT_LOG_ERROR("this pointer is null. This should not happen.");  // 对象已构造，理论上不应为null
}

if (spmAllocator_ == nullptr) {
    RT_LOG_ERROR("spmAllocator_ is null. Init() should initialize it.");  // 内部初始化，理论上不应失败
}
```

---

## 判断矩阵（综合判断）

| 参数来源 | 用户可感知 | 用户可处理 | 上层拦截 | 理论上出现 | **错误码类型** |
|---------|-----------|-----------|---------|-----------|--------------|
| 用户传入 | 可感知 | 可处理 | 未拦截 | 会出现 | **用户错误码（上报）** |
| 内部生成 | 不可感知 | 不可处理 | - | 不应出现 | **内部错误（不上报）** |
| 内部对象 | 不可感知 | 不可处理 | - | 不应出现 | **内部错误（不上报）** |
| 用户传入 | 可感知 | 可处理 | **已拦截** | 会出现 | **内部错误（不上报）** |
| 驱动接口 | 可感知 | 可处理 | 未拦截 | 会出现 | **用户错误码（上报）** |

---

## 典型场景分类

### 场景A：用户空指针 → 用户错误码

```cpp
rtError_t rtEventRecord(rtEvent_t evt, rtStream_t stm) {
    // 参数来源: 用户传入
    // 用户可感知: 直接调用
    // 用户可处理: 修正参数
    // 上层拦截: 未拦截
    // 理论上会出现: 用户可能传空指针
    
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);  // ✅ 上报EE1004
}
```

**判断**：
- ✅ 用户参数（用户传入）
- ✅ 用户可感知（直接调用）
- ✅ 用户可处理（修正参数）
- ✅ 第一现场（未拦截）
- ✅ 会出现（用户可能传空）
- **结论：用户错误码（上报EE1004）**

---

### 场景B：内部参数范围 → 仅日志不上报

```cpp
rtError_t AllocTaskInfo(Stream* stm) {
    int32_t streamId = stm->Id_();
    
    // 参数来源: Runtime内部生成
    // 用户可感知: 间接调用，不可感知
    // 用户可处理: 无法处理
    // 上层拦截: 无拦截
    // 理论上不应出现: Stream创建时已分配有效ID
    
    if (streamId < 0) {
        RT_LOG_ERROR("Invalid streamId=%d. This should not happen.", streamId);  // ✅ 仅日志不上报
    }
}
```

**判断**：
- ❌ 内部参数（stm->Id_()）
- ❌ 用户不可感知（内部调用）
- ❌ 用户不可处理（无法修改内部ID）
- ✅ 理论上不应出现（Stream已分配ID）
- **结论：内部错误（仅日志不上报）**

---

### 场景C：重复上报 → 删除上报

```cpp
// 上层：api_error_standard_soc.cc:447
rtError_t ApiErrorDecorator::IpcOpenEventHandle(...) {
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);  // 已上报EE1004
    return impl_->IpcOpenEventHandle(...);
}

// 下层：ipc_event.cc:355（整改后）
rtError_t IpcOpenEventHandle(...) {
    // 参数来源: 从event对象获取（非用户直接传入）
    // 用户可感知: 间接可感知，但上层已上报
    // 上层拦截: 已拦截
    
    if (ipcEventHandle == nullptr) {
        RT_LOG_ERROR("This should not happen as upper layer has checked.");  // ✅ 仅日志不上报
    }
}
```

**判断**：
- ❌ 非用户直接传入（从event获取）
- ✅ 上层已拦截（api_error_standard_soc.cc:447）
- ✅ 防御性编程（理论上不应出现）
- **结论：删除重复上报（仅日志不上报）**

---

### 场景D：驱动特性不支持 → 用户错误码

```cpp
rtError_t IpcOpenEventHandle(...) {
    // 参数来源: 驱动特性（用户可感知）
    // 用户可感知: IPC Event功能失败
    // 用户可处理: 升级驱动
    // 上层未拦截: 未拦截
    // 理论上会出现: 驱动版本可能不支持
    
    if (!Device::FeatureIsSupport(FEATURE_SVM_VMM_NORMAL_GRANULARITY)) {
        RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005, 
            "The current system or device does not support ipc event.");  // ✅ 上报EE1005
    }
}
```

**判断**：
- ✅ 用户可感知（IPC Event失败）
- ✅ 用户可处理（升级驱动）
- ✅ 第一现场（未拦截）
- ✅ 会出现（驱动可能不支持）
- **结论：用户错误码（上报EE1005）**

---

### 场景E：内存分配失败 → 用户错误码

```cpp
rtError_t SpmPool::Init(...) {
    spmAllocator_ = new SpmAllocator();
    
    // 参数来源: new内存分配
    // 用户可感知: SPM Pool初始化失败
    // 用户可处理: 释放内存
    // 上层未拦截: 未拦截
    // 理论上会出现: 内存可能不足
    
    if (spmAllocator_ == nullptr) {
        NULL_PTR_RETURN_MSG_OUTER(spmAllocator_, RT_ERROR_MEMORY_ALLOCATION);  // ✅ 上报EE1013
    }
}
```

**判断**：
- ✅ 用户可感知（Pool初始化失败）
- ✅ 用户可处理（释放内存）
- ✅ 第一现场（未拦截）
- ✅ 会出现（内存可能不足）
- **结论：用户错误码（上报EE1013）**

---

### 场景F：驱动接口失败 → 用户错误码（争议）

```cpp
rtError_t IpcOpenEventHandle(...) {
    rtError_t error = NpuDriver::ReserveMemAddress(...);
    
    // 参数来源: 驱动接口
    // 用户可感知: IPC Event初始化失败
    // 用户可处理: 联系技术支持（有争议）
    // 上层未拦截: 未拦截
    // 理论上会出现: 驱动接口可能失败
    
    if (error != RT_ERROR_NONE) {
        // 争议点：驱动接口失败是否应上报用户错误码？
        // 方案1: 仅日志不上报（当前方案）
        RT_LOG_ERROR("Failed to setup ipc event. error=%#x.", error);
        
        // 方案2: 上报用户错误码（新增EE1022）
        REPORT_INPUT_ERROR("EE1022", 
            "%s failed. Driver interface %s failed.", "Setup ipc event", "ReserveMemAddress");
    }
}
```

**判断**：
- ✅ 用户可感知（IPC Event失败）
- ⚠️ 用户可处理（联系支持，有争议）
- ✅ 第一现场（未拦截）
- ✅ 会出现（驱动可能失败）
- **结论：建议新增EE1022（用户错误码）**

---

## 整改规范总结

### 用户错误码上报条件（必须同时满足）

1. ✅ **参数来源是用户**（用户直接传入或用户可感知的资源）
2. ✅ **用户可感知**（直接或间接调用，功能失败）
3. ✅ **用户可处理**（修正参数、调整资源、升级驱动、联系支持）
4. ✅ **第一现场**（上层未拦截）
5. ✅ **理论上会出现**（不是防御性编程）

**上报方式**：
- 使用 `_MSG_OUTER` 宏（如 `REPORT_INPUT_ERROR`、`COND_RETURN_AND_MSG_OUTER`）
- 自动上报ERRMSG

---

### 内部错误不上报条件（满足任一）

1. ❌ **参数来源是内部**（Runtime内部生成、内部对象）
2. ❌ **用户不可感知**（内部调用、间接影响）
3. ❌ **用户不可处理**（无法修正、无法调整）
4. ❌ **上层已拦截**（重复检查）
5. ❌ **理论上不应出现**（防御性编程）

**上报方式**：
- 使用非 `_MSG` 宏（如 `RT_LOG_ERROR`）
- 仅日志不上报ERRMSG

---

## 关键判断技巧

### 1. 参数来源追踪

**方法**：
```cpp
// 追踪参数定义
int32_t streamId = stm->Id_();  // 搜索 stm->Id_() 的定义

// 找到 Stream::Id_()
int32_t Stream::Id_() {
    return streamId_;  // 内部变量，非用户传入
}
```

**结论**：streamId是内部生成 → 内部错误

---

### 2. 调用链追踪

**方法**：
```cpp
// grep搜索调用者
grep -r "AllocTaskInfo" src/runtime

// 发现调用者
Stream::Stream(...) → AllocTaskInfo(stm)  // 内部调用
```

**结论**：内部调用链 → 用户不可感知 → 内部错误

---

### 3. 上层拦截检查

**方法**：
```cpp
// grep搜索上层调用
grep -r "IpcOpenEventHandle" src/runtime

// 发现上层检查
api_error_standard_soc.cc:447 → NULL_PTR_RETURN_MSG_OUTER(event)  // 上层已拦截
```

**结论**：上层已拦截 → 删除重复上报

---

### 4. 理论出现判断

**方法**：
```cpp
// 分析对象生命周期
SpmPool::Init() → spmAllocator_ = new SpmAllocator()  // 对象已构造

// 分析检查时机
if (spmAllocator_ == nullptr)  // 检查构造后的对象
```

**结论**：对象已构造，理论上不应为null → 防御性编程 → 仅日志不上报

---

## 整改验收清单

### 用户错误码验收

- [ ] 参数来源是用户（用户传入或用户可感知）
- [ ] 用户可感知（功能失败）
- [ ] 用户可处理（可修正、可调整、可升级）
- [ ] 第一现场（上层未拦截）
- [ ] 理论上会出现（不是防御性编程）
- [ ] 使用 `_MSG_OUTER` 宏上报ERRMSG

---

### 内部错误验收

- [ ] 参数来源是内部（Runtime生成、内部对象）
- [ ] 用户不可感知（内部调用）
- [ ] 用户不可处理（无法修正）
- [ ] 上层已拦截（重复检查）
- [ ] 理论上不应出现（防御性编程）
- [ ] 使用非 `_MSG` 宏（仅日志不上报）

---

## 参考资料

- `D:\runtime\.claude\skills\runtime-errmsg-rectification\SKILL.md` - 整改规范（21项检查清单）
- `D:\runtime\src\dfx\error_manager\error_code.json` - 错误码定义（EE1001-EE1020）
- `D:\runtime\深度整改完成总结.md` - 深度整改总结（4处关键整改）
- `D:\runtime\需要新增错误码的场景分析.md` - 错误码新增建议
- `D:\runtime\ipc_event深度分析_调用链.md` - IPC Event调用链分析
- `D:\runtime\pool深度分析_调用链.md` - Pool目录调用链分析