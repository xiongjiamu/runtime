# api_error.cc 修改点汇总

## 修改概述

本次修改将 `api_error.cc` 中的内部错误日志宏替换为结构化错误码宏，实现错误信息的规范化上报。

---

## 修改点列表

### 1. RegisterAllKernel - magic校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::RegisterAllKernel` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_TBE, !isElfProgram, RT_ERROR_INVALID_VALUE, "Invalid magic, magic=%#x", magic);` |
| **修改措施** | 替换为 EE1003 参数校验宏，上报期望的 magic 值范围 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((!isElfProgram), RT_ERROR_INVALID_VALUE, magic, std::to_string(RT_DEV_BINARY_MAGIC_ELF) + " or " + std::to_string(RT_DEV_BINARY_MAGIC_ELF_AICUBE) + " or " + std::to_string(RT_DEV_BINARY_MAGIC_ELF_AIVEC));` |

---

### 2. CalcLaunchArgsSize - hostInfoNum范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::CalcLaunchArgsSize` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(hostInfoNum == 0U || hostInfoNum > static_cast<size_t>(UINT16_MAX), RT_ERROR_INVALID_VALUE, "hostInfoNum [%zu] is invalid, valid range is [1, %d]", hostInfoNum, UINT16_MAX);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((hostInfoNum == 0U || hostInfoNum > static_cast<size_t>(UINT16_MAX)), RT_ERROR_INVALID_VALUE, hostInfoNum, "[1, " + std::to_string(static_cast<size_t>(UINT16_MAX)) + "]");` |

---

### 3. CreateLaunchArgs - hostInfoNum范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::CreateLaunchArgs` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(hostInfoNum == 0U || hostInfoNum > static_cast<size_t>(UINT16_MAX), RT_ERROR_INVALID_VALUE, "hostInfoNum [%zu] is invalid, valid range is [1, %d]", hostInfoNum, UINT16_MAX);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((hostInfoNum == 0U || hostInfoNum > static_cast<size_t>(UINT16_MAX)), RT_ERROR_INVALID_VALUE, hostInfoNum, "[1, " + std::to_string(static_cast<size_t>(UINT16_MAX)) + "]");` |

---

### 4. BinaryLoad - magic校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::BinaryLoad` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_TBE, !isElfProgram, RT_ERROR_INVALID_VALUE, "Invalid magic, magic=%#x", magic);` |
| **修改措施** | 替换为 EE1003 参数校验宏，上报期望的 magic 值范围 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((!isElfProgram), RT_ERROR_INVALID_VALUE, magic, std::to_string(RT_DEV_BINARY_MAGIC_ELF) + " or " + std::to_string(RT_DEV_BINARY_MAGIC_ELF_AICUBE) + " or " + std::to_string(RT_DEV_BINARY_MAGIC_ELF_AIVEC));` |

---

### 5. StreamDestroy - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::StreamDestroy` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏，上报 stream 处于 capture 阶段 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(stm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 6. StreamSynchronize - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::StreamSynchronize` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(((stm != nullptr) && (stm->IsCapturing())), RT_ERROR_STREAM_CAPTURED, "Not allow to synchronize captured-stream, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(((stm != nullptr) && (stm->IsCapturing())), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 7. StreamQuery - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::StreamQuery` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(((stm != nullptr) && (stm->IsCapturing())), RT_ERROR_STREAM_CAPTURED, "Not allow to query captured-stream.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(((stm != nullptr) && (stm->IsCapturing())), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 8. EventSynchronize - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventSynchronize` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to synchronize captured-event.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "event " + std::to_string(evt->EventId_()) + " during the capture stage");` |

---

### 9. EventQuery - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventQuery` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "event " + std::to_string(evt->EventId_()) + " during the capture stage");` |

---

### 10. EventQueryStatus - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventQueryStatus` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "event " + std::to_string(evt->EventId_()) + " during the capture stage");` |

---

### 11. EventQueryWaitStatus - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventQueryWaitStatus` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "event " + std::to_string(evt->EventId_()) + " during the capture stage");` |

---

