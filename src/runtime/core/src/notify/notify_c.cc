/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "notify_c.hpp"
#include "notify_task.h"
#include "task_david.hpp"
#include "thread_local_container.hpp"
#include "inner_thread_local.hpp"
#include "error_message_manage.hpp"
#include "stream_david.hpp"
#include "profiler_c.hpp"
#include "rt_log.h"

namespace cce {
namespace runtime {

rtError_t NtyWait(Notify * const inNotify, Stream * const streamIn, const uint32_t timeOut, const bool isEndGraphNotify,
    Model* const captureModel)
{
    TaskInfo *waitTask = nullptr;
    rtError_t error = CheckTaskCanSend(streamIn);
    // [ENGINE_ERROR_RECTIFICATION] CheckTaskCanSend 失败属于用户错误，流状态不正确
     // zxx 接受
    COND_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1018,
        __func__, "stream is not in a valid state for sending tasks");
    uint32_t pos = 0xFFFFU;
    Stream *dstStm = streamIn;
    streamIn->StreamLock();
    error = AllocTaskInfoForCapture(&waitTask, streamIn, pos, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] AllocTaskInfoForCapture 失败可能是资源不足（用户错误）或内部错误
     // 此整改不正确 建议保持不动
    COND_PROC_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1013, streamIn->StreamUnLock();,
        std::to_string(sizeof(TaskInfo)).c_str());
    std::function<void()> const errRecycle = [&waitTask, &streamIn, &pos, &dstStm]() {
        TaskUnInitProc(waitTask);
        TaskRollBack(dstStm, pos);
        streamIn->StreamUnLock();
    };
    SaveTaskCommonInfo(waitTask, dstStm, pos);
    ScopeGuard tskErrRecycle(errRecycle);
    error = NotifyWaitTaskInit(waitTask, inNotify->GetNotifyId(), timeOut, nullptr, inNotify);
    // [ENGINE_ERROR_RECTIFICATION] NotifyWaitTaskInit 失败属于防御性编程场景，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "stream_id=%d NotifyWaitTask init failed, retCode=%#x",
        streamIn->Id_(), static_cast<uint32_t>(error));
    RT_LOG(RT_LOG_INFO, "stream_id=%d notify_id=%u.", streamIn->Id_(), inNotify->GetNotifyId());
    waitTask->stmArgPos = static_cast<DavidStream *>(dstStm)->GetArgPos();
    waitTask->u.notifywaitTask.isEndGraphNotify = isEndGraphNotify;
    waitTask->u.notifywaitTask.captureModel = captureModel;
    waitTask->needPostProc = isEndGraphNotify;

    error = DavidSendTask(waitTask, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] DavidSendTask 失败属于内部错误（驱动层），保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "stream_id=%d NotifyWaitTask submit failed, retCode=%#x",
        streamIn->Id_(), static_cast<uint32_t>(error));
    tskErrRecycle.ReleaseGuard();
    streamIn->StreamUnLock();
    SET_THREAD_TASKID_AND_STREAMID(dstStm->GetExposedStreamId(), waitTask->taskSn);
    error = SubmitTaskPostProc(dstStm, pos);
    // [ENGINE_ERROR_RECTIFICATION] SubmitTaskPostProc 失败属于内部错误，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "recycle fail, stream_id=%d, retCode=%#x.",
        streamIn->Id_(), static_cast<uint32_t>(error));
    return RT_ERROR_NONE;
}

rtError_t NtyRecord(Notify * const inNotify, Stream * const streamIn)
{
    // [ENGINE_ERROR_RECTIFICATION] 空指针检查属于用户错误，使用 EE1004 专用宏
     // zxx 接受
    NULL_PTR_RETURN_MSG_OUTER(streamIn, RT_ERROR_STREAM_NULL);
    TaskInfo *recordTask = nullptr;
    const int32_t streamId = streamIn->Id_();
    RT_LOG(RT_LOG_INFO, "notify_id=%u, device_id=%u.", inNotify->GetNotifyId(), streamIn->Device_()->Id_());

    uint64_t baseAddr = 0ULL;
    bool isIpc = false;
    if (inNotify->IsIpcNotify() && (inNotify->IsIpcCreator() == false)) {
        isIpc = true;
        baseAddr = inNotify->GetNotifyVaAddr();
    }
    SingleBitNotifyRecordInfo singleInfo = {isIpc, false, false, inNotify->IsPod(), MAX_UINT32_NUM, baseAddr, false};
    rtError_t error = CheckTaskCanSend(streamIn);
    // [ENGINE_ERROR_RECTIFICATION] CheckTaskCanSend 失败属于用户错误，流状态不正确
     // zxx 接受
    COND_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1018,
        __func__, "stream is not in a valid state for sending tasks");
    uint32_t pos = 0xFFFFU;
    Stream *dstStm = streamIn;
    std::function<void()> const errRecycle = [&recordTask, &streamIn, &pos, &dstStm]() {
        TaskUnInitProc(recordTask);
        TaskRollBack(dstStm, pos);
        streamIn->StreamUnLock();
    };
    streamIn->StreamLock();
    error = AllocTaskInfoForCapture(&recordTask, streamIn, pos, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] AllocTaskInfoForCapture 失败可能是资源不足（用户错误）或内部错误
     // zxx 整改的不对 建议保持现状
    COND_PROC_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1013, streamIn->StreamUnLock();,
        std::to_string(sizeof(TaskInfo)).c_str());
    SaveTaskCommonInfo(recordTask, dstStm, pos);
    error = NotifyRecordTaskInit(recordTask, inNotify->GetNotifyId(),
        static_cast<int32_t>(inNotify->GetDeviceId()), inNotify->GetPhyDevId(), &singleInfo,
        nullptr, static_cast<void *>(inNotify));
    ScopeGuard tskErrRecycle(errRecycle);
    // [ENGINE_ERROR_RECTIFICATION] NotifyRecordTaskInit 失败属于防御性编程场景，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "NotifyRecordTask init failed, retCode=%#x", static_cast<uint32_t>(error));
    recordTask->stmArgPos = static_cast<DavidStream *>(dstStm)->GetArgPos();
    error = DavidSendTask(recordTask, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] DavidSendTask 失败属于内部错误（驱动层），保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "NotifyRecordTask submit failed, retCode=%#x", static_cast<uint32_t>(error));
    tskErrRecycle.ReleaseGuard();
    streamIn->StreamUnLock();
    RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d, pos=%u, notify_id=%u",
        streamIn->Device_()->Id_(), streamId, pos, inNotify->GetNotifyId());
    SET_THREAD_TASKID_AND_STREAMID(dstStm->GetExposedStreamId(), recordTask->taskSn);
    error = SubmitTaskPostProc(dstStm, pos);
    // [ENGINE_ERROR_RECTIFICATION] SubmitTaskPostProc 失败属于内部错误，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "recycle fail, stream_id=%d, retCode=%#x.", streamId, static_cast<uint32_t>(error));
    return RT_ERROR_NONE;
}

