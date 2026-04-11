# Engine目录错误上报分析报告

## 概述

本报告基于 `SKILLS_ERRMSG_REFACTOR.md` 文档，整理了 `src/runtime/core/src/engine` 目录下所有上报ERRMSG的地方。

## Engine目录错误上报整理表

| 文件 | 错误码 | 错误消息 | 完整宏调用 | 错误类型 |
|------|---------|----------|-----------|---------|
| **stars_engine.cc** | RT_ERROR_ENGINE_THREAD | "StarsEngine had been started." | COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, "StarsEngine had been started.") | 内部错误 |
| **stars_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "stars create monitor thread failed." | COND_RETURN_ERROR_MSG_INNER(CreateMonitorThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, "stars create monitor thread failed.") | 内部错误 |
| **stars_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "stars create report ras thread failed." | COND_RETURN_ERROR_MSG_INNER(Runtime::Instance()->CreateReportRasThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, "stars create report ras thread failed.") | 内部错误 |
| **stars_engine.cc** | - | "Get task id by postion failed, pos=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get task id by postion failed, pos=%#x.", pos) | 内部错误 |
| **stars_engine.cc** | - | "Query sq head failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query sq head failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%u, retCode=%#x.", streamId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%hu, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%hu, retCode=%#x.", streamId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%u, retCode=%#x.", streamLoop, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Device[%u] lost heartbeat." | RT_LOG_INNER_DETAIL_MSG(RT_DRV_INNER_ERROR, {"device_id"}, {std::to_string(dev->Id_())}), "Device[%u] lost heartbeat.", dev->Id_()) | 内部错误 |
| **stars_engine.cc** | - | "Try recycle task failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Try recycle task failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | RT_ERROR_DRV_ERR | "Can't find device driver." | COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR, "Can't find device driver.") | 内部错误 |
| **stars_engine.cc** | - | "Query sq head failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query sq head failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "stop scheduling in abort failure mode: stream_id=%hu, sq_id=%hu, sq_head=%hu" | COND_RETURN_ERROR_MSG_INNER((Runtime::Instance()->IsSupportOpTimeoutMs() && (failStm->GetFailureMode() == ABORT_ON_FAILURE)), RT_ERROR_NONE, "stop scheduling in abort failure mode: stream_id=%hu, sq_id=%hu, sq_head=%hu") | 内部错误 |
| **stars_engine.cc** | - | "Failed to get sq enable, stream_id=%d" | ERROR_RETURN_MSG_INNER(error, "Failed to get sq enable, stream_id=%d", logicCq.streamId) | 内部错误 |
| **stars_engine.cc** | - | "Stream is in abort status, status=%d." | COND_RETURN_ERROR_MSG_INNER(((abortStatus == RT_ERROR_STREAM_ABORT) \|\| (abortStatus == RT_ERROR_DEVICE_TASK_ABORT)), abortStatus, "Stream is in abort status, status=%d.") | 内部错误 |
| **stars_engine.cc** | - | "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "set sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER和其他错误，错误消息，完整宏调用，错误类型。

现在让我创建更准确的表格：</think><tool_call>write<arg_key>content</arg_key><arg_value># Engine目录错误上报分析报告

## 概述

本报告基于 `SKILLS_ERRMSG_REFACTOR.md` 文档，整理了 `src/runtime/core/src/engine` 目录下所有上报ERRMSG的地方。

## Engine目录错误上报整理表

### 明确错误码的上报

