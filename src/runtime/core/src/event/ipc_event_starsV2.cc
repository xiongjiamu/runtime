/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
// [ENGINE_ERROR_RECTIFICATION] 整改总结：本文件需整改2处
// 整改位置：Line 19, 84 (NULL_PTR_RETURN_MSG)
// 整改类型：用户错误整改2处（EE1004 空指针检查）
// 其他错误处理保持不变（内部错误和防御性编程）
#include "ipc_event.hpp"
#include "task_david.hpp"
#include "common/internal_error_define.hpp"
#include "inner_thread_local.hpp"
#include "thread_local_container.hpp"
namespace cce {
namespace runtime {
rtError_t IpcEvent::IpcEventRecordStarsV2(Stream * const stm)
{
    // [ENGINE_ERROR_RECTIFICATION] 用户错误：stm为nullptr（空指针检查）
    // 原因: stream参数为空是用户传入参数错误，应上报用户错误
    // 原代码使用: NULL_PTR_RETURN_MSG (仅日志，不上报结构化错误)
    // 应改为: NULL_PTR_RETURN_MSG_OUTER (用户错误上报)
    // 错误码: ErrorCode::EE1004 (空指针检查)
    // 整改示例:
    // NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_STREAM_NULL);
    // zxx 接受
    NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL);
    Device * const dev = stm->Device_();
    rtError_t error = CheckTaskCanSend(stm);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：CheckTaskCanSend失败（内部调用）
    // 原因: CheckTaskCanSend是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "stream_id=%d check failed, retCode=%#x.",
        stm->Id_(), static_cast<uint32_t>(error));

    TaskInfo *tsk = nullptr;
    uint32_t pos = 0xFFFFU;
    stm->StreamLock();

    error = AllocTaskInfo(&tsk, stm, pos);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：AllocTaskInfo失败（内部调用）
    // 原因: AllocTaskInfo是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error,
        stm->StreamUnLock();,
        "Failed to alloc task when ipc record, stream_id=%d, retCode=%#x.", stm->Id_(), static_cast<uint32_t>(error));

    uint16_t curIndex = 0U;
    error = GetIpcRecordIndex(&curIndex);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：GetIpcRecordIndex失败（内部调用）
    // 原因: GetIpcRecordIndex是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error, 
        TaskRollBack(stm, pos);
        stm->StreamUnLock();,
        "context is abort, status=%#x.", static_cast<uint32_t>(error));
    
    SaveTaskCommonInfo(tsk, stm, pos);

    uint8_t* addr = RtPtrToPtr<uint8_t*>(currentDeviceMem_) + curIndex;
    error = MemWriteValueTaskInit(tsk, RtPtrToPtr<void*>(addr), static_cast<uint64_t>(1U));
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：MemWriteValueTaskInit失败（内部调用）
    // 原因: MemWriteValueTaskInit是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error,
        TaskRollBack(stm, pos);
        stm->StreamUnLock();
        IpcVaLock();
        ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]--;
        IpcEventCountSub();
        IpcVaUnLock();,
        "mem write value init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
        stm->Id_(), tsk->id, static_cast<uint32_t>(error));
   
    tsk->typeName = "IPC_RECORD";
    tsk->type = TS_TASK_TYPE_IPC_RECORD;
    MemWriteValueTaskInfo *memWriteValueTask = &tsk->u.memWriteValueTask;
    memWriteValueTask->curIndex = curIndex;
    memWriteValueTask->event = this;
    memWriteValueTask->awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_8BIT;

    error = DavidSendTask(tsk, stm);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：DavidSendTask失败（内部调用）
    // 原因: DavidSendTask是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error,
        TaskUnInitProc(tsk);
        TaskRollBack(stm, pos);
        stm->StreamUnLock();,
        "Failed to submit ipc record task, retCode=%#x.", static_cast<uint32_t>(error));

    stm->StreamUnLock();

    SET_THREAD_TASKID_AND_STREAMID(stm->Id_(), tsk->taskSn);
    error = SubmitTaskPostProc(stm, pos);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：SubmitTaskPostProc失败（内部调用）
    // 原因: SubmitTaskPostProc是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "recycle fail, stream_id=%d, retCode=%#x.",
    stm->Id_(), static_cast<uint32_t>(error));

    eventStatus_ = INIT;
    RT_LOG(RT_LOG_INFO, "ipc event task submit success, device_id=%u, stream_id=%d, task_id=%hu, event_id=%u",
        dev->Id_(), stm->Id_(), tsk->id, curIndex);
    return RT_ERROR_NONE;
}

