# Runtime 错误信息整改变更记录

## 整改日期
2026-05-13

## 整改范围
本次整改遵循 Runtime 错误信息整改规范（EE系列错误码），仅整改错误上报内容，不改业务逻辑。

---

## 1. api_impl_soma.cc

### 1.1 MemPoolMallocAsync
**整改内容**：
- 将 `COND_RETURN_ERROR` 改为 `NULL_PTR_RETURN_MSG_OUTER`（空指针检查）
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INVALID_CONTEXT`（上下文检查）
- 将 `COND_RETURN_ERROR` 改为 `ERROR_RETURN_MSG_INNER`（内部错误上报）

**整改后代码**：
```cpp
rtError_t ApiImplSoma::MemPoolMallocAsync(void ** const devPtr, const uint64_t size, const rtMemPool_t memPoolId, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(devPtr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(memPoolId, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_STREAM_NULL);
    COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != Runtime::Instance()->CurrentContext(), RT_ERROR_STREAM_CONTEXT,
        "stream " + std::to_string(stm->Id_()));
    ...
    ERROR_RETURN_MSG_INNER(error, "Failed to allocate memory from pool, stream_id=%d, retCode=%#x.", streamId, static_cast<uint32_t>(error));
}
```

### 1.2 MemPoolFreeAsync
**整改内容**：
- 同上，参数检查使用 `NULL_PTR_RETURN_MSG_OUTER`
- 上下文检查使用 `COND_RETURN_AND_MSG_INVALID_CONTEXT`
- 内存释放失败使用 `ERROR_RETURN_MSG_INNER`

### 1.3 SomaAicpuKernelLaunch
**整改内容**：
- 将 `COND_RETURN_ERROR` 改为 `ERROR_RETURN_MSG_INNER`
- 日志格式改为 "Failed to..." 句式

---

## 2. api_impl_capture_event.cc

### 2.1 GetCaptureEvent
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志格式改为 "Failed to..." 句式
- 添加 retCode 打印

**整改后代码**：
```cpp
Stream *captureStm = stm->GetCaptureStream();
COND_RETURN_AND_MSG_INNER((captureStm == nullptr), RT_ERROR_STREAM_NULL,
    "Failed to get capture stream, stream_id=%d, event_id=[%d->%d].",
    stm->Id_(), evt->EventId_(), eventId);

Model* mdl = captureStm->Model_();
COND_RETURN_AND_MSG_INNER((mdl == nullptr), RT_ERROR_MODEL_NULL,
    "Failed to get capture model, stream_id=[%d->%d], event_id=[%d->%d].",
    stm->Id_(), captureStm->Id_(), evt->EventId_(), eventId);

COND_RETURN_AND_MSG_INNER((error != RT_ERROR_NONE || newEvent == nullptr), error,
    "Failed to create capture event, stream_id=[%d->%d], event_id=[%d->%d], retCode=%#x.",
    stm->Id_(), captureStm->Id_(), evt->EventId_(), eventId, static_cast<uint32_t>(error));
```

### 2.2 CaptureEventWait
**整改内容**：
- 所有错误日志改为 "Failed to..." 句式
- 添加 retCode 打印

### 2.3 CaptureEventRecord
**整改内容**：
- 同上整改

### 2.4 CaptureEventReset
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志改为 "Failed to reset capture event..."

---

## 3. api_impl.cc

### 3.1 LoopMemcpyAsync
**整改内容**：
- 将 `ERROR_RETURN` 改为 `ERROR_RETURN_MSG_INNER`
- 将 `COND_RETURN_ERROR` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志格式改为 "Failed to..."

**整改后代码**：
```cpp
error = StreamSynchronize(curStm, -1);
ERROR_RETURN_MSG_INNER(error, "Failed to synchronize stream for unregistered memory copy, stream_id=%d, retCode=%#x.", curStm->Id_(), static_cast<uint32_t>(error));

COND_RETURN_AND_MSG_INNER((error != RT_ERROR_NONE) && (error != RT_ERROR_DRV_NOT_SUPPORT), error,
    "Failed to copy memory asynchronously, count=%" PRIu64 ", kind=%d, retCode=%#x.", sizes[i], kind, static_cast<uint32_t>(error));
```

### 3.2 StreamClear
**整改内容**：
- 日志格式改为 "Failed to clear stream because..."

**整改后代码**：
```cpp
if (!dev->IsStarsPlatform()) {
    RT_LOG(RT_LOG_ERROR, "Failed to clear stream because StreamClear is only supported on stars platform.");
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005);
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}

