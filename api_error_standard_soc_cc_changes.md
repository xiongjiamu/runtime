# api_error_standard_soc.cc 修改点汇总表格

| 序号 | 函数名 | 修改前代码 | 修改措施 | 更新后代码 |
|------|--------|-----------|---------|-----------|
| 1 | WriteValuePtr | `NULL_PTR_RETURN_MSG(writeValueInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(writeValueInfo, RT_ERROR_INVALID_VALUE);` |
| 2 | WriteValuePtr | `NULL_PTR_RETURN_MSG(pointedAddr, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(pointedAddr, RT_ERROR_INVALID_VALUE);` |
| 3 | CntNotifyCreate | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "input error device_id:%d is err:%#x", deviceId, static_cast<uint32_t>(error));` | 替换为统一格式的 deviceId 转换失败错误信息 | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %d to driver device ID.", deviceId);` |
| 4 | WriteValue | `COND_RETURN_ERROR_MSG_INNER(((static_cast<uint32_t>(info->size) >= WRITE_VALUE_SIZE_TYPE_BUFF) || (info->size == WRITE_VALUE_SIZE_TYPE_INVALID)), RT_ERROR_INVALID_VALUE, "Write value size[%d] does not support, it should between [1, %d).", info->size, WRITE_VALUE_SIZE_TYPE_BUFF);` | 替换为 COND_RETURN_AND_MSG_OUTER_WITH_PARAM 宏 | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((static_cast<uint32_t>(info->size) >= WRITE_VALUE_SIZE_TYPE_BUFF) || (info->size == WRITE_VALUE_SIZE_TYPE_INVALID)), RT_ERROR_INVALID_VALUE, info->size, "[1, " + std::to_string(WRITE_VALUE_SIZE_TYPE_BUFF) + ")");` |
| 5 | WriteValue | `COND_RETURN_ERROR_MSG_INNER(static_cast<bool>((~(~temp << info_size )) & info->addr), RT_ERROR_INVALID_VALUE, "Address [%lu] is not aligned by awsize [%d].", info->addr, info->size);` | 替换为 EE1011 宏，上报地址对齐失败详情 | `COND_RETURN_AND_MSG_OUTER(static_cast<bool>((~(~temp << info_size )) & info->addr), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, std::to_string(info->addr), "info->addr", "Address is not aligned by size " + std::to_string(info->size));` |
| 6 | CCULaunch | `NULL_PTR_RETURN_MSG(taskInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(taskInfo, RT_ERROR_INVALID_VALUE);` |
| 7 | CCULaunch | `NULL_PTR_RETURN_MSG(taskInfo->args, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(taskInfo->args, RT_ERROR_INVALID_VALUE);` |
| 8 | UbDevQueryInfo | `NULL_PTR_RETURN_MSG(devInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(devInfo, RT_ERROR_INVALID_VALUE);` |
| 9 | GetDevResAddress | `NULL_PTR_RETURN_MSG(resInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(resInfo, RT_ERROR_INVALID_VALUE);` |
| 10 | GetDevResAddress | `NULL_PTR_RETURN_MSG(addrInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(addrInfo, RT_ERROR_INVALID_VALUE);` |
| 11 | GetDevResAddress | `NULL_PTR_RETURN_MSG(addrInfo->len, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(addrInfo->len, RT_ERROR_INVALID_VALUE);` |
| 12 | GetDevResAddress | `NULL_PTR_RETURN_MSG(addrInfo->resAddress, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(addrInfo->resAddress, RT_ERROR_INVALID_VALUE);` |
| 13 | ReleaseDevResAddress | `NULL_PTR_RETURN_MSG(resInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(resInfo, RT_ERROR_INVALID_VALUE);` |
| 14 | UbDbSend | `NULL_PTR_RETURN_MSG(dbInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(dbInfo, RT_ERROR_INVALID_VALUE);` |
| 15 | UbDirectSend | `NULL_PTR_RETURN_MSG(wqeInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(wqeInfo, RT_ERROR_INVALID_VALUE);` |
| 16 | UbDirectSend | `NULL_PTR_RETURN_MSG(wqeInfo->wqe, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(wqeInfo->wqe, RT_ERROR_INVALID_VALUE);` |
| 17 | CheckArgsForFusionKernel | `NULL_PTR_RETURN_MSG(argsInfo->aicpuArgs, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(argsInfo->aicpuArgs, RT_ERROR_INVALID_VALUE);` |
| 18 | FusionLaunch | `NULL_PTR_RETURN_MSG(fusionInfo, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(fusionInfo, RT_ERROR_INVALID_VALUE);` |
| 19 | StreamRecover | `NULL_PTR_RETURN_MSG(stm, RT_ERROR_INVALID_VALUE);` | 替换为 NULL_PTR_RETURN_MSG_OUTER 宏 | `NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);` |
| 20 | StreamTaskClean | `COND_RETURN_ERROR_MSG_INNER(((stm->Flags() & RT_STREAM_PERSISTENT) == 0U) || (!stm->GetBindFlag()), RT_ERROR_STREAM_INVALID, "Stream must binded");` | 拆分为两个独立的校验，替换为 EE1011 宏 | `COND_RETURN_AND_MSG_OUTER(((stm->Flags() & RT_STREAM_PERSISTENT) == 0U), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, "RT_STREAM_PERSISTENT", "stream flag", "Non-persistent stream " + std::to_string(stm->Id_()) + " does not support stream task clearance");` |
| 21 | StreamTaskClean | 同上拆分后的 bindFlag 校验 | 替换为 EE1017 宏，上报模型绑定状态 | `COND_RETURN_AND_MSG_OUTER((!stm->GetBindFlag()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1017, __func__, "stream", "Stream " + std::to_string(stm->Id_()) + " must be bound to a model");` |
| 22 | StreamTaskClean | `COND_RETURN_ERROR_MSG_INNER(((stm->Flags() & RT_STREAM_AICPU) != 0U), RT_ERROR_STREAM_INVALID, "AICPU stream can not clean");` | 替换为 EE1011 宏，上报 AICPU stream 不支持清理 | `COND_RETURN_AND_MSG_OUTER(((stm->Flags() & RT_STREAM_AICPU) != 0U), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, "RT_STREAM_AICPU", "stream flag", "AICPU stream " + std::to_string(stm->Id_()) + " does not support stream task clearance");` |
| 23 | StreamTaskClean | `COND_RETURN_ERROR_MSG_INNER(!stm->Model_()->IsModelLoadComplete(), RT_ERROR_STREAM_INVALID, "Model not load complete");` | 替换为 EE1017 宏，上报模型加载状态详情 | `COND_RETURN_AND_MSG_OUTER((!stm->Model_()->IsModelLoadComplete()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1017, __func__, "stream", "Model " + std::to_string(stm->Model_()->Id_()) + " where stream " + std::to_string(stm->Id_()) + " is located has not been loaded. Clear stream tasks after the model is loaded");` |
| 24 | DeviceResourceClean | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "devId=%d is invalid, retCode=%#x", devId, static_cast<uint32_t>(RT_ERROR_DEVICE_ID));` | 替换为统一格式的 deviceId 转换失败错误信息 | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_DEVICE_ID, "Failed to convert the user device ID %d to driver device ID.", devId);` |
| 25 | DeviceResourceClean | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "devId=%d is invalid, drv devId=%d, retCode=%#x", devId, realDeviceId, static_cast<uint32_t>(error));` | 替换为更详细的错误信息，包含 drv devId 和 user devId | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "The driver device ID %d is invalid. The user device ID is %d, retCode=%#x", realDeviceId, devId, static_cast<uint32_t>(error));` |
| 26 | MemGetInfoByDeviceId | `ERROR_RETURN(error, "ChgUserDevIdToDeviceId error:userDeviceId:%u is err:%#x", deviceId, static_cast<uint32_t>(error));` | 替换为 COND_RETURN_ERROR 宏，统一 deviceId 转换失败错误信息 | `COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "Failed to convert the user device ID %u to driver device ID.", deviceId);` |
| 27 | MemGetInfoByDeviceId | `COND_RETURN_ERROR(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, "Invalid drv devId, current drv devId=%u , valid device range is [0, %d)", realDeviceId, cnt);` | 替换为 COND_RETURN_AND_MSG_OUTER_WITH_PARAM 宏 | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, realDeviceId, "[0, " + std::to_string(cnt) + ")");` |
| 28 | GetDeviceInfoByAttr | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "input error:deviceId:%u is err:%#x", deviceId, static_cast<uint32_t>(error));` | 替换为统一格式的 deviceId 转换失败错误信息 | `COND_RETURN_ERROR(error != RT_ERROR_NONE, RT_ERROR_INVALID_VALUE, "Failed to convert the user device ID %u to driver device ID.", deviceId);` |
| 29 | GetDeviceInfoByAttr | `COND_RETURN_OUT_ERROR_MSG_CALL(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, "Get device info failed, invalid drv devId, current drv devId=%u , valid device range is [0, %d)", realDeviceId, cnt);` | 替换为 COND_RETURN_AND_MSG_OUTER_WITH_PARAM 宏 | `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(realDeviceId >= static_cast<uint32_t>(cnt), RT_ERROR_INVALID_VALUE, realDeviceId, "[0, " + std::to_string(cnt) + ")");` |

---

## 修改统计

- **NULL_PTR_RETURN_MSG → NULL_PTR_RETURN_MSG_OUTER**: 17处
- **deviceId 转换失败错误信息统一**: 5处
- **参数范围校验宏替换**: 4处
- **EE1011 地址/类型无效宏**: 2处
- **EE1017 预留参数/状态宏**: 2处
- **拆分合并校验条件**: 1处（StreamTaskClean中的持久化和绑定校验拆分）

**总计**: 29个修改点