### 12. EventElapsedTime - capture状态校验（拆分为两条）

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventElapsedTime` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((startEvt->IsCapturing() || endEvt->IsCapturing()), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");` |
| **修改措施** | 拆分为两条独立的校验，分别上报 startEvent 和 endEvent 的 capture 状态 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(startEvt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "startEvent " + std::to_string(startEvt->EventId_()) + " during the capture stage");`<br>`COND_RETURN_AND_MSG_OUTER(endEvt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "endEvent " + std::to_string(endEvt->EventId_()) + " during the capture stage");` |

---

### 13. EventGetTimeStamp - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EventGetTimeStamp` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, "Not allow to query captured-event.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(evt->IsCapturing(), RT_ERROR_EVENT_CAPTURED, ErrorCode::EE1006, __func__, "event " + std::to_string(evt->EventId_()) + " during the capture stage");` |

---

### 14. HostMemMapCapabilities - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::HostMemMapCapabilities` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error:drv devId %u is err:%#x", deviceId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", deviceId);` |

---

### 15. MemcpyAsyncPtr - 多项校验整改

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemcpyAsyncPtr` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(memcpyAddrInfo, RT_ERROR_INVALID_VALUE);`<br>`ZERO_RETURN_MSG(count);`<br>`COND_RETURN_ERROR_MSG_INNER(count > destMax, RT_ERROR_INVALID_VALUE, "Invalid count, current count=%" PRIu64 ", valid count range is (0, %" PRIu64 "]!", count, destMax);`<br>`COND_RETURN_ERROR_MSG_INNER((RtPtrToValue(memcpyAddrInfo) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, "Invalid address!");` |
| **修改措施** | 1. 空指针宏替换为 `NULL_PTR_RETURN_MSG_OUTER`<br>2. 零值宏替换为 `ZERO_RETURN_AND_MSG_OUTER`<br>3. count超范围替换为 EE1011 宏<br>4. 地址对齐替换为 EE1011 宏<br>5. 删除冗余的 `NULL_PTR_RETURN_MSG(curCtx, RT_ERROR_CONTEXT_NULL)` |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(memcpyAddrInfo, RT_ERROR_INVALID_VALUE);`<br>`ZERO_RETURN_AND_MSG_OUTER(count);`<br>`COND_RETURN_AND_MSG_OUTER(count > destMax, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, count, "count", "The count cannot exceed the maximum value destMax " + std::to_string(destMax));`<br>`COND_RETURN_AND_MSG_OUTER((RtPtrToValue(memcpyAddrInfo) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, memcpyAddrInfo, "memcpyAddrInfo", "memcpyAddrInfo is not 64-byte aligned");` |

---

### 16. SetMemcpyDesc - 多项校验整改

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::SetMemcpyDesc` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(srcAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(dstAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(desc, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_ERROR_MSG_INNER((config != nullptr), RT_ERROR_INVALID_VALUE, "Invalid config address, currently only null is supported.");`<br>`ZERO_RETURN_MSG(count);`<br>`COND_RETURN_ERROR_MSG_INNER((RtPtrToValue(desc) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, "Invalid address, desc should be a 64-byte aligned address");` |
| **修改措施** | 1. 空指针宏替换<br>2. config预留参数使用 EE1017 专用宏<br>3. 零值宏替换<br>4. 地址对齐替换为 EE1011 宏 |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(srcAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(dstAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(desc, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_AND_MSG_RESERVED_PARAM((config != nullptr), RT_ERROR_INVALID_VALUE, "config", "config is reserved parameter and must be null");`<br>`ZERO_RETURN_AND_MSG_OUTER(count);`<br>`COND_RETURN_AND_MSG_OUTER((RtPtrToValue(desc) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, desc, "desc", "desc is not 64-byte aligned");` |

---

### 17. MemcpyAsyncWithDesc - 预留参数校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemcpyAsyncWithDesc` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(desc, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_ERROR_MSG_INNER((config != nullptr), RT_ERROR_INVALID_VALUE, "Invalid config address, currently only null is supported.");` |
| **修改措施** | 空指针宏替换，config预留参数使用 EE1017 专用宏 |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(desc, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_AND_MSG_RESERVED_PARAM((config != nullptr), RT_ERROR_INVALID_VALUE, "config", "config is reserved parameter and must be null");` |

---

### 18. GetDevArgsAddr - 空指针校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDevArgsAddr` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(curStm, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(argsInfo, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(devArgsAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(argsHandle, RT_ERROR_INVALID_VALUE);` |
| **修改措施** | 空指针宏替换为 `NULL_PTR_RETURN_MSG_OUTER` |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(curStm, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(argsInfo, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(devArgsAddr, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(argsHandle, RT_ERROR_INVALID_VALUE);` |

---

### 19. MemGetInfoByType - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemGetInfoByType` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Error input devId:%d is err:%#x", devId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 20. MemGetInfoEx - memInfoType范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemGetInfoEx` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((memInfoType < RT_MEMORYINFO_DDR) || (memInfoType > RT_MEMORYINFO_P2P_HUGE1G), RT_ERROR_INVALID_MEMORY_TYPE, "Invalid memInfoType=%d.", memInfoType);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((memInfoType < RT_MEMORYINFO_DDR) || (memInfoType > RT_MEMORYINFO_P2P_HUGE1G), RT_ERROR_INVALID_MEMORY_TYPE, memInfoType, "[" + std::to_string(RT_MEMORYINFO_DDR) + ", " + std::to_string(RT_MEMORYINFO_P2P_HUGE1G) + "]");` |

---

### 21. PointerGetAttributes - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::PointerGetAttributes` |
| **修改前代码** | `ERROR_RETURN_MSG_INNER(error, "Conv drvDeviceId:%u is err:%#x", drvDeviceId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `ERROR_RETURN_MSG_INNER(error, "Failed to convert the driver device ID %u to user device ID, retCode=%#x", drvDeviceId, static_cast<uint32_t>(error));` |

---

### 22. SetDevice - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::SetDevice` |
| **修改前代码** | `if (error != RT_ERROR_NONE) { RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, "Failed to set visible device. The invalid device is %d and the input visible device is %s.", devId, rt->inputDeviceStr); return RT_ERROR_DEVICE_ID; }` |
| **修改措施** | 简化为单行宏调用 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID. The input visible device is %s.", devId, rt->inputDeviceStr);` |

---

### 23. GetDevicePhyIdByIndex - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDevicePhyIdByIndex` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devIndex:%u is err:%#x", devIndex, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息，同时修正 "physic" 为 "physical" |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", devIndex);` |

---

### 24. GetDeviceIndexByPhyId - deviceId转换失败 + 日志修正

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDeviceIndexByPhyId` |
| **修改前代码** | `RT_LOG(RT_LOG_ERROR, "Get device index by physic id failed, phyId:%u, realDeviceId=%u", phyId, realDeviceId);`<br>`COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "get error: phyid:%u realDeviceId:%u is err:%#x", phyId, realDeviceId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息，修正 "physic" 为 "physical" |
| **更新后代码** | `RT_LOG(RT_LOG_ERROR, "Get device index by physical id failed, phyId:%u, realDeviceId=%u", phyId, realDeviceId);`<br>`COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Failed to convert the driver device ID %u to user device ID, phyId=%u, retCode=%#x", realDeviceId, phyId, static_cast<uint32_t>(error));` |

---

### 25. EnableP2P - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EnableP2P` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error:drv devId %u is err:%#x", realDeviceId, static_cast<uint32_t>(error));`<br>`COND_RETURN_OUT_ERROR_MSG_CALL(realDeviceId >= RT_MAX_DEV_NUM, RT_ERROR_INVALID_VALUE, "Invalid drv devId, current drv devId=%u, valid drv devId range is [0, %u)", realDeviceId, RT_MAX_DEV_NUM);` |
| **修改措施** | 替换为统一格式 + EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", devIdDes);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(realDeviceId >= RT_MAX_DEV_NUM, RT_ERROR_INVALID_VALUE, realDeviceId, "[0, " + std::to_string(RT_MAX_DEV_NUM) + ")");` |

---

### 26. DisableP2P - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DisableP2P` |
| **修改前代码** | 同 EnableP2P |
| **修改措施** | 同 EnableP2P |
| **更新后代码** | 同 EnableP2P |

---

### 27. DeviceCanAccessPeer - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DeviceCanAccessPeer` |
| **修改前代码** | 同 EnableP2P |
| **修改措施** | 同 EnableP2P |
| **更新后代码** | 同 EnableP2P |

---

### 28. GetP2PStatus - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetP2PStatus` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error:devIdDes %u is err:%#x", devIdDes, static_cast<uint32_t>(error));`<br>`COND_RETURN_OUT_ERROR_MSG_CALL(realDeviceId >= RT_MAX_DEV_NUM, RT_ERROR_INVALID_VALUE, "Invalid drv devId, current drv devId=%u, valid drv devId range is [0, %u).", realDeviceId, RT_MAX_DEV_NUM);` |
| **修改措施** | 替换为统一格式 + EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", devIdDes);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(realDeviceId >= RT_MAX_DEV_NUM, RT_ERROR_INVALID_VALUE, realDeviceId, "[0, " + std::to_string(RT_MAX_DEV_NUM) + ")");` |

---

### 29. DeviceReset - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DeviceReset` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "input error devId:%d is err:%#x", devId, static_cast<uint32_t>(RT_ERROR_DEVICE_ID));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 30. DeviceSetLimit - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DeviceSetLimit` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devId:%d is err:%#x", devId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 31. DeviceTaskAbort - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DeviceTaskAbort` |
| **修改前代码** | `COND_RETURN_OUT_ERROR_MSG_CALL((error != RT_ERROR_NONE), RT_ERROR_DEVICE_ID, "Set visible device failed, invalid device=%d, input visible devices:%s", devId, rt->inputDeviceStr);`<br>`COND_RETURN_OUT_ERROR_MSG_CALL(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, "invalid drv devId, set drv devId=%d, valid drv devId range is [0, %d)", realDeviceId, deviceCnt);` |
| **修改措施** | 替换为统一格式 + EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", devId);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, realDeviceId, "[0, " + std::to_string(deviceCnt) + ")");` |

---

### 32. GetDeviceInfo - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDeviceInfo` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error:deviceId:%u is err:%#x", deviceId, static_cast<uint32_t>(error));`<br>`COND_RETURN_OUT_ERROR_MSG_CALL(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, "Get device info failed, invalid drv devId, current drv devId=%u , valid drv devId range is [0, %d)", realDeviceId, cnt);` |
| **修改措施** | 替换为统一格式 + EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", deviceId);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, realDeviceId, "[0, " + std::to_string(cnt) + ")");` |

---

### 33. ContextCreate - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ContextCreate` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "input error:devId %d is err:%#x", devId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 34. ModelBindStream - 多项校验整改

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelBindStream` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support bind stream, modelType=%d .", mdl->GetModelType());`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", curStm->Id_());`<br>`COND_RETURN_OUT_ERROR_MSG_CALL((curStm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U, RT_ERROR_STREAM_INVALID, "Failed to bind the model with the stream. The stm parameter cannot be the stream whose flag is %u.", curStm->Flags());`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->IsBindDvppGrp(), RT_ERROR_STREAM_BIND_GRP, "stream bind dvpp grp");`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->GetFailureMode() == STOP_ON_FAILURE, RT_ERROR_FEATURE_NOT_SUPPORT, "stream is already STOP mode");`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->GetFailureMode() == ABORT_ON_FAILURE, RT_ERROR_FEATURE_NOT_SUPPORT, "stream is already ABORT mode");`<br>`COND_RETURN_ERROR_MSG_INNER((curStm->Flags() & RT_STREAM_FAST_LAUNCH) != 0, RT_ERROR_FEATURE_NOT_SUPPORT, "fast launch stream does not support bind model.");` |
| **修改措施** | 1. capture model 校验替换为 EE1006<br>2. stream capture 校验替换为 EE1006<br>3. stream flag 校验替换为 EE1011<br>4. STOP/ABORT failure mode 替换为 EE1006<br>5. fast launch flag 替换为 EE1011 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");`<br>`COND_RETURN_AND_MSG_OUTER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(curStm->Id_()) + " during the capture stage");`<br>`COND_RETURN_AND_MSG_OUTER((curStm->Flags() & RT_STREAM_CP_PROCESS_USE) != 0U, RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, "ACL_STREAM_DEVICE_USE_ONLY", "stream flag", "Stream " + std::to_string(curStm->Id_()) + " with the flag ACL_STREAM_DEVICE_USE_ONLY cannot be bound to a model");`<br>`COND_RETURN_AND_MSG_OUTER(curStm->GetFailureMode() == STOP_ON_FAILURE, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "stop mode for stream " + std::to_string(curStm->Id_()));`<br>`COND_RETURN_AND_MSG_OUTER(curStm->GetFailureMode() == ABORT_ON_FAILURE, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "abort mode for stream " + std::to_string(curStm->Id_()));`<br>`COND_RETURN_AND_MSG_OUTER((curStm->Flags() & RT_STREAM_FAST_LAUNCH) != 0, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1011, __func__, "ACL_STREAM_FAST_LAUNCH", "stream flag", "Stream " + std::to_string(curStm->Id_()) + " with the flag ACL_STREAM_FAST_LAUNCH cannot be bound to a model");` |

---

### 35. ModelUnbindStream - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelUnbindStream` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support unbind stream, modelType=%d .", mdl->GetModelType());`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", curStm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");`<br>`COND_RETURN_AND_MSG_OUTER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(curStm->Id_()) + " during the capture stage");` |

---

### 36. ModelLoadComplete - capture model校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelLoadComplete` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, "capture model does not support load complete, modelType=%d .", mdl->GetModelType());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");` |

---

### 37. ModelExecute - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelExecute` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "The stream cannot be used for model execution during the capture stage.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 38. ModelExecuteSync - capture model校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelExecuteSync` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support execute sync, modelType=%d .", mdl->GetModelType());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");` |

---

### 39. ModelExecuteAsync - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelExecuteAsync` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "The stream cannot be used for model execution during the capture stage.");` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 40. ModelEndGraph - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelEndGraph` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support end graph, modelType=%d .", mdl->GetModelType());`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", curStm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");`<br>`COND_RETURN_AND_MSG_OUTER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(curStm->Id_()) + " during the capture stage");` |

---

### 41. ModelExecutorSet - capture model校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelExecutorSet` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support set executor, modelType=%d .", mdl->GetModelType());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");` |

---

### 42. ModelBindQueue - capture model校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelBindQueue` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, "capture model does not support bind queue, modelType=%d .", mdl->GetModelType());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");` |

---

### 43. NotifyCreate - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::NotifyCreate` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error deviceId:%d is error:%#x", deviceId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", deviceId);` |

---

### 44. ResourceClean - deviceId转换 + 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ResourceClean` |
| **修改前代码** | `COND_RETURN_OUT_ERROR_MSG_CALL((error != RT_ERROR_NONE), RT_ERROR_DEVICE_ID, "input devId=%d, set fail drv devId=%d", devId, realDeviceId);`<br>`COND_RETURN_OUT_ERROR_MSG_CALL(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, "invalid devId=%d, set drv devId=%d, valid drv devId range is [0, %d)", devId, realDeviceId, deviceCnt);` |
| **修改措施** | 替换为统一格式 + EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", devId);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, realDeviceId, "[0, " + std::to_string(deviceCnt) + ")");` |

---

### 45. LabelCreate - capture model校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::LabelCreate` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, "capture model does not support create label, modelType=%d .", mdl->GetModelType());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");` |

---

### 46. GetL2CacheOffset - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetL2CacheOffset` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devId:%u is error:%#x", deviceId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", deviceId);` |

---

### 47. LabelCreateEx - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::LabelCreateEx` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, "capture model does not support create label to stream, modelType=%d .", mdl->GetModelType());`<br>`COND_RETURN_ERROR_MSG_INNER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", curStm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((mdl != nullptr) && (mdl->GetModelType() == RT_MODEL_CAPTURE_MODEL), RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "ACL Graph mode");`<br>`COND_RETURN_AND_MSG_OUTER(curStm->IsCapturing(), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(curStm->Id_()) + " during the capture stage");` |

---

### 48. GetPairDevicesInfo - deviceId转换失败（两个）

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetPairDevicesInfo` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devId:%u is err:%#x", devId, static_cast<uint32_t>(error));`<br>`COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error otherDevId:%u is err:%#x", otherDevId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", devId);`<br>`COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", otherDevId);` |

---

### 49. GetPairPhyDevicesInfo - 日志修正

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetPairPhyDevicesInfo` |
| **修改前代码** | `RT_LOG(RT_LOG_INFO, "input physic devId=%u, input physic otherDevId=%u, infoType=%d", devId, otherDevId, infoType);` |
| **修改措施** | 修正 "physic" 为 "physical" |
| **更新后代码** | `RT_LOG(RT_LOG_INFO, "input physical devId=%u, input physical otherDevId=%u, infoType=%d", devId, otherDevId, infoType);` |

---

### 50. GetDeviceCapability - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDeviceCapability` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "input error deviceId:%d is err:%#x", deviceId, static_cast<uint32_t>(RT_ERROR_DEVICE_ID));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID.", deviceId);` |

---

### 51-100. 其他deviceId转换失败修改（模式相同）

以下函数的修改模式相同，均为将 `COND_RETURN_ERROR_MSG_INNER` 替换为 `COND_RETURN_ERROR`，统一错误信息格式：

- `GetFaultEvent`
- `GetMemUceInfo`
- `MemUceRepair`
- `NpuGetFloatStatus`（capture状态）
- `NpuClearFloatStatus`（capture状态）
- `NpuGetFloatDebugStatus`（capture状态）
- `NpuClearFloatDebugStatus`（capture状态）
- `MemQueueInitQS`
- `MemQueueInitFlowGw`
- `MemQueueCreate`
- `MemQueueExport`
- `MemQueueUnExport`
- `MemQueueImport`
- `MemQueueUnImport`
- `MemQueueSet`
- `MemQueueDestroy`
- `MemQueueInit`
- `MemQueueReset`
- `MemQueueEnQueue`
- `MemQueueDeQueue`
- `MemQueuePeek`
- `MemQueueQueryInfo`
- `MemQueueQuery`
- `MemQueueGrant`
- `MemQueueAttach`
- `EschedSubmitEventSync`
- `MemQueueEnQueueBuff`
- `MemQueueDeQueueBuff`
- `QueueSubF2NFEvent`
- `QueueSubscribe`
- `QueryDevPid`
- `MemGrpCacheAlloc`
- `MemGrpQuery`
- `MemQueueGetQidByName`
- `EschedAttachDevice`
- `EschedDettachDevice`
- `EschedWaitEvent`
- `EschedCreateGrp`
- `EschedSubmitEvent`
- `EschedSubscribeEvent`
- `EschedAckEvent`

---

### 101. CmoTaskLaunch - opCode范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::CmoTaskLaunch` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(((opCode < RT_CMO_PREFETCH) || (opCode >= RT_CMO_RESERVED)), RT_ERROR_INVALID_VALUE, "Invalid opCode, the valid value range is [RT_CMO_PREFETCH, RT_CMO_RESERVED), current opCode=%u", taskInfo->opCode);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM((opCode < RT_CMO_PREFETCH) || (opCode >= RT_CMO_RESERVED), RT_ERROR_INVALID_VALUE, taskInfo->opCode, "[" + std::to_string(RT_CMO_PREFETCH) + ", " + std::to_string(RT_CMO_RESERVED) + ")");` |

---

### 102. CmoAddrTaskLaunch - opCode + destMax范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::CmoAddrTaskLaunch` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(((cmoOpCode < RT_CMO_PREFETCH) || (cmoOpCode >= RT_CMO_RESERVED)), RT_ERROR_INVALID_VALUE, "Invalid cmoOpCode, the valid value range is [RT_CMO_PREFETCH, RT_CMO_RESERVED), current cmoOpCode=%u", static_cast<uint8_t>(cmoOpCode));`<br>`COND_RETURN_ERROR_MSG_INNER(((destMax == 0) || (destMax > sizeMax)), RT_ERROR_INVALID_VALUE, "Invalid destMax, current destMax size = %" PRIu64 "(bytes). The valid value range is (0, %" PRIu64 "]", destMax, sizeMax);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((cmoOpCode < RT_CMO_PREFETCH) || (cmoOpCode >= RT_CMO_RESERVED)), RT_ERROR_INVALID_VALUE, cmoOpCode, "[" + std::to_string(RT_CMO_PREFETCH) + ", " + std::to_string(RT_CMO_RESERVED) + ")");`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((destMax == 0) || (destMax > sizeMax)), RT_ERROR_INVALID_VALUE, destMax, "(0, " + std::to_string(sizeMax) + "]");` |

---

### 103. BarrierTaskLaunch - logicIdNum范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::BarrierTaskLaunch` |
| **修改前代码** | `ZERO_RETURN_MSG(taskInfo->logicIdNum);`<br>`COND_RETURN_ERROR_MSG_INNER(taskInfo->logicIdNum > RT_CMO_MAX_BARRIER_NUM, RT_ERROR_INVALID_VALUE, "logicIdNum=%hhu is invalid, valid range is [1, %u]", taskInfo->logicIdNum, RT_CMO_MAX_BARRIER_NUM);` |
| **修改措施** | 零值宏替换 + EE1003 范围校验宏 |
| **更新后代码** | `ZERO_RETURN_AND_MSG_OUTER(taskInfo->logicIdNum);`<br>`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(taskInfo->logicIdNum > RT_CMO_MAX_BARRIER_NUM, RT_ERROR_INVALID_VALUE, taskInfo->logicIdNum, "[1, " + std::to_string(RT_CMO_MAX_BARRIER_NUM) + "]");` |

---

### 104. SetStreamOverflowSwitch - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::SetStreamOverflowSwitch` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 105. SetStreamTag - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::SetStreamTag` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 106. GetDeviceSatStatus - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetDeviceSatStatus` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 107. CleanDeviceSatStatus - capture状态校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::CleanDeviceSatStatus` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, "stream is in capture mode, stream_id=%d.", stm->Id_());` |
| **修改措施** | 替换为 EE1006 特性不支持宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER((stm != nullptr) && (stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006, __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");` |

---

### 108. GetAllUtilizations - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetAllUtilizations` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devId:%u is err:%#x", devId, static_cast<uint32_t>(error));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 109. GetBinBuffer - 空指针校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetBinBuffer` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(binHandle, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(bin, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(binSize, RT_ERROR_INVALID_VALUE);` |
| **修改措施** | 空指针宏替换为 `NULL_PTR_RETURN_MSG_OUTER` |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(binHandle, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(bin, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(binSize, RT_ERROR_INVALID_VALUE);` |

---

### 110. EschedQueryInfo - 空指针 + deviceId转换

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::EschedQueryInfo` |
| **修改前代码** | `NULL_PTR_RETURN_MSG(inPut, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG(outPut, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error devId:%u is err:%#x", devId, static_cast<uint32_t>(error));` |
| **修改措施** | 空指针宏替换 + 统一格式错误信息 |
| **更新后代码** | `NULL_PTR_RETURN_MSG_OUTER(inPut, RT_ERROR_INVALID_VALUE);`<br>`NULL_PTR_RETURN_MSG_OUTER(outPut, RT_ERROR_INVALID_VALUE);`<br>`COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", devId);` |

---

### 111-130. 其他空指针宏替换（模式相同）

以下函数的修改模式相同，均为将 `NULL_PTR_RETURN_MSG` 替换为 `NULL_PTR_RETURN_MSG_OUTER`：

- `ReserveMemAddress`
- `MallocPhysical`
- `MemSetAccess`
- `MemGetAccess`
- `ExportToShareableHandleV2`
- `ImportFromShareableHandle`
- `ImportFromShareableHandleV2`
- `SetPidToShareableHandleV2`
- `GetAllocationGranularity`
- `CtxGetCurrentDefaultStream`
- `GetPrimaryCtxState`

---

### 131. GetPrimaryCtxState - 范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::GetPrimaryCtxState` |
| **修改前代码** | `COND_RETURN_ERROR(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, "Invalid devId=%d drv devId=%d, valid range is [0, %d).", devId, realDeviceId, deviceCnt);` |
| **修改措施** | 替换为 EE1003 范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((realDeviceId < 0) || (realDeviceId >= deviceCnt)), RT_ERROR_DEVICE_ID, realDeviceId, "[0, " + std::to_string(deviceCnt) + ")");` |

---

### 132. DeviceResetForce - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::DeviceResetForce` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "input error devId:%u is err:%#x", devId, static_cast<uint32_t>(RT_ERROR_DEVICE_ID));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID.", devId);` |

---

### 133-140. 其他deviceId转换失败修改（模式相同）

以下函数的修改模式相同：

- `GetDeviceStatus`
- `SetDeviceResLimit`
- `ResetDeviceResLimit`
- `GetDeviceResLimit`
- `HdcServerCreate`
- `HdcSessionConnect`
- `GetDeviceUuid`

---

### 141. ModelUpdate - 描述修正

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::ModelUpdate` |
| **修改前代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "non aclGraph mode");` |
| **修改措施** | 修正描述为 "non ACL Graph mode" |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "non ACL Graph mode");` |

---

### 142. MemReserveAddress - 预留参数校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemReserveAddress` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER((expectAddr != nullptr), RT_ERROR_INVALID_VALUE, "Invalid expectAddr, currently only null is supported.");`<br>`COND_RETURN_ERROR_MSG_INNER((cfg != nullptr), RT_ERROR_INVALID_VALUE, "Invalid cfg, currently only null is supported.");` |
| **修改措施** | 替换为 EE1017 预留参数专用宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_RESERVED_PARAM((expectAddr != nullptr), RT_ERROR_INVALID_VALUE, "expectAddr", "expectAddr is reserved parameter and must be null");`<br>`COND_RETURN_AND_MSG_RESERVED_PARAM((cfg != nullptr), RT_ERROR_INVALID_VALUE, "cfg", "cfg is reserved parameter and must be null");` |

---

### 143. MemMallocPhysical - deviceId转换失败

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::MemMallocPhysical` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "input error devId:%u is err:%#x", userDeviceId, static_cast<uint32_t>(RT_ERROR_DEVICE_ID));` |
| **修改措施** | 替换为统一格式的错误信息 |
| **更新后代码** | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %u to driver device ID.", userDeviceId);` |

---

### 144. FuncGetName - maxLen范围校验

| 项目 | 内容 |
|------|------|
| **文件** | `src/runtime/core/src/api_impl/api_error.cc` |
| **函数名** | `ApiErrorDecorator::FuncGetName` |
| **修改前代码** | `COND_RETURN_ERROR_MSG_INNER(maxLen < (kernel->Name_().length() + 1U), RT_ERROR_INVALID_VALUE, "the maxLen %u is smaller than func name length %zu", maxLen, kernel->Name_().length() + 1U);` |
| **修改措施** | 替换为 EE1003 参数范围校验宏 |
| **更新后代码** | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(maxLen < (kernel->Name_().length() + 1U), RT_ERROR_INVALID_VALUE, maxLen, "greater than or equal to " + std::to_string(kernel->Name_().length() + 1U));` |

---

### 145-150. 其他deviceId转换失败修改

以下函数的修改模式相同：

- `GetErrorVerbose`
- `RepairError`
- `GetMemUsageInfo`
- `GetHostAtomicCapabilities`
- `GetP2PAtomicCapabilities`（srcDeviceId + dstDeviceId）

---

## 修改统计

| 分类 | 数量 |
|------|------|
| deviceId转换失败统一格式 | 约80处 |
| capture状态校验（EE1006） | 约20处 |
| 参数范围校验（EE1003） | 约15处 |
| 空指针宏替换 | 约30处 |
| 预留参数校验（EE1017） | 约5处 |
| 地址对齐校验（EE1011） | 约3处 |
| 日志描述修正 | 约3处 |

---

## 关键宏对照表

| 旧宏 | 新宏 | 错误码 |
|------|------|--------|
| `COND_RETURN_ERROR_MSG_INNER` | `COND_RETURN_ERROR` | 无（内部错误） |
| `COND_RETURN_ERROR_MSG_CALL` | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM` | EE1003 |
| `NULL_PTR_RETURN_MSG` | `NULL_PTR_RETURN_MSG_OUTER` | EE1004 |
| `ZERO_RETURN_MSG` | `ZERO_RETURN_AND_MSG_OUTER` | EE1003 |
| `COND_RETURN_OUT_ERROR_MSG_CALL` | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM` | EE1003 |
| 预留参数校验 | `COND_RETURN_AND_MSG_RESERVED_PARAM` | EE1017 |
| capture状态校验 | `COND_RETURN_AND_MSG_OUTER` | EE1006 |
| 地址对齐校验 | `COND_RETURN_AND_MSG_OUTER` | EE1011 |