if (!dev->CheckFeatureSupport(TS_FEATURE_MC2_ENHANCE)) {
    RT_LOG(RT_LOG_ERROR, "Failed to clear stream because tsch version does not support this feature.");
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}
```

### 3.3 ContextDestroy
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志格式改为 "Failed to destroy context because..."

**整改后代码**：
```cpp
rtError_t ApiImpl::ContextDestroy(Context * const inCtx)
{
    CHECK_CONTEXT_VALID_WITH_RETURN(inCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_AND_MSG_INNER(inCtx->IsPrimary(), RT_ERROR_CONTEXT_NULL,
        "Failed to destroy context because it is the primary context.");
    COND_RETURN_AND_MSG_INNER(!inCtx->TearDownIsCanExecute(), RT_ERROR_CONTEXT_DEL,
        "Failed to destroy context because it is being destroyed.");
    ...
    RT_LOG(RT_LOG_ERROR, "Failed to destroy context because TearDown failed, retCode=%#x", static_cast<uint32_t>(error));
}
```

### 3.4 LabelListCpy
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志格式改为 "Failed to copy label list because..."

**整改后代码**：
```cpp
const Model *mdl = stm->Model_();
COND_RETURN_AND_MSG_INNER(mdl == nullptr, RT_ERROR_STREAM_MODEL,
    "Failed to copy label list because stream is not in model, stream_id=%d.", stm->Id_());
```

### 3.5 SetOpExecuteTimeOutV2 & GetOpTimeOutInterval
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`
- 日志格式改为 "Failed to..." 并添加解决建议

**整改后代码**：
```cpp
// GetOpTimeOutInterval
COND_RETURN_AND_MSG_INNER((timeoutCfg.isInit == false), RT_ERROR_DEVICE_RETAIN,
    "Failed to get op timeout interval because device is not initialized. Call rtSetDevice first.");

// SetOpExecuteTimeOutV2
COND_RETURN_AND_MSG_INNER((timeoutCfg.isInit == false), RT_ERROR_DEVICE_RETAIN,
    "Failed to set op execute timeout because device is not initialized. Call rtSetDevice first.");

ERROR_RETURN_MSG_INNER(error, "Failed to set op execute timeout, retCode=%#x.", static_cast<uint32_t>(error));
```

### 3.6 TaskSetParams & TaskReset
**整改内容**：EE1001 改为其他错误码
- TaskSetParams: EE1001 → EE1018
- TaskReset: EE1001 → EE1017

**整改后代码**：
```cpp
// TaskSetParams - event task
RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, __func__, "Event task parameters cannot be updated");

// TaskReset - RT_TASK_DEFAULT check
COND_RETURN_AND_MSG_OUTER((taskType == RT_TASK_DEFAULT), RT_ERROR_INVALID_VALUE,
    ErrorCode::EE1017, __func__, "taskType", "Current task type is RT_TASK_DEFAULT which cannot be reset");
```

---

## 4. api_error.cc

### 4.1 CheckMemcpyAttribute
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_INNER`（内部错误）
- 将用户参数错误改为 `COND_RETURN_AND_MSG_OUTER`（用户错误，EE1011）

**整改后代码**：
```cpp
rtError_t error = impl_->PtrGetAttributes(dst, &destAttributes);
COND_RETURN_AND_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to get dst pointer attributes, retCode=%#x.", static_cast<uint32_t>(error));

error = impl_->PtrGetAttributes(src, &srcAttributes);
COND_RETURN_AND_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to get src pointer attributes, retCode=%#x.", static_cast<uint32_t>(error));

COND_RETURN_AND_MSG_OUTER((((kind == RT_MEMCPY_KIND_INNER_DEVICE_TO_DEVICE) &&
    (destAttributes.location.id != srcAttributes.location.id)) || 
    ((kind == RT_MEMCPY_KIND_INTER_DEVICE_TO_DEVICE) && (destAttributes.location.id == srcAttributes.location.id))),
    RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, std::to_string(static_cast<uint32_t>(kind)).c_str(), "kind",
    "DstAddr and srcAddr do not match with the kind. dstAddr DeviceId=" + std::to_string(destAttributes.location.id) +
    ", srcAddr DeviceId=" + std::to_string(srcAttributes.location.id));
```

### 4.2 SetMemcpyDesc
**整改内容**：
- 内部错误使用 `COND_RETURN_AND_MSG_INNER`
- 用户参数错误使用 `COND_RETURN_AND_MSG_OUTER`（EE1017）

**整改后代码**：
```cpp
rtError_t error = impl_->PtrGetAttributes(desc, &descAttributes);
COND_RETURN_AND_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to get desc pointer attributes, retCode=%#x.", static_cast<uint32_t>(error));

COND_RETURN_AND_MSG_OUTER(descAttributes.location.type != RT_MEMORY_LOC_DEVICE,
    RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, __func__, "desc",
    "Desc address type is invalid. Expected: RT_MEMORY_LOC_DEVICE, actual type=" + std::to_string(descAttributes.location.type));

error = impl_->SetMemcpyDesc(desc, srcAddr, dstAddr, count, kind, config);
ERROR_RETURN_MSG_INNER(error, "Failed to set memcpy desc, retCode=%#x.", static_cast<uint32_t>(error));
```

### 4.3 MemcpyAsyncWithDesc
**整改内容**：
- 内部错误使用 `COND_RETURN_AND_MSG_INNER`
- 用户错误使用 `COND_RETURN_AND_MSG_OUTER`（EE1017）

**整改后代码**：
```cpp
const rtError_t error = impl_->PtrGetAttributes(desc, &descAttributes);
COND_RETURN_AND_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to get desc pointer attributes, retCode=%#x.", static_cast<uint32_t>(error));
COND_RETURN_AND_MSG_OUTER(descAttributes.location.type != RT_MEMORY_LOC_DEVICE, RT_ERROR_INVALID_VALUE,
    ErrorCode::EE1017, __func__, "desc",
    "Desc address type is invalid. Expected: RT_MEMORY_LOC_DEVICE, actual type=" + std::to_string(descAttributes.location.type));
```

### 4.4 ModelSetExtId
**整改内容**：
- 将 `COND_RETURN_ERROR_MSG_INNER` 改为 `COND_RETURN_AND_MSG_OUTER`（用户错误，EE1006）

**整改后代码**：
```cpp
rtError_t ApiErrorDecorator::ModelSetExtId(Model * const mdl, const uint32_t extId)
{
    NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE,
        ErrorCode::EE1006, __func__, "ACL Graph mode");

    return impl_->ModelSetExtId(mdl, extId);
}
```

---

## 5. spm_pool.cc

### 5.1 FreeSPM
**整改内容**：EE1001 改为 EE1017

**整改后代码**：
```cpp
rtError_t SpmPool::FreeSPM(const void * const dptr)
{
    NULL_PTR_RETURN_MSG_OUTER(spmAllocator_, RT_ERROR_POOL_RESOURCE);
    const int32_t id = spmAllocator_->GetIdByItem(dptr);
    COND_RETURN_AND_MSG_OUTER(id < 0, RT_ERROR_POOL_RESOURCE, ErrorCode::EE1017, __func__, "dptr",
        "The address is not allocated from SPM pool. Please ensure the address was allocated using AllocSPM.");
}
```

---

## 6. api_c_standard_soc.cc

### 6.1 rtStreamCreateWithFlagsExternal
**整改内容**：EE1001 改为 EE1011

**整改后代码**：
```cpp
COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER((priority != RT_STREAM_GREATEST_PRIORITY) && 
    (!IS_SUPPORT_CHIP_FEATURE(chipType, RtOptionalFeatureType::RT_FEATURE_STREAM_CREATE_PRIORITY_GREATEST)),
    RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, std::to_string(priority).c_str(), "priority",
    "The priority can be set to RT_STREAM_GREATEST_PRIORITY only when chipType is " + std::to_string(CHIP_DC) +
    ". The actual chipType is " + std::to_string(chipType));