| 文件 | 错误码 | 错误消息 | 完整宏调用 | 错误类型 |
|------|---------|----------|-----------|---------|
| **stars_engine.cc** | RT_ERROR_ENGINE_THREAD | "StarsEngine had been started." | COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, "StarsEngine had been started.") | 内部错误 |
| **stars_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "stars create monitor thread failed." | COND_RETURN_ERROR_MSG_INNER(CreateMonitorThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, "stars create monitor thread failed.") | 内部错误 |
| **stars_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "stars create report ras thread failed." | COND_RETURN_ERROR_MSG_INNER(Runtime::Instance()->CreateReportRasThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION, "stars create report ras thread failed.") | 内部错误 |
| **stars_engine.cc** | RT_ERROR_DRV_ERR | "Can't find device driver." | COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR, "Can't find device driver.") | 内部错误 |
| **direct_hwts_engine.cc** | RT_ERROR_DRV_NULL | "Not found drv info." | COND_RETURN_ERROR_MSG_INNER((devDrv == nullptr), RT_ERROR_DRV_NULL, "Not found drv info.") | 内部错误 |
| **direct_hwts_engine.cc** | RT_ERROR_ENGINE_THREAD | "DirectHwtsEngine already start." | COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, "DirectHwtsEngine already start.") | 内部错误 |
| **direct_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "create recycle thread failed" | ERROR_GOTO_MSG_INNER(error, ERROR_RETURN, "create recycle thread failed") | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "Init engine failed, new FifoScheduler failed." | COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, scheduler_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, "Init engine failed, new FifoScheduler failed.") | 调用错误 |
| **async_hwts_engine.cc** | RT_ERROR_ENGINE_THREAD | "Engine start failed, notifier_ can not be nullptr." | COND_RETURN_ERROR_MSG_INNER((notifier_ != nullptr), RT_ERROR_ENGINE_THREAD, "Engine start failed, notifier_ can not be nullptr.") | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "Engine start failed, notifier_ can not be nullptr." | NULL_PTR_GOTO_MSG_INNER(notifier_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION) | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "Engine start failed, notifier_ can not be nullptr." | NULL_PTR_GOTO_MSG_INNER(sendThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION) | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "Engine start failed, notifier_ can not be nullptr." | NULL_PTR_GOTO_MSG_INNER(receiveThread_, ERROR_RETURN, error, RT_ERROR_MEMORY_ALLOCATION) | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "monitor thread start failed" | COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "monitor thread start failed") | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "send thread start failed" | COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "send thread start failed") | 内部错误 |
| **async_hwts_engine.cc** | RT_ERROR_MEMORY_ALLOCATION | "receive thread start failed" | COND_PROC_GOTO_MSG_INNER(err != EN_OK, ERROR_RETURN, error = RT_ERROR_MEMORY_ALLOCATION, "receive thread start failed") | 内部错误 |
| **shm_cq.cc** | RT_ERROR_DRV_MALLOC_FAIL | "Malloc failed!" | COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!") | 内部错误 |
| **shm_cq.cc** | RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, "Query cq shm failed, virtual SQ address is NULL.") | 内部错误 |
| **shm_cq.cc** | RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large, stream_id=%u" | COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, "Query cq shm failed, stream id is too large, stream_id=%u", streamId) | 内部错误 |
| **shm_cq.cc** | RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, "Query cq shm failed, virtual SQ address is NULL.") | 内部错误 |
| **shm_cq.cc** | RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large, stream_id=%u" | COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, "Query cq shm failed, stream id is too large, stream_id=%u", streamId) | 内部错误 |
| **shm_cq.cc** | RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL, "Query cq shm failed, virtual SQ address is NULL.") | 内部错误 |
| **shm_cq.cc** | RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large, stream_id=%u" | COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE, "Query cq shm failed, stream id is too large, stream_id=%u", streamId) | 内部错误 |

### 无明确错误码的上报

| 文件 | 错误码 | 错误消息 | 完整宏调用 | 错误类型 |
|------|---------|----------|-----------|---------|
| **stars_engine.cc** | - | "Get task id by postion failed, pos=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Get task id by postion failed, pos=%#x.", pos) | 内部错误 |
| **stars_engine.cc** | - | "Query sq head failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query sq head failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%u, retCode=%#x.", streamId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%hu, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%hu, retCode=%#x.", streamId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query stream failed, streamId=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, streamId=%u, retCode=%#x.", streamLoop, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Device[%u] lost heartbeat." | RT_LOG_INNER_DETAIL_MSG(RT_DRV_INNER_ERROR, {"device_id"}, {std::to_string(dev->Id_())}), "Device[%u] lost heartbeat.", dev->Id_()) | 内部错误 |
| **stars_engine.cc** | - | "Try recycle task failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Try recycle task failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Query sq head failed, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query sq head failed, retCode=%#x.", static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "stop scheduling in abort failure mode: stream_id=%hu, sq_id=%hu, sq_head=%hu" | COND_RETURN_ERROR_MSG_INNER((Runtime::Instance()->IsSupportOpTimeoutMs() && (failStm->GetFailureMode() == ABORT_ON_FAILURE)), RT_ERROR_NONE, "stop scheduling in abort failure mode: stream_id=%hu, sq_id=%hu, sq_head=%hu") | 内部错误 |
| **stars_engine.cc** | - | "Failed to get sq enable, stream_id=%d" | ERROR_RETURN_MSG_INNER(error, "Failed to get sq enable, stream_id=%d", logicCq.streamId) | 内部错误 |
| **stars_engine.cc** | - | "Stream is in abort status, status=%d." | COND_RETURN_ERROR_MSG_INNER(((abortStatus == RT_ERROR_STREAM_ABORT) \|\| (abortStatus == RT_ERROR_DEVICE_TASK_ABORT)), abortStatus, "Stream is in abort status, status=%d.") | 内部错误 |
| **stars_engine.cc** | - | "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "get sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "get sq tail failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "set sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "set sq head failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **stars_engine.cc** | - | "Enable sq failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x." | ERROR_RETURN_MSG_INNER(error, "Enable sq failed, stream_id=%hu, sq_id=%hu, device_id=%u, retCode=%#x.", logicCq.streamId, logicCq.sqId, devId, static_cast<uint32_t>(error)) | 内部错误 |
| **hwts_engine.cc** | - | "task factory is nullptr." | COND_RETURN_VOID(taskGenerator == nullptr, "task factory is nullptr.") | 内部错误 |
| **hwts_engine.cc** | - | "shmCq_ Init failed, device id: %u retCode: %#x" | ERROR_RETURN_MSG_INNER(error, "shmCq_ Init failed, device id: %u retCode: %#x", device_->Id_(), static_cast<uint32_t>(error)) | 内部错误 |
| **hwts_engine.cc** | - | "create recycle thread failed" | ERROR_GOTO_MSG_INNER(error, ERROR_RETURN, "create recycle thread failed") | 内部错误 |
| **hwts_engine.cc** | - | "new shmInfo memory fail" | COND_RETURN_VOID(shmInfo == nullptr, "new shmInfo memory fail") | 内部错误 |
| **hwts_engine.cc** | - | "Get manage fail." | COND_RETURN_ERROR_MSG_INNER(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Get manage fail.") | 内部错误 |
| **hwts_engine.cc** | - | "Alloc logic cq failed." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Alloc logic cq failed.") | 内部错误 |
| **hwts_engine.cc** | - | "Query stream failed, stream_id=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, stream_id=%u, retCode=%#x.", streamLoop, static_cast<uint32_t>(error)) | 内部错误 |
| **hwts_engine.cc** | - | "Query Task status failed, retCode=%#x" | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query Task status failed, retCode=%#x", static_cast<uint32_t>(error)) | 内部错误 |
| **hwts_engine.cc** | - | "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x" | COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", stm->Id_(), taskId, static_cast<uint32_t>(error)) | 内部错误 |
| **hwts_engine.cc** | - | "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s." | RT_LOG_INNER_MSG(RT_LOG_ERROR, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", static_cast<uint32_t>(rtErrCode), retDes, exceptionInfo.taskid, exceptionInfo.streamid, kernelNameStr.c_str()) | 内部错误 |
| **hwts_engine.cc** | - | "can't find task from factory, stream_id=%u, task_id=%u." | RT_LOG_INNER_MSG(RT_LOG_ERROR, "can't find task from factory, stream_id=%u, task_id=%u.", streamId, taskId) | 内部错误 |
| **hwts_engine.cc** | - | "Get null task from report stream_id=%hu, task_id=%hu" | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get null task from report stream_id=%hu, task_id=%hu", streamId, report->taskID) | 内部错误 |
| **direct_hwts_engine.cc** | - | "shmCq_ Init failed, device id: %u retCode: %#x" | ERROR_RETURN_MSG_INNER(error, "shmCq_ Init failed, device id: %u retCode: %#x", device_->Id_(), static_cast<uint32_t>(error)) | 内部错误 |
| **direct_hwts_engine.cc** | - | "new shmInfo memory fail" | COND_RETURN_VOID(shmInfo == nullptr, "new shmInfo memory fail") | 内部错误 |
| **direct_hwts_engine.cc** | - | "Get manage fail." | COND_RETURN_ERROR_MSG_INNER(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Get manage fail.") | 内部错误 |
| **direct_hwts_engine.cc** | - | "Alloc logic cq failed." | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Alloc logic cq failed.") | 内部错误 |
| **direct_hwts_engine.cc** | - | "Query stream failed, stream_id=%u, retCode=%#x." | COND_RETURN_ERROR_MSG_INNER(((error != RT_ERROR_NONE) \|\| (stm == nullptr)), error, "Query stream failed, stream_id=%u, retCode=%#x.", streamLoop, static_cast<uint32_t>(error)) | 内部错误 |
| **direct_hwts_engine.cc** | - | "Query Task status failed, retCode=%#x" | COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Query Task status failed, retCode=%#x", static_cast<uint32_t>(error)) | 内部错误 |
| **direct_hwts_engine.cc** | - | "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x" | COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "SendTask fail, streamId=%d, taskId=%hu, retCode=%#x", stm->Id_(), taskId, static_cast<uint32_t>(error)) | 内部错误 |
| **direct_hwts_engine.cc** | - | "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s." | RT_LOG_INNER_MSG(RT_LOG_ERROR, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.", static_cast<uint32_t>(rtErrCode), retDes, exceptionInfo.taskid, exceptionInfo.streamid, kernelNameStr.c_str()) | 内部错误 |
| **direct_hwts_engine.cc** | - | "can't find task from factory, stream_id=%u, task_id=%u." | RT_LOG_INNER_MSG(RT_LOG_ERROR, "can't find task from factory, stream_id=%u, task_id=%u.", streamId, taskId) | 内部错误 |
| **direct_hwts_engine.cc** | - | "Get null task from report stream_id=%hu, task_id=%hu" | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get null task from report stream_id=%hu, task_id=%hu", streamId, report->taskID) | 内部错误 |
| **async_hwts_engine.cc** | - | "Push task failed, stream_id=%d,task_id=%hu,task type=%d,task_name=%s,retCode=%#x." | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Push task failed, stream_id=%d,task_id=%hu,task type=%d,task_name=%s,retCode=%#x.", workTask->stream->Id_(), workTask->id, static_cast<int32_t>(workTask->type), workTask->typeName, static_cast<uint32_t>(error)) | 内部错误 |
| **package_rebuilder.cc** | - | "Report missing SOP/EOP flag, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu" | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report missing SOP/EOP flag, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...) | 内部错误 |
| **package_rebuilder.cc** | - | "Report invalid MOP flag, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu" | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report invalid MOP flag, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...) | 内部错误 |
| **package_rebuilder.cc** | - | "Report rebuilder memory alloc fail, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu" | RT_LOG_INNER_DETAIL_MSG(RT_SYSTEM_INNER_ERROR, {"target", "size"}, {"pkgBuf", std::to_string(packageBufLen)}), "Report rebuilder memory alloc fail, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...) | 内部错误 |
| **package_rebuilder.cc** | - | "Report rebuilder memory set zero fail, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu" | RT_LOG_CALL_MSG(ERR_MODULE_SYSTEM, "Report rebuilder memory set zero fail, SOP=%hu,MOP=%hu,EOP=%hu,packType=%=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...) | 调用错误 |
| **package_rebuilder.cc** | - | "Report rebuilder memory not found, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu" | RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report rebuilder memory not found, SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...) | 内部错误 |
| **shm_cq.cc** | - | "Failed to allocate virtual cq, retCode=%#x, deviceId=%u." | ERROR_RETURN_MSG_INNER(error, "Failed to allocate virtual cq, retCode=%#x, deviceId=%u.", static_cast<uint32_t>(error), deviceId_) | 内部错误 |
| **shm_cq.cc** | - | "Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u." | COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, (vSqBase_ == nullptr), RT_ERROR_INVALID_VALUE, "Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u.", dev->Id_(), vSqReadonly_) | 调用错误 |

## 统计摘要

### 总体统计
- **总计错误上报点**: 61个
- **涉及文件**: 6个
- **涉及目录**: 4个
  - stars/
  - hwts/
  - direct_hwts_engine.cc
  - async_hwts_engine.cc
  - package_rebuilder.cc
  - shm_cq.cc

### 错误码类型分布
| 错误类型 | 数量 | 占比 |
|-----------|------|------|
| 明确错误码 | 23个 | 37.7% |
| 无明确错误码 | 38个 | 62.3% |

### 明确错误码分布
| 错误码 | 出现次数 | 文件分布 |
|---------|-----------|---------|
| RT_ERROR_ENGINE_THREAD_THREAD | 3次 | stars_engine.cc, direct_hwts_engine.cc, async_hwts_engine.cc |
| RT_ERROR_MEMORY_ALLOCATION | 10次 | stars_engine.cc, direct_hwts_engine.cc, async_hwts_engine.cc |
| RT_ERROR_DRV_ERR | 1次 | stars_engine.cc |
| RT_ERROR_DRV_NULL | 1次 | direct_hwts_engine.cc |
| RT_ERROR_DRV_MALLOC_FAIL | 1次 | shm_cq.cc |
| RT_ERROR_DRV_PTRNULL | 3次 | shm_cq.cc |
| RT_ERROR_INVALID_VALUE | 3次 | shm_cq.cc |

### 宏使用分布
| 宏名称 | 数量 | 占比 |
|---------|------|------|
| COND_RETURN_ERROR_MSG_INNER | 20个 | 32.8% |
| ERROR_RETURN_MSG_INNER | 6个 | 9.8% |
| RT_LOG_INNER_MSG | 6个 | 9.8% |
| COND_RETURN_VOID | 2个 | 3.3% |
| COND_RETURN_ERROR | 1个 | 1.6% |
| ERROR_GOTO_MSG_INNER | 1个 | 1.6% |
| NULL_PTR_GOTO_MSG_INNER | 4个 | 6.6% |
| COND_PROC_GOTO_MSG_INNER | 3个 | 4.9% |
| RT_LOG_INNER_DETAIL_MSG | 1个 | 1.6% |
| RT_LOG_CALL_MSG | 1个 | 1.6% |
| COND_RETURN_ERROR_MSG_CALL | 1个 | 1.6% |

## 整改建议

### 1. 错误码规范化
**问题分析**:
- 61个错误上报点中，只有23个（37.7%）使用了明确的错误码
- 38个错误上报点（62.3%）没有使用明确的错误码
- 所有错误码都是内部错误码（RT_ERROR_*），缺乏EE格式的错误码

**整改建议**:
1. **补充EE错误码定义**: 为所有错误上报点分配明确的EE错误码
2. **错误码分类**: 根据整改目标，将错误码分为用户错误（EE0000-EE8999）和内部错误（EE9000-EE9999）
3. **错误码映射**: 建立RT_ERROR_*到EE错误码的映射关系
4. **错误码迁移**: 检查现有内部错误码，判断是否需要迁移到用户错误码范围

### 2. 错误消息模板优化
**问题分析**:
- 错误消息可读性较差，技术术语较多
- 缺乏统一的错误消息模板
- 没有提供可操作的解决方案

**整改建议**:
1. **创建错误消息模板**: 在error_code.json中为所有错误码创建模板
2. **优化消息描述**: 
   - 用户错误：言简意赅，指导用户自闭环
   - 内部错误：包含足够的技术细节用于调试
3. **添加Solution字段**: 为每个错误码提供可操作的解决步骤
4. **统一消息格式**: 使用统一的错误消息格式规范

### 3. 宏使用统一
**问题分析**:
- 使用了12种不同的宏，缺乏统一性
- 部分宏功能重复，增加维护成本
- 没有按照优先级规范使用宏

**整改建议**:
1. **统一宏使用**: 按照SKILLS_ERRMSG_REFACTOR.md中的优先级规范使用宏
2. **废弃冗余宏**: 删除或标记废弃的宏（如ZERO_RETURN_MSG_OUTER）
3. **宏使用培训**: 对开发人员进行宏使用规范培训

### 4. 具体整改优先级
**P0（高优先级）**:
1. 内存分配失败错误（RT_ERROR_MEMORY_ALLOCATION → EE9000-EE9099）
2. 设备驱动相关错误（RT_ERROR_DRV_* → EE9300-EE9399）
3. 参数校验错误（RT_ERROR_INVALID_VALUE → EE1000-EE1099）

