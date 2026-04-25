# api_impl.cc errmsg 修改汇总表（从 LabelListCpy 函数开始）

本文档整理了 `src/runtime/core/src/api_impl/api_impl.cc` 文件中从 `LabelListCpy` 函数开始的所有 errmsg 修改点。

---

## 修改汇总表

| 序号 | 函数名 | 修改前代码 | 修改措施 | 更新后代码 |
|------|--------|------------|----------|------------|
| 1 | LabelListCpy (context) | `COND_RETURN_ERROR_MSG_INNER(lbl[lbIdx]->Context_() != curCtx, RT_ERROR_LABEL_CONTEXT, "Label[%u] is not in current ctx.", lbIdx)` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(lbl[lbIdx]->Context_() != curCtx, RT_ERROR_LABEL_CONTEXT, "label[ " + std::to_string(lbIdx) + "]")` |
| 2 | LabelListCpy (stream null) | `COND_RETURN_ERROR_MSG_INNER(lbl[lbIdx]->Stream_() == nullptr, RT_ERROR_LABEL_STREAM, "Label[%u] not set to stream.", lbIdx)` | 从内部错误MSG_INNER变成外部错误EE1018，包含修复建议 | `COND_RETURN_AND_MSG_OUTER(lbl[lbIdx]->Stream_() == nullptr, RT_ERROR_LABEL_STREAM, ErrorCode::EE1018, __func__, "Label[lbIdx] is not associated with any stream. Call the rtSetLabel API...")` |
| 3 | LabelListCpy (model null) | `COND_RETURN_ERROR_MSG_INNER(lbl[lbIdx]->Stream_()->Model_() == nullptr, RT_ERROR_LABEL_MODEL, "Label[%u] not in model.", lbIdx)` | 从内部错误MSG_INNER变成外部错误EE1018，包含修复建议 | `COND_RETURN_AND_MSG_OUTER(lbl[lbIdx]->Stream_()->Model_() == nullptr, RT_ERROR_LABEL_MODEL, ErrorCode::EE1018, __func__, "Stream X associated with label[lbIdx] is not in model. Call rtLabelSet API...")` |
| 4 | LabelListCpy (model mismatch) | `COND_RETURN_ERROR_MSG_INNER(mdl->Id_() != modelId, RT_ERROR_LABEL_MODEL, "Label[%u] is not in same model, modelId=%u, error modelId=%u.", lbIdx, modelId, mdl->Id_())` | 从内部错误MSG_INNER变成外部错误EE1017，包含详细信息 | `COND_RETURN_AND_MSG_OUTER(mdl->Id_() != modelId, RT_ERROR_LABEL_MODEL, ErrorCode::EE1017, __func__, "label[lbIdx]", "stream associated with label[lbIdx] is not in same model as label[0]. stream belongs to model X, label[0] belongs to model Y")` |
| 5 | LabelCreateEx (stream context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Label create(extend) failed, stream is not in current ctx, stream_id=%d.", stm->Id_())` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 6 | LabelCreateEx (model context) | `COND_RETURN_ERROR_MSG_INNER((mdl != nullptr) && (mdl->Context_() != curCtx), RT_ERROR_MODEL_CONTEXT, "Model is not in current ctx")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT((mdl != nullptr) && (mdl->Context_() != curCtx), RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |
| 7 | SetGroup | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 8 | GetGroupCount | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 9 | GetGroupInfo | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 10 | NpuClearFloatStatus | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从COND_RETURN_ERROR变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 11 | NpuGetFloatStatus | 同上 | 同上 | 同上 |
| 12 | NpuClearFloatDebugStatus | 同上 | 同上 | 同上 |
| 13 | NpuGetFloatDebugStatus | 同上 | 同上 | 同上 |
| 14 | SetOpWaitTimeOut | `COND_RETURN_ERROR_MSG_INNER(rtInstance == nullptr, RT_ERROR_INSTANCE_NULL, "Runtime instance is null")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(rtInstance == nullptr, RT_ERROR_INSTANCE_NULL, "Runtime instance is null.")` |
| 15 | StarsTaskLaunch | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Stars task launch failed, stream is not in current ctx")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 16 | SyncGetDevMsg | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, stm == nullptr, RT_ERROR_STREAM_NEW, "new Stream failed.")` | 从MSG_CALL变成EE1013内存分配失败 | `COND_RETURN_AND_MSG_OUTER((stm == nullptr), RT_ERROR_STREAM_NEW, ErrorCode::EE1013, sizeof(Stream))` |
| 17 | QueryQueueInfo (inLen) | `COND_RETURN_ERROR(static_cast<size_t>(inLen) < sizeof(uint32_t), RT_ERROR_INVALID_VALUE, "[drv api] inputLen=%u(bytes) < %zu(bytes).", inLen, sizeof(uint32_t))` | 从COND_RETURN_ERROR变成EE1011参数错误，包含有效范围 | `COND_RETURN_AND_MSG_OUTER(inLen < sizeof(uint32_t), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, inLen, "inLen", "must be >= sizeof(uint32_t)")` |
| 18 | QueryQueueInfo (outLen) | 同上 | 同上 | 同上 |
| 19 | MemCopy2DSync | `COND_RETURN_ERROR(!curCtx->IsCaptureModeSupport(), RT_ERROR_STREAM_CAPTURE_MODE_NOT_SUPPORT, "capture mode info")` | 从手动日志变成CHECK_CAPTURE_MODE宏（EE1016） | `CHECK_CAPTURE_MODE_SUPPORT_AND_RETURN(curCtx)` |
| 20 | MemCopy2DAsync | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Memcpy2D async failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 21 | MemcpyHostTask (capture mode) | 同 MemCopy2DSync | 同上 | 同上 |
| 22 | MemcpyHostTask (hostTask alloc) | `NULL_PTR_RETURN_MSG(hostTask, RT_ERROR_INVALID_VALUE)` | 从内部MSG变成EE1013内存分配失败 | `COND_RETURN_AND_MSG_OUTER((hostTask == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, sizeof(HostTaskMemCpy))` |
| 23 | CmoTaskLaunch | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从COND_RETURN_ERROR变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 24 | CmoAddrTaskLaunch | 同上 | 同上 | 同上 |
| 25 | BarrierTaskLaunch | 同上 | 同上 | 同上 |
| 26 | SetStreamOverflowSwitch (mode) | `COND_RETURN_ERROR_MSG_INNER(overflowModel != SATURATION, RT_ERROR_FEATURE_NOT_SUPPORT, "overflow switch only support saturation mode(%d), current mode is %d.")` | 从内部错误MSG_INNER变成外部错误EE1006 | `COND_RETURN_AND_MSG_OUTER(overflowModel != SATURATION, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "only saturation mode supported, current mode")` |
| 27 | SetStreamOverflowSwitch (context) | `COND_RETURN_ERROR(targetStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 从COND_RETURN_ERROR变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(targetStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(targetStm->Id_()))` |
| 28 | GetStreamOverflowSwitch | 同上 | 同上 | 同上 |
| 29 | SetStreamTag | 同上 | 同上 | 同上 |
| 30 | GetStreamTag | 同上 | 同上 | 同上 |
| 31 | GetVisibleDeviceIdByLogicDeviceId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get logicDeviceId:%d is err:%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", logicDeviceId)` |
| 32 | GetDeviceSatStatus | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 从COND_RETURN_ERROR变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 33 | CleanDeviceSatStatus | 同上 | 同上 | 同上 |
| 34 | SetStreamSqLockUnlock | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Set stream sq lock unlock run failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 35 | DevVA2PA | `COND_RETURN_ERROR(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 从COND_RETURN_ERROR变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 36 | StreamClear (feature check) | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 37 | StreamClear (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "StreamClear failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 38 | StreamAbort (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "StreamAbort failed, stream is not in current ctx, stream_id=%d.")` | 同上 | 同上 |
| 39 | StreamAbort (mc2 stream) | `COND_RETURN_ERROR_MSG_INNER(stm->Flags() & RT_STREAM_CP_PROCESS_USE, RT_ERROR_STREAM_INVALID, "StreamAbort not support mc2 stream, stream flag=%u.")` | 从内部错误MSG_INNER变成EE1011外部错误 | `COND_RETURN_AND_MSG_OUTER(stm->Flags() & RT_STREAM_CP_PROCESS_USE, RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, "ACL_STREAM_DEVICE_USE_ONLY", "stream flag", "cannot be bound to model")` |
| 40 | ModelNameSet | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "Model name set failed. model context is not current ctx")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |
| 41 | GetLogicDevIdByUserDevId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Error input devId:%d is err:%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", userDevId)` |
| 42 | GetUserDevIdByLogicDevId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Error input devId:%d is err:%#x")` | 日志信息规范化 | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Failed to convert the driver device ID %u to user device ID, retCode=%#x")` |
| 43 | ParseMallocCfg | 无外部错误日志 | 新增EE1011外部错误日志（无效属性） | `RT_LOG_OUTER_MSG_INVALID_PARAM(cfg->attrs[i].attr, valid range)` |
| 44 | DevMalloc | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "deviceid=%u is invalid, retCode=%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "Failed to convert the user device ID %u to driver device ID.", cfgVal.deviceId)` |
| 45 | LaunchDvppTask | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 46 | LaunchRandomNumTask | 同上 | 同上 | 同上 |
| 47 | KernelArgsAppendPlaceHolder (isGotPhBuff) | `COND_RETURN_ERROR_MSG_INNER(argsHandle->isGotPhBuff, RT_ERROR_FEATURE_NOT_SUPPORT, "not support append ph or common param after getting placeholder buffer")` | 从内部错误MSG_INNER变成EE1006外部错误 | `COND_RETURN_AND_MSG_OUTER(argsHandle->isGotPhBuff, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "appending placeholder or common parameter after getting placeholder buffer")` |
| 48 | KernelArgsAppendPlaceHolder (isFinalized) | 同上 | 同上 | 同上 |
| 49 | KernelArgsGetPlaceHolderBuffer | `COND_RETURN_ERROR_MSG_INNER(argsHandle->isFinalized == 1U, RT_ERROR_FEATURE_NOT_SUPPORT, "not support append and get placeholer buffer after finalized")` | 同上 | 同上 |
| 50 | KernelArgsAppend (isFinalized) | 同上 | 同上 | 同上 |
| 51 | KernelArgsAppend (isGotPhBuff) | 同上 | 同上 | 同上 |
| 52 | KernelArgsAppend (memcpy_s) | `COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_INVALID_VALUE, "args append, memcpy failed, retCode=%#x")` | 从内部错误MSG_INNER变成EE1020安全函数错误，包含详细地址信息 | `COND_RETURN_AND_MSG_OUTER(ret != EOK, RT_ERROR_INVALID_VALUE, ErrorCode::EE1020, __func__, "memcpy_s", ret, strerror(ret), extendInfo with destAddr/srcAddr/maxLen/actualLen)` |
| 53 | MemWriteValue | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "mem write value failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 54 | MemWaitValue | 同上 | 同上 | 同上 |
| 55 | ModelGetName | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "Get mdlName failed. model context is not current ctx")` | 同上 | 同上 |
| 56 | FuncGetName | `RT_LOG(RT_LOG_ERROR, "copy to func name failed, ret=%d, length=%zu.")` | 从内部日志变成EE1020外部错误，包含详细地址信息 | `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1020, __func__, "memcpy_s", error, strerror(error), extendInfo with destAddr/srcAddr/maxLen/actualLen)` |
| 57 | LaunchHostFunc (context) | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Callback launch failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 58 | LaunchHostFunc (thread create) | `COND_PROC_RETURN_OUT_ERROR_MSG_CALL(CreateContextCallBackThread failed, RT_ERROR_MEMORY_ALLOCATION)` | 从OUT_ERROR_MSG_CALL变成MSG_INNER（内部错误） | `COND_PROC_RETURN_ERROR_MSG_INNER(CreateContextCallBackThread failed, RT_ERROR_MEMORY_ALLOCATION, unlock mutex, "create callback thread failed.")` |
| 59 | CacheLastTaskOpInfo (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Stream is not in current ctx, stream_id=%u.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 60 | CacheLastTaskOpInfo (model) | `COND_RETURN_ERROR_MSG_INNER(mdl == nullptr || mdl->GetModelType() != CAPTURE_MODEL, RT_ERROR_MODEL_NULL, "Stream or task is invalid, stream_id=%u.")` | 日志信息规范化，提供更详细的错误描述 | `COND_RETURN_ERROR_MSG_INNER(mdl == nullptr || mdl->GetModelType() != CAPTURE_MODEL, RT_ERROR_MODEL_NULL, "Stream %u is not bound to a model or the bound model is not a CAPTURE model")` |
| 61 | ModelGetStreams | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model context is not current ctx, model_id=%u.")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |

---

## 错误码统计

| 错误码 | 出现次数 | 用途说明 |
|--------|----------|----------|
| EE1005 | 4 | 功能特性不支持（DeviceGroup等） |
| EE1006 | 6 | ACL Graph/Capture/参数排布顺序相关错误 |
| EE1010 | 大量（约35次） | Stream/Model/Context/Label 归属关系校验失败 |
| EE1011 | 3 | 参数范围/有效性/Stream flag错误 |
| EE1013 | 2 | 内存分配失败（Stream、HostTaskMemCpy） |
| EE1017 | 1 | Label 不在同一model |
| EE1018 | 2 | Label未关联Stream/Model |
| EE1020 | 2 | memcpy_s 安全函数调用失败 |

---

## 修改模式总结

本次从 LabelListCpy 开始的修改主要遵循以下模式：

1. **归属关系校验统一化（EE1010）**：
   - 所有 `stm->Context_() != curCtx` 检查 → `COND_RETURN_AND_MSG_INVALID_CONTEXT`
   - 所有 `mdl->Context_() != curCtx` 检查 → 同上
   - 所有 `lbl->Context_() != curCtx` 检查 → 同上

2. **功能特性不支持规范化（EE1005）**：
   - 无外部日志 → 新增 `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)`

3. **Capture/Graph相关错误（EE1006）**：
   - 操作顺序错误 → `COND_RETURN_AND_MSG_OUTER(ErrorCode::EE1006, ...)`

4. **内存分配失败规范化（EE1013）**：
   - 包含分配大小信息

5. **安全函数错误规范化（EE1020）**：
   - 包含 destAddr、srcAddr、maxLen、actualLen 详细信息

6. **参数范围错误（EE1011）**：
   - 包含有效范围信息

7. **Label相关特殊处理（EE1017/EE1018）**：
   - EE1017：Label不在同一model
   - EE1018：Label未关联Stream/Model，包含修复建议（调用rtSetLabel/rtLabelSet API）