rtError_t NtyReset(Notify * const inNotify, Stream * const streamIn)
{
    const int32_t streamId = streamIn->Id_();
    RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d, notify_id=%u, lastLocalId=%u, lastBaseAddr_=%#x.",
        streamIn->Device_()->Id_(), streamId, inNotify->GetNotifyId(), inNotify->GetLastLocalId(),
        inNotify->GetLastBaseAddr());

    if (inNotify->IsIpcNotify()) {
        // [ENGINE_ERROR_RECTIFICATION] IPC notify 不支持 reset，属于系统不支持，使用 EE1005
         // zxx 接受
        RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1005, "IPC notify reset");
        return RT_ERROR_TASK_NOT_SUPPORT;
    }
    TaskInfo *resetTask = nullptr;
    rtError_t error = CheckTaskCanSend(streamIn);
    // [ENGINE_ERROR_RECTIFICATION] CheckTaskCanSend 失败属于用户错误，流状态不正确
     // zxx 接受
    COND_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1018,
        __func__, "stream is not in a valid state for sending tasks");
    uint32_t pos = 0xFFFFU;
    Stream *dstStm = streamIn;
    std::function<void()> const errRecycle = [&resetTask, &streamIn, &pos, &dstStm]() {
        TaskUnInitProc(resetTask);
        TaskRollBack(dstStm, pos);
        streamIn->StreamUnLock();
    };
    streamIn->StreamLock();
    error = AllocTaskInfoForCapture(&resetTask, streamIn, pos, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] AllocTaskInfoForCapture 失败可能是资源不足（用户错误）或内部错误
     // zxx 整改的不对 建议保持现状
    COND_PROC_RETURN_AND_MSG_OUTER(error != RT_ERROR_NONE, error, ErrorCode::EE1013, streamIn->StreamUnLock();,
        std::to_string(sizeof(TaskInfo)).c_str());
    SaveTaskCommonInfo(resetTask, dstStm, pos);
    SingleBitNotifyRecordInfo singleInfo = {false, false, inNotify->GetLastIsPcie(), inNotify->IsPod(),
                                            inNotify->GetLastLocalId(), inNotify->GetLastBaseAddr(), true};
    error = NotifyResetTaskInit(resetTask, inNotify->GetNotifyId(), &singleInfo, static_cast<void *>(inNotify));
    ScopeGuard tskErrRecycle(errRecycle);
    // [ENGINE_ERROR_RECTIFICATION] NotifyResetTaskInit 失败属于防御性编程场景，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "NotifyResetTask init failed, retCode=%#x", static_cast<uint32_t>(error));
    resetTask->stmArgPos = static_cast<DavidStream *>(dstStm)->GetArgPos();
    error = DavidSendTask(resetTask, dstStm);
    // [ENGINE_ERROR_RECTIFICATION] DavidSendTask 失败属于内部错误（驱动层），保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "NotifyResetTask submit failed, retCode=%#x", static_cast<uint32_t>(error));
    tskErrRecycle.ReleaseGuard();
    streamIn->StreamUnLock();
    SET_THREAD_TASKID_AND_STREAMID(dstStm->GetExposedStreamId(), resetTask->taskSn);

    error = streamIn->Synchronize();
    // [ENGINE_ERROR_RECTIFICATION] Synchronize 失败属于内部错误，保持仅日志
     // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "Failed to synchronize notify reset Task, device_id=%u, streamId=%d, retCode=%#x",
        streamIn->Device_()->Id_(), streamIn->Id_(), static_cast<uint32_t>(error));
    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce