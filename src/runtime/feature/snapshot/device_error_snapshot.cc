/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "device/device_error_proc.hpp"
#include <memory>
#include <string>
#include "runtime.hpp"
#include "task.hpp"
#include "stub_task.hpp"

namespace cce {
namespace runtime {
namespace {
bool JudgeChipTypeforSnapshot(DevProperties properties, uint32_t tschVersion)
{
    bool snapshotFlag = false;
    if (properties.supportSnapshot == SupportSnapshot::SUPPORT) {
        snapshotFlag = true;
    } else if (properties.supportSnapshot == SupportSnapshot::SUPPORT_ON_HIGH_TS_VERSION &&
        tschVersion >= TS_VERSION_STREAM_TIMEOUT_SNAPSHOT) {
        snapshotFlag = true;
    }
    return snapshotFlag;
}

void PrintSnapshotInfo(TaskInfo * const tsk, char_t * const errStr, int32_t countNum)
{
    int32_t ret = 0;
    switch (tsk->type) {
        case TS_TASK_TYPE_EVENT_RECORD: {
            EventRecordTaskInfo * const recTask = &(tsk->u.eventRecordTaskInfo);
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", EventId=%d", recTask->eventid);
            break;
        }
        case TS_TASK_TYPE_STREAM_WAIT_EVENT: {
            EventWaitTaskInfo * const eventWaitTask = &(tsk->u.eventWaitTaskInfo);
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", EventId=%d", eventWaitTask->eventId);
            break;
        }
        case TS_TASK_TYPE_NOTIFY_RECORD: {
            NotifyRecordTaskInfo * const notifyRecordTask = &(tsk->u.notifyrecordTask);
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", NotifyId=%d", notifyRecordTask->notifyId);
            break;
        }
        case TS_TASK_TYPE_NOTIFY_WAIT: {
            NotifyWaitTaskInfo * const notifyWaitTask = &(tsk->u.notifywaitTask);
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", NotifyId=%u", notifyWaitTask->notifyId);
            break;
        }
        case TS_TASK_TYPE_KERNEL_AICORE: {
            std::string kernelNameStr;
            AicTaskInfo * const aicTask = &(tsk->u.aicTaskInfo);
            if ((aicTask != nullptr) && (aicTask->kernel != nullptr)) {
                kernelNameStr = aicTask->kernel->Name_();
            }
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", kernel_name=%s", kernelNameStr.c_str());
            break;
        }
        case TS_TASK_TYPE_KERNEL_AICPU: {
            ret = sprintf_s(errStr + countNum,
                (static_cast<size_t>(MSG_LENGTH) - static_cast<uint64_t>(countNum)),
                ", OpName=%s", tsk->stream->GetTaskTag(tsk->id).c_str());
            break;
        }
        default:
            break;
    }

    COND_RETURN_VOID(ret < 0, "sprintf_s failed, ret=%d.", ret);
}
}

bool DeviceErrorProc::IsPrintStreamTimeoutSnapshot()
{
    if (device_ == nullptr) {
        return false;
    }
    NULL_PTR_RETURN(deviceRingBufferAddr_, false);
    const std::unique_lock<std::mutex> lk(device_->GetErrProLock());
    if (!JudgeChipTypeforSnapshot(device_->GetDevProperties(), device_->GetTschVersion()) ||
        !device_->GetSnapshotFlag()) {
        RT_LOG(RT_LOG_INFO, "do not snapshot: chiptype=%d ts_version=%u snapshotflag=%d",
            Runtime::Instance()->GetChipType(), device_->GetTschVersion(), device_->GetSnapshotFlag());
        return false;
    }
    RT_LOG(RT_LOG_DEBUG, "check snapshot para ok: chiptype=%d ts_version=%u snapshotflag=%d",
        Runtime::Instance()->GetChipType(), device_->GetTschVersion(), device_->GetSnapshotFlag());
    return true;
}

rtError_t DeviceErrorProc::PrintStreamTimeoutSnapshotInfo()
{
    char_t errMsg[MSG_LENGTH + 1U] = {0U};
    char_t * const errStr = errMsg;
    int32_t countNum;
    rtError_t error;
    NULL_PTR_RETURN(device_, RT_ERROR_DEVICE_NULL);
    Driver * const devDrv = device_->Driver_();

    if (!IsPrintStreamTimeoutSnapshot()) {
        return RT_ERROR_NONE;
    }

    const std::unique_lock<std::mutex> lk(device_->GetErrProLock());
    std::unique_ptr<char[]> hostAddr(new (std::nothrow) char[sizeof(RtsTimeoutStreamSnapshot)]);
    NULL_PTR_RETURN(hostAddr, RT_ERROR_MEMORY_ALLOCATION);
    error = devDrv->MemCopySync(hostAddr.get(), static_cast<uint64_t>(snapshotLen_),
        device_->GetSnapshotAddr(), static_cast<uint64_t>(snapshotLen_), RT_MEMCPY_DEVICE_TO_HOST, false);
    ERROR_RETURN(error, "Failed to Memcpy snapshot from dev to host");
    RtsTimeoutStreamSnapshot *streamTaskInfo = RtPtrToPtr<RtsTimeoutStreamSnapshot *,  char_t *>(hostAddr.get());
    if ((streamTaskInfo->stream_num == 0U) || (streamTaskInfo->stream_num > MAX_STREAM_NUM_CLOUD)) {
        RT_LOG(RT_LOG_INFO, "get stream wait timeout snapshot stream_num:%hu", streamTaskInfo->stream_num);
        return RT_ERROR_NONE;
    }
    RT_LOG(RT_LOG_DEBUG, "get stream wait timeout snapshot stream_num:%hu ok", streamTaskInfo->stream_num);
    for (uint32_t i = 0U; i < streamTaskInfo->stream_num; i++) {
        (void)memset_s(errStr, sizeof(errMsg), 0U, sizeof(errMsg));
        const uint16_t streamId = streamTaskInfo->detailInfo[i].stream_id;
        const uint16_t taskId = streamTaskInfo->detailInfo[i].task_id;
        TaskInfo *tsk = GetTaskInfo(device_, static_cast<uint32_t>(streamId), static_cast<uint32_t>(taskId));
        if (tsk == nullptr) {
            RT_LOG(RT_LOG_ERROR, "stream_id=%hu task_id=%hu can not find", streamId, taskId);
            continue;
        }
        countNum = sprintf_s(errStr, static_cast<size_t>(MSG_LENGTH),
            "stream_id=%hu, task_id=%hu, taskType=%d (%s)",
            streamId, taskId, tsk->type, tsk->typeName);
        if ((countNum < 0) || (countNum > MSG_LENGTH)) {
            RT_LOG(RT_LOG_ERROR, "cpy countNum=%d error", countNum);
            continue;
        }
        PrintSnapshotInfo(tsk, errStr, countNum);
        RT_LOG(RT_LOG_ERROR, "%s.", errStr);
    }

    device_->SetSnapshotFlag(false);
    RT_LOG(RT_LOG_INFO, "get stream wait timeout snapshot suc, snapshotFlag=%d", device_->GetSnapshotFlag());
    return RT_ERROR_NONE;
}
}  // namespace runtime
}  // namespace cce