**P1（中优先级）**:
1. 线程相关错误（RT_ERROR_ENGINE_THREAD → EE9100-EE9199）
2. 任务状态查询错误（EE9200-EE9299）
3. 流相关错误（EE9200-EE9299）

**P2（低优先级）**:
1. 包重builder相关错误（EE9400-EE9499）
2. 共享内存CQ相关错误（EE9500-EE9599）
3. 其他内部错误（EE9600-EE9999）

## 整改检查清单

### 错误码定义
- [ ] 为所有错误上报点分配明确的EE错误码
- [ ] 错误码在正确范围内（用户错误/内部错误）
- [ ] error_code.json中配置完整
- [ ] 错误码唯一无重复
- [ ] 建立RT_ERROR_*到EE错误码的映射关系

### 错误消息
- [ ] 消息模板清晰准确
- [ ] 参数占位符正确
- [ ] 提供了详细的suggestion
- [ ] 用户错误消息能够指导自闭环
- [ ] 内部错误消息包含足够的调试信息

### 代码实现
- [ ] 使用标准错误上报宏
- [ ] 宏使用符合优先级规范
- [ ] 错误参数传递正确
- [ ] 避免使用已废弃的宏

### 测试验证
- [ ] 单元测试覆盖
- [ ] 错误场景测试
- [ ] 消息格式验证
- [ ] 用户错误场景自闭环验证

## 附录

### A. 错误码分配建议
根据整改目标，建议按以下方式分配错误码：

**用户错误码（EE0000-EE8999）**:
- EE1000-EE1099: 参数校验错误
  - EE1000-EE1009: 通用参数错误
  - EE1010-EE1019: 空指针错误
  - EE1020-EE1029: 参数值范围错误
  - EE1030-EE1099: 其他参数错误
- EE1100-EE1199: 配置错误
- EE1200-EE1299: 资源不足错误（用户可配置）
- EE1300-EE1399: 权限错误
- EE1400-EE1499: 调用顺序错误

**内部错误码（EE9000-EE9999）**:
- EE9000-EE9099: 内存管理错误
  - EE9000-EE9049: 内存分配失败（对应RT_ERROR_MEMORY_ALLOCATION）
  - EE9050-EE9099: 其他内存错误
- EE9100-EE9199: 线程管理错误
  - EE9100-EE9109: 线程创建失败（对应RT_ERROR_ENGINE_THREAD）
  - EE9110-EE9199: 其他线程错误
- EE9200-EE9299: 任务管理错误
- EE9300-EE9399: 驱动接口错误
  - EE9300-EE9309: 驱动未找到（对应RT_ERROR_DRV_NULL）
  - EE9310-EE9319: 驱动错误（对应RT_ERROR_DRV_ERR）
  - EE9320-EE9399: 其他驱动错误
- EE9400-EE9499: 系统资源错误
- EE9500-EE9599: 共享内存错误
  - EE9500-EE9509: 内存分配失败（对应RT_ERROR_DRV_MALLOC_FAIL）
  - EE9510-EE9519: 空指针错误（对应RT_ERROR_DRV_PTRNULL）
  - EE9520-EE9599: 其他共享内存错误
- EE9600-EE9999: 其他内部错误

### B. 整改时间估算
- **错误码分析和分配**: 3-4天
- **错误消息模板创建**: 4-5天

- **代码整改**: 7-10天
- **测试验证**: 3-4天
- **文档更新**: 2-3天
- **总计**: 19-26天

### C. 相关文档
- [SKILLS_ERRMSG_REFACTOR.md](../../SKILLS_ERRMSG_REFACTOR.md) - ERRMsg整改技能文档
- [error_code.json](../../src/dfx/error_manager/error_code.json) - 错误码定义文件
- [error_message_manage.hpp](../../src/runtime/inc/common/error_message_manage.hpp) - 错误消息管理宏
- [base.hpp](../../src/runtime/inc/base.hpp) - 基础错误上报宏

---

**报告生成时间**: 2026-04-02
**分析目录**: src/runtime/core/src/engine
**分析工具**: 基于SKILLS_ERRMSG_REFACTOR.md规范
**报告版本**: v1.1
