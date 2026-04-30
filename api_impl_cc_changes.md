# api_impl.cc errmsg 修改汇总表

从 `ApiImpl::LabelCreateEx` 开始，整理 api_impl.cc 文件中所有 errmsg 修改。

---

| 序号 | 函数名 | 修改前代码 | 修改措施 | 更新后代码 |
|------|--------|------------|----------|------------|
| 1 | LabelCreateEx (stream context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Label create(extend) failed, stream is not in current ctx, stream_id=%d.", stm->Id_())` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 2 | LabelCreateEx (model context) | `COND_RETURN_ERROR_MSG_INNER((mdl != nullptr) && (mdl->Context_() != curCtx), RT_ERROR_MODEL_CONTEXT, "Model is not in current ctx")` | 从内部错误MSG_INNER变成归属关系错误EE1010 | `COND_RETURN_AND_MSG_INVALID_CONTEXT((mdl != nullptr) && (mdl->Context_() != curCtx), RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |
| 3 | SetGroup | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 4 | GetGroupCount | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 5 | GetGroupInfo | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 6 | NpuClearFloatStatus | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从COND_RETURN_ERROR变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 7 | NpuGetFloatStatus | 同上 | 同上 | 同上 |
| 8 | NpuClearFloatDebugStatus | 同上 | 同上 | 同上 |
| 9 | NpuGetFloatDebugStatus | 同上 | 同上 | 同上 |
| 10 | SetOpWaitTimeOut | `COND_RETURN_ERROR_MSG_INNER(rtInstance == nullptr, RT_ERROR_INSTANCE_NULL, "Runtime instance is null")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(rtInstance == nullptr, RT_ERROR_INSTANCE_NULL, "Runtime instance is null.")` |
| 11 | StarsTaskLaunch | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Stars task launch failed, stream is not in current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 12 | SyncGetDevMsg | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, stm == nullptr, RT_ERROR_STREAM_NEW, "new Stream failed.")` | 从MSG_CALL变成EE1013内存分配失败 | `COND_RETURN_AND_MSG_OUTER((stm == nullptr), RT_ERROR_STREAM_NEW, ErrorCode::EE1013, sizeof(Stream))` |
| 13 | QueryQueueInfo (inLen) | `COND_RETURN_ERROR(static_cast<size_t>(inLen) < sizeof(uint32_t), RT_ERROR_INVALID_VALUE, "[drv api] inputLen=%u(bytes) < %zu(bytes).", inLen, sizeof(uint32_t))` | 从COND_RETURN_ERROR变成EE1011参数错误 | `COND_RETURN_AND_MSG_OUTER(static_cast<size_t>(inLen) < sizeof(uint32_t), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, static_cast<size_t>(inLen), "inLen", "The value of parameter of inLen must be greater than or equal to sizeof(uint32_t)")` |
| 14 | QueryQueueInfo (outLen) | 同上 | 同上 | 同上 |
| 15 | MemCopy2DSync | `COND_RETURN_ERROR(!curCtx->IsCaptureModeSupport(), RT_ERROR_STREAM_CAPTURE_MODE_NOT_SUPPORT, "capture mode info")` | 从手动日志变成CHECK_CAPTURE_MODE宏 | `CHECK_CAPTURE_MODE_SUPPORT_AND_RETURN(curCtx)` |
| 16 | MemCopy2DAsync | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Memcpy2D async failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 17 | MemcpyHostTask (capture mode) | 同 MemCopy2DSync | 同上 | 同上 |
| 18 | MemcpyHostTask (hostTask alloc) | `NULL_PTR_RETURN_MSG(hostTask, RT_ERROR_INVALID_VALUE)` | 从内部MSG变成EE1013内存分配失败 | `COND_RETURN_AND_MSG_OUTER((hostTask == nullptr), RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, sizeof(HostTaskMemCpy))` |
| 19 | CmoTaskLaunch | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从COND_RETURN_ERROR变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 20 | CmoAddrTaskLaunch | 同上 | 同上 | 同上 |
| 21 | BarrierTaskLaunch | 同上 | 同上 | 同上 |
| 22 | SetStreamOverflowSwitch (mode) | `COND_RETURN_ERROR_MSG_INNER(overflowModel != SATURATION, RT_ERROR_FEATURE_NOT_SUPPORT, "overflow switch only support saturation mode(%d), current mode is %d.")` | 从内部错误MSG_INNER变成EE1006外部错误 | `COND_RETURN_AND_MSG_OUTER(overflowModel != SATURATION, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "only saturation mode supported, current mode")` |
| 23 | SetStreamOverflowSwitch (context) | `COND_RETURN_ERROR(targetStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 从COND_RETURN_ERROR变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(targetStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(targetStm->Id_()))` |
| 24 | GetStreamOverflowSwitch | 同上 | 同上 | 同上 |
| 25 | SetStreamTag | 同上 | 同上 | 同上 |
| 26 | GetStreamTag | 同上 | 同上 | 同上 |
| 27 | GetVisibleDeviceIdByLogicDeviceId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get logicDeviceId:%d is err:%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", logicDeviceId)` |
| 28 | GetDeviceSatStatus | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从COND_RETURN_ERROR变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 29 | CleanDeviceSatStatus | 同上 | 同上 | 同上 |
| 30 | SetStreamSqLockUnlock | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Set stream sq lock unlock run failed, stream is not in current ctx, stream_id=%d.")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 31 | DevVA2PA | `COND_RETURN_ERROR(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx, stream_id=%d.")` | 同上 | 同上 |
| 32 | StreamClear (feature check) | 无外部错误日志 | 新增EE1005外部错误日志 | `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1005)` |
| 33 | StreamClear (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "StreamClear failed, stream is not in current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 34 | StreamAbort (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "StreamAbort failed, stream is not in current ctx")` | 同上 | 同上 |
| 35 | StreamAbort (mc2 stream) | `COND_RETURN_ERROR_MSG_INNER(stm->Flags() & RT_STREAM_CP_PROCESS_USE, RT_ERROR_STREAM_INVALID, "StreamAbort not support mc2 stream, stream flag=%u.")` | 从内部错误MSG_INNER变成EE1011外部错误 | `COND_RETURN_AND_MSG_OUTER(stm->Flags() & RT_STREAM_CP_PROCESS_USE, RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, "ACL_STREAM_DEVICE_USE_ONLY", "stream flag", "cannot be bound to model")` |
| 36 | ModelNameSet | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "Model name set failed. model context is not current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |
| 37 | GetLogicDevIdByUserDevId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Error input devId:%d is err:%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", userDevId)` |
| 38 | GetUserDevIdByLogicDevId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Error input devId:%d is err:%#x")` | 日志信息规范化 | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Failed to convert the driver device ID %u to user device ID, retCode=%#x")` |
| 39 | ParseMallocCfg | 无外部错误日志 | 新增EE1011外部错误日志（无效属性） | `RT_LOG_OUTER_MSG_INVALID_PARAM(cfg->attrs[i].attr, valid range)` |
| 40 | DevMalloc | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "deviceid=%u is invalid, retCode=%#x")` | 从MSG_INNER变成COND_RETURN_ERROR（保留内部日志） | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "Failed to convert the user device ID %u to driver device ID.", cfgVal.deviceId)` |
| 41 | LaunchDvppTask | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 42 | LaunchRandomNumTask | 同上 | 同上 | 同上 |
| 43 | KernelArgsAppendPlaceHolder (isGotPhBuff) | `COND_RETURN_ERROR_MSG_INNER(argsHandle->isGotPhBuff, RT_ERROR_FEATURE_NOT_SUPPORT, "not support append ph or common param after getting placeholder buffer")` | 从内部错误MSG_INNER变成EE1006外部错误 | `COND_RETURN_AND_MSG_OUTER(argsHandle->isGotPhBuff, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "appending placeholder or common parameter after getting placeholder buffer")` |
| 44 | KernelArgsAppendPlaceHolder (isFinalized) | 同上 | 同上 | 同上 |
| 45 | KernelArgsGetPlaceHolderBuffer | `COND_RETURN_ERROR_MSG_INNER(argsHandle->isFinalized == 1U, RT_ERROR_FEATURE_NOT_SUPPORT, "not support append and get placeholer buffer after finalized")` | 同上 | 同上 |
| 46 | KernelArgsAppend (isFinalized) | 同上 | 同上 | 同上 |
| 47 | KernelArgsAppend (isGotPhBuff) | 同上 | 同上 | 同上 |
| 48 | KernelArgsAppend (memcpy_s) | `COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_INVALID_VALUE, "args append, memcpy failed, retCode=%#x")` | 从内部错误MSG_INNER变成EE1020安全函数错误 | `COND_RETURN_AND_MSG_OUTER(ret != EOK, RT_ERROR_INVALID_VALUE, ErrorCode::EE1020, __func__, "memcpy_s", ret, strerror(ret), extendInfo)` |
| 49 | MemWriteValue | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "mem write value failed, stream is not in current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 50 | MemWaitValue | 同上 | 同上 | 同上 |
| 51 | ModelGetName | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "Get mdlName failed. model context is not current ctx")` | 同上 | 同上 |
| 52 | FuncGetName | `RT_LOG(RT_LOG_ERROR, "copy to func name failed, ret=%d, length=%zu.")` | 从内部日志变成EE1020外部错误 | `RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1020, __func__, "memcpy_s", ret, strerror(ret), extendInfo)` |
| 53 | LaunchHostFunc (context) | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Callback launch failed, stream is not in current ctx")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()))` |
| 54 | LaunchHostFunc (thread create) | `COND_PROC_RETURN_OUT_ERROR_MSG_CALL(CreateContextCallBackThread failed, RT_ERROR_MEMORY_ALLOCATION)` | 从OUT_ERROR_MSG_CALL变成MSG_INNER（内部错误） | `COND_PROC_RETURN_ERROR_MSG_INNER(CreateContextCallBackThread failed, RT_ERROR_MEMORY_ALLOCATION, unlock mutex, "create callback thread failed.")` |
| 55 | CacheLastTaskOpInfo (context) | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "Stream is not in current ctx, stream_id=%u.")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()))` |
| 56 | CacheLastTaskOpInfo (model) | `COND_RETURN_ERROR_MSG_INNER(mdl == nullptr || mdl->GetModelType() != CAPTURE_MODEL, RT_ERROR_MODEL_NULL, "Stream or task is invalid, stream_id=%u.")` | 日志信息规范化 | `COND_RETURN_ERROR_MSG_INNER(mdl == nullptr || mdl->GetModelType() != CAPTURE_MODEL, RT_ERROR_MODEL_NULL, "Stream %u is not bound to a model or the bound model is not a CAPTURE model")` |
| 57 | ModelGetStreams | `COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model context is not current ctx, model_id=%u.")` | 从内部错误MSG_INNER变成EE1010归属关系错误 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT, "model " + std::to_string(mdl->Id_()))` |