```

---

## 整改统计

| 文件 | 整改接口数 | 主要整改内容 |
|------|-----------|-------------|
| api_impl_soma.cc | 3 | 参数检查、内部错误上报 |
| api_impl_capture_event.cc | 4 | 内部错误日志格式 |
| api_impl.cc | 6 | 内部错误日志格式、EE1001整改 |
| api_error.cc | 4 | 用户/内部错误分类、EE1011/EE1017使用 |
| spm_pool.cc | 1 | EE1001→EE1017 |
| api_c_standard_soc.cc | 1 | EE1001→EE1011 |

**总计**：19个接口整改

---

## 整改原则总结

1. **用户错误 → `COND_RETURN_AND_MSG_OUTER` + EE1001-EE1020**
   - 参数非法使用 EE1011（参数非法+Reason）
   - 参数期望值使用 EE1003（参数非法+期望值）
   - 特性不支持使用 EE1006/EE1005
   - API序列错误使用 EE1018

2. **内部错误 → `COND_RETURN_AND_MSG_INNER`**
   - 内部函数调用失败
   - 资源获取失败（非用户参数导致）
   - 日志格式必须以 "Failed to..." 开头

3. **不整改项**
   - `RT_LOG_ERROR` 等普通日志
   - 返回值保持不变
   - 日志级别保持不变

4. **EE1001 整改优先级**
   - EE1001（兜底错误码）应优先改为具体错误码：
     - EE1003（参数非法+期望值）
     - EE1011（参数非法+Reason）
     - EE1017（参数非法+Reason，无value）
     - EE1018（API调用序列错误）