# api_impl_standard_soc.cc 修改点汇总表格

| 序号 | 函数名 | 修改前代码 | 修改措施 | 更新后代码 |
|------|--------|-----------|---------|-----------|
| 1 | StreamTaskClean | `COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "task clean failed, stream is not in current ctx, stream_id=%d.", stm->Id_());` | 替换为 EE1010 归属关系校验宏 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(stm->Id_()));` |
| 2 | FftsPlusTaskLaunch | `COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx");` | 替换为 EE1010 归属关系校验宏，增加 streamId 信息 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()));` |
| 3 | RDMASend | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "RDMA send failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());` | 替换为 EE1010 归属关系校验宏 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()));` |
| 4 | RdmaDbSend | `COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "RDMA db send failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());` | 替换为 EE1010 归属关系校验宏 | `COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream " + std::to_string(curStm->Id_()));` |
| 5 | GetDeviceInfoByAttrMisc | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get userDeviceId failed, error=%#x, drv devId=%u", static_cast<uint32_t>(error), deviceId);` | 替换为统一格式的 deviceId 转换失败错误信息 | `COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Failed to convert the driver device ID %u to user device ID, retCode=%#x", deviceId, static_cast<uint32_t>(error));` |
| 6 | GetDeviceInfoFromPlatformInfo | `RT_LOG(RT_LOG_ERROR, "InitRuntime PlatformInfos failed, devId=%u, socVersion=%s, platformRet=%u", deviceId, socVersion.c_str(), platformRet);` | 替换为 RT_LOG_INNER_MSG 宏 | `RT_LOG_INNER_MSG(RT_LOG_ERROR, "InitRuntime PlatformInfos failed, devId=%u, socVersion=%s, platformRet=%u", deviceId, socVersion.c_str(), platformRet);` |
| 7 | GetDeviceInfoFromPlatformInfo | `RT_LOG(RT_LOG_ERROR, "get runtime platformInfos by device failed, deviceId=%d", deviceId);` | 替换为 RT_LOG_INNER_MSG 宏 | `RT_LOG_INNER_MSG(RT_LOG_ERROR, "get runtime platformInfos by device failed, deviceId=%d", deviceId);` |
| 8 | GetDeviceInfoFromPlatformInfo | `RT_LOG(RT_LOG_ERROR, "get platform res failed, label=%s, key=%s socVersion=%s", label.c_str(), key.c_str(), socVersion.c_str());` | 替换为 RT_LOG_INNER_MSG 宏 | `RT_LOG_INNER_MSG(RT_LOG_ERROR, "get platform res failed, label=%s, key=%s socVersion=%s", label.c_str(), key.c_str(), socVersion.c_str());` |
| 9 | GetDeviceInfoFromPlatformInfo | `RT_LOG(RT_LOG_ERROR, "strVal[%s] can not be converted to digital value, label=%s key=%s socVersion=%s", strVal.c_str(), label.c_str(), key.c_str(), socVersion.c_str());` | 替换为 RT_LOG_INNER_MSG 宏 | `RT_LOG_INNER_MSG(RT_LOG_ERROR, "strVal[%s] can not be converted to digital value, label=%s key=%s socVersion=%s", strVal.c_str(), label.c_str(), key.c_str(), socVersion.c_str());` |
| 10 | IpcOpenEventHandle | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *event == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");` | 替换为 EE1013 内存分配失败宏 | `COND_RETURN_AND_MSG_OUTER((*event == nullptr), RT_ERROR_EVENT_NEW, ErrorCode::EE1013, sizeof(IpcEvent));` |

---

## 修改统计

- **EE1010 归属关系校验宏替换**: 4处
- **deviceId 转换失败错误信息统一**: 1处
- **RT_LOG → RT_LOG_INNER_MSG 替换**: 4处
- **EE1013 内存分配失败宏**: 1处

**总计**: 10个修改点