rtError_t IpcEvent::IpcEventWaitStarsV2(Stream * const stm)
{
    // [ENGINE_ERROR_RECTIFICATION] 用户错误：stm为nullptr（空指针检查）
    // 原因: stream参数为空是用户传入参数错误，应上报用户错误
    // 原代码使用: NULL_PTR_RETURN_MSG (仅日志，不上报结构化错误)
    // 应改为: NULL_PTR_RETURN_MSG_OUTER (用户错误上报)
    // 错误码: ErrorCode::EE1004 (空指针检查)
    // 整改示例:
    // NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_STREAM_NULL);
    // zxx 接受
    NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL);
    Device * const dev = stm->Device_();
    rtError_t error = CheckTaskCanSend(stm);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：CheckTaskCanSend失败（内部调用）
    // 原因: CheckTaskCanSend是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "stream_id=%d check failed, retCode=%#x.",
        stm->Id_(), static_cast<uint32_t>(error));

    uint16_t curIndex;
    IpcVaLock();
    if (ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex] == 0U) {
        IpcVaUnLock();
        RT_LOG(RT_LOG_INFO, "currentIndex is zero, record finished or wait first, return success.");
        return RT_ERROR_NONE;
    }
    ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]++;
    curIndex = ipcHandleVa_->currentIndex;
    IpcEventCountAdd();
    IpcVaUnLock();

    TaskInfo *tsk = nullptr;
    uint32_t pos = 0xFFFFU;
    stm->StreamLock();

    error = AllocTaskInfo(&tsk, stm, pos, MEM_WAIT_V2_SQE_NUM);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：AllocTaskInfo失败（内部调用）
    // 原因: AllocTaskInfo是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    if (error != RT_ERROR_NONE) {
        stm->StreamUnLock();
        IpcVaLock();
        ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]--;
        IpcEventCountSub();
        IpcVaUnLock();    
        ERROR_RETURN_MSG_INNER(error, "Failed to alloc task when ipc wait, stream_id=%d, retCode=%#x.",
            stm->Id_(), static_cast<uint32_t>(error));
    }

    SaveTaskCommonInfo(tsk, stm, pos, MEM_WAIT_V2_SQE_NUM);

    uint8_t* addr = RtPtrToPtr<uint8_t*>(currentDeviceMem_) + curIndex;
    error = MemWaitValueTaskInit(tsk, RtPtrToPtr<void*>(addr), 1, 0x0);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：MemWaitValueTaskInit失败（内部调用）
    // 原因: MemWaitValueTaskInit是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error,
        TaskRollBack(stm, pos);
        stm->StreamUnLock();
        IpcVaLock();
        ipcHandleVa_->deviceMemRef[ipcHandleVa_->currentIndex]--;
        IpcEventCountSub();
        IpcVaUnLock();,
        "mem wait value init failed, stream_id=%d, task_id=%hu, retCode=%#x.", stm->Id_(), tsk->id, static_cast<uint32_t>(error));

    tsk->typeName = "IPC_WAIT";
    tsk->type = TS_TASK_TYPE_IPC_WAIT;
    MemWaitValueTaskInfo *memWaitValueTask = &tsk->u.memWaitValueTask;
    memWaitValueTask->curIndex = curIndex;
    memWaitValueTask->event = this;
    memWaitValueTask->awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_8BIT;

    error = DavidSendTask(tsk, stm);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：DavidSendTask失败（内部调用）
    // 原因: DavidSendTask是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_PROC_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_PROC_RETURN_MSG_INNER(error,
        TaskUnInitProc(tsk);
        TaskRollBack(stm, pos);
        stm->StreamUnLock();,
        "Failed to submit ipc wait task, retCode=%#x.", static_cast<uint32_t>(error));
    stm->StreamUnLock();

    SET_THREAD_TASKID_AND_STREAMID(stm->Id_(), tsk->taskSn);
    error = SubmitTaskPostProc(stm, pos);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：SubmitTaskPostProc失败（内部调用）
    // 原因: SubmitTaskPostProc是内部函数调用失败，不应由用户感知
    // 当前使用: ERROR_RETURN_MSG_INNER (仅日志，不上报结构化错误)
    // 整改建议: 保持不变（内部错误，仅打印日志）
    // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "SubmitTaskPostProc failed, stream_id=%d, retCode=%#x.",
        stm->Id_(), static_cast<uint32_t>(error));

    RT_LOG(RT_LOG_INFO, "ipc wait task submit success, device_id=%u, stream_id=%d, task_id=%hu, event_id=%u",
        dev->Id_(), stm->Id_(), tsk->id, curIndex);
    return RT_ERROR_NONE;
}

} // namespace runtime
} // namespace cce