---

## 错误码统计

| 错误码 | 出现次数 | 用途说明 |
|--------|----------|----------|
| EE1005 | 4 | 功能特性不支持（DeviceGroup等） |
| EE1006 | 5 | ACL Graph/Capture 相关操作顺序错误 |
| EE1010 | 大量 | Stream/Model/Context 归属关系校验失败 |
| EE1011 | 3 | 参数范围/有效性错误 |
| EE1013 | 2 | 内存分配失败 |
| EE1020 | 2 | memcpy_s 安全函数调用失败 |

---

## 修改模式总结

1. **归属关系校验统一化**：所有 `stm->Context_() != curCtx` 和 `mdl->Context_() != curCtx` 检查，统一改用 `COND_RETURN_AND_MSG_INVALID_CONTEXT` 宏（EE1010）
2. **Capture Mode 统一化**：capture mode 检查统一使用 `CHECK_CAPTURE_MODE_SUPPORT_AND_RETURN` 宏
3. **内存分配失败规范化**：统一使用 EE1013 错误码，包含分配大小信息
4. **安全函数错误规范化**：memcpy_s 失败统一使用 EE1020 错误码，包含详细地址和长度信息
5. **特性不支持规范化**：功能特性不支持统一使用 EE1005 或 EE1006 错误码