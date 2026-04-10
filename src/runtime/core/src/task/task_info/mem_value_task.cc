/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "memory_task.h"
#include "stream.hpp"
#include "runtime.hpp"
#include "context.hpp"
#include "task_manager.h"
#include "error_code.h"
#include "task_execute_time.h"
#include "stars_cond_isa_helper.hpp"
#include "inner_thread_local.hpp"
#include "event.hpp"

namespace cce {
namespace runtime {
namespace {
constexpr uint8_t MEM_WAIT_SQE_INDEX_0 = 0U;
constexpr uint8_t MEM_WAIT_SQE_INDEX_1 = 1U;
constexpr uint8_t MEM_WAIT_SQE_INDEX_2 = 2U;
constexpr uint8_t MEM_WAIT_SQE_INDEX_3 = 3U;
constexpr uint32_t MEM_WAIT_SQE_NUM = 4U;
constexpr uint32_t MEM_WAIT_SPLIT_SIZE = 8192U;
constexpr uint32_t FUNC_CALL_INSTR_ALIGN_SIZE = 256U;
constexpr uint32_t MEM_WAIT_WRITE_VALUE_ADDRESS_LEN = 64U;
} // namespace

#if F_DESC("MemWriteValueTask")
rtError_t MemWriteValueTaskInit(TaskInfo* taskInfo, const void* const devAddr, const uint64_t value)
{
    TaskCommonInfoInit(taskInfo);
    MemWriteValueTaskInfo* memWriteValueTask = &taskInfo->u.memWriteValueTask;
    memWriteValueTask->devAddr = RtPtrToValue(devAddr);
    memWriteValueTask->value = value;

    return RT_ERROR_NONE;
}

void ConstructSqeForMemWriteValueTask(TaskInfo* taskInfo, rtStarsSqe_t* const command)
{
    Stream* const stream = taskInfo->stream;
    RtStarsWriteValueSqe* const sqe = &(command->writeValueSqe);

    (void)memset_s(sqe, sizeof(rtStarsSqe_t), 0, sizeof(rtStarsSqe_t));
    sqe->header.type = RT_STARS_SQE_TYPE_WRITE_VALUE;
    sqe->header.ie = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.pre_p = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.post_p = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.wr_cqe = stream->GetStarsWrCqeFlag();
    sqe->header.rt_stream_id = static_cast<uint16_t>(stream->Id_());
    sqe->header.task_id = taskInfo->id;

    sqe->va = 1U;
    sqe->kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;
    sqe->awsize = taskInfo->u.memWriteValueTask.awSize;

    const uint64_t value = taskInfo->u.memWriteValueTask.value;
    const uint64_t devAddr = taskInfo->u.memWriteValueTask.devAddr;
    if (devAddr == 0ULL) {
        sqe->header.type = RT_STARS_SQE_TYPE_INVALID;
        return;
    }
    sqe->write_value_part0 = static_cast<uint32_t>(value & MASK_32_BIT);
    sqe->write_value_part1 = static_cast<uint32_t>((value >> UINT32_BIT_NUM) & MASK_32_BIT);
    sqe->write_addr_low = static_cast<uint32_t>(devAddr & MASK_32_BIT);
    sqe->write_addr_high = static_cast<uint32_t>((devAddr >> UINT32_BIT_NUM) & MASK_17_BIT);

    PrintSqe(command, "MemWriteValueTask");
    RT_LOG(
        RT_LOG_INFO, "MemWriteValueTask stream_id=%d, task_id=%hu, devAddr=%#" PRIx64 ", value:%#" PRIx64,
        stream->Id_(), taskInfo->id, devAddr, value);
}

void DoCompleteSuccessForIpcRecordTask(TaskInfo* taskInfo, const uint32_t devId)
{
    MemWriteValueTaskInfo* memWriteValueTask = &taskInfo->u.memWriteValueTask;
    Stream* const stream = taskInfo->stream;
    COND_RETURN_VOID(memWriteValueTask->event == nullptr, "event is nullptr");
    IpcEvent* event = dynamic_cast<IpcEvent*>(memWriteValueTask->event);
    COND_RETURN_VOID(event == nullptr, "dynamic_cast failed: event is not IpcEvent");
    IpcHandleVa* vaHandle = event->GetIpcHandleVa();
    COND_RETURN_VOID(event->GetIpcHandleVa() == nullptr, "ipcHandleVa is nullptr");
    uint16_t curIndex = memWriteValueTask->curIndex;
    event->IpcVaLock();
    if (vaHandle->deviceMemRef[curIndex] > 0U) {
        vaHandle->deviceMemRef[curIndex]--;
    } else {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, event_id=%u, current_id=%u, count already is zero", devId, curIndex,
            vaHandle->currentIndex);
    }
    if (vaHandle->deviceMemRef[curIndex] == 0U) {
        uint8_t* addr = event->GetCurrentHostMem() + curIndex;
        event->SetIpcFinished();
        (void)memset_s(RtPtrToPtr<void*>(addr), sizeof(uint8_t), 0, sizeof(uint8_t));
    }
    event->IpcEventCountSub();
    event->IpcVaUnLock();

    IpcEventDestroy(&event, MAX_INT32_NUM, false);
    RT_LOG(
        RT_LOG_INFO, "ipc record complete device_id=%u, stream_id=%d, task_id=%hu, event_id=%u", devId, stream->Id_(),
        taskInfo->id, curIndex);
}

#endif #if F_DESC("MemWaitValueTask")
void MemWaitTaskUnInit(TaskInfo* taskInfo)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    if (memWaitValueTask->baseFuncCallSvmMem != nullptr) {
        const auto dev = taskInfo->stream->Device_();
        if (taskInfo->type != TS_TASK_TYPE_CAPTURE_WAIT) {
            (void)dev->Driver_()->DevMemFree(memWaitValueTask->baseFuncCallSvmMem, dev->Id_());
        }
        memWaitValueTask->baseFuncCallSvmMem = nullptr;
        memWaitValueTask->funcCallSvmMem2 = nullptr;
        memWaitValueTask->writeValueAddr = nullptr;
    }

    if (memWaitValueTask->profDisableStatusAddr != 0UL) {
        const auto dev = taskInfo->stream->Device_();
        (void)dev->Driver_()->DevMemFree(RtValueToPtr<void*>(memWaitValueTask->profDisableStatusAddr), dev->Id_());
        memWaitValueTask->profDisableStatusAddr = 0UL;
    }

    memWaitValueTask->funCallMemSize2 = 0UL;
}

void StarsV2IpcEventWaitTaskUnInit(TaskInfo* taskInfo)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    Stream* const stream = taskInfo->stream;
    COND_RETURN_VOID(memWaitValueTask->event == nullptr, "event is nullptr");
    IpcEvent* event = dynamic_cast<IpcEvent*>(memWaitValueTask->event);
    COND_RETURN_VOID(event == nullptr, "dynamic_cast failed: event is not IpcEvent");
    IpcHandleVa* vaHandle = event->GetIpcHandleVa();
    COND_RETURN_VOID(event->GetIpcHandleVa() == nullptr, "ipcHandleVa is nullptr");
    uint16_t curIndex = memWaitValueTask->curIndex;
    event->IpcVaLock();
    if (vaHandle->deviceMemRef[curIndex] > 0U) {
        vaHandle->deviceMemRef[curIndex]--;
    } else {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, event_id=%u, current_id=%u, count already is zero", stream->Device_()->Id_(),
            curIndex, vaHandle->currentIndex);
    }
    if (vaHandle->deviceMemRef[curIndex] == 0U) {
        uint8_t* addr = event->GetCurrentHostMem() + curIndex;
        (void)memset_s(RtPtrToPtr<void*>(addr), sizeof(uint8_t), 0, sizeof(uint8_t));
    }
    event->IpcEventCountSub();
    event->IpcVaUnLock();

    IpcEventDestroy(&event, MAX_INT32_NUM, false);

    if (memWaitValueTask->baseFuncCallSvmMem != nullptr) {
        const auto dev = taskInfo->stream->Device_();
        (void)dev->Driver_()->DevMemFree(memWaitValueTask->baseFuncCallSvmMem, dev->Id_());
        memWaitValueTask->baseFuncCallSvmMem = nullptr;
        memWaitValueTask->funcCallSvmMem2 = nullptr;
        memWaitValueTask->writeValueAddr = nullptr;
    }
    memWaitValueTask->funCallMemSize2 = 0UL;
    RT_LOG(
        RT_LOG_INFO, "device_id=%u, stream_id=%d, task_id=%hu, event_id=%u", stream->Device_()->Id_(), stream->Id_(),
        taskInfo->id, curIndex);
}

void StarsV2IpcEventRecordTaskUnInit(TaskInfo* taskInfo)
{
    MemWriteValueTaskInfo* memWriteValueTask = &taskInfo->u.memWriteValueTask;
    Stream* const stream = taskInfo->stream;
    COND_RETURN_VOID(memWriteValueTask->event == nullptr, "event is nullptr");
    IpcEvent* event = dynamic_cast<IpcEvent*>(memWriteValueTask->event);
    COND_RETURN_VOID(event == nullptr, "dynamic_cast failed: event is not IpcEvent");
    IpcHandleVa* vaHandle = event->GetIpcHandleVa();
    COND_RETURN_VOID(event->GetIpcHandleVa() == nullptr, "ipcHandleVa is nullptr");
    uint16_t curIndex = memWriteValueTask->curIndex;
    event->IpcVaLock();
    if (vaHandle->deviceMemRef[curIndex] > 0U) {
        vaHandle->deviceMemRef[curIndex]--;
    } else {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, event_id=%u, current_id=%u, count already is zero", stream->Device_()->Id_(),
            curIndex, vaHandle->currentIndex);
    }
    if (vaHandle->deviceMemRef[curIndex] == 0U) {
        uint8_t* addr = event->GetCurrentHostMem() + curIndex;
        event->SetIpcFinished();
        (void)memset_s(RtPtrToPtr<void*>(addr), sizeof(uint8_t), 0, sizeof(uint8_t));
    }
    event->IpcEventCountSub();
    event->IpcVaUnLock();

    IpcEventDestroy(&event, MAX_INT32_NUM, false);
    RT_LOG(
        RT_LOG_INFO, "ipc wait complete, device_id=%u, stream_id=%d, task_id=%hu, event_id=%u",
        stream->Device_()->Id_(), stream->Id_(), taskInfo->id, curIndex);
}

uint32_t GetSendSqeNumForMemWaitTask(const TaskInfo* const taskInfo)
{
    UNUSED(taskInfo);
    return MEM_WAIT_SQE_NUM;
}

static rtError_t AllocFuncCallMemForMemWaitTask(TaskInfo* taskInfo)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    if (taskInfo->stream->IsSoftwareSqEnable()) {
        if (taskInfo->stream->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_MEM_WAIT_PROF)) {
            memWaitValueTask->funCallMemSize2 = static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFcEx));
        } else {
            memWaitValueTask->funCallMemSize2 =
                static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFcExWithoutProf));
        }
    } else {
        if (taskInfo->stream->Device_()->IsSupportFeature(RtOptionalFeatureType::RT_FEATURE_MEM_WAIT_PROF)) {
            memWaitValueTask->funCallMemSize2 = static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFc));
        } else {
            memWaitValueTask->funCallMemSize2 =
                static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFcWithoutProf));
        }
    }

    void* devMem = nullptr;
    const auto dev = taskInfo->stream->Device_();
    const uint64_t allocSize =
        memWaitValueTask->funCallMemSize2 + MEM_WAIT_WRITE_VALUE_ADDRESS_LEN + FUNC_CALL_INSTR_ALIGN_SIZE;
    rtError_t ret = RT_ERROR_NONE;
    if (taskInfo->type == TS_TASK_TYPE_CAPTURE_WAIT) {
        if (taskInfo->stream->Model_() == nullptr || allocSize > MEM_WAIT_SPLIT_SIZE) {
            RT_LOG(
                RT_LOG_ERROR, "Model is null or capture wait alloc size=%llu max than %u.", allocSize,
                MEM_WAIT_SPLIT_SIZE);
            return RT_ERROR_MODEL_NULL;
        }
        ret = taskInfo->stream->Model_()->MemWaitDevAlloc(&devMem, taskInfo->stream->Device_());
    } else {
        ret = dev->Driver_()->DevMemAlloc(&devMem, allocSize, RT_MEMORY_DDR, dev->Id_());
    }
    COND_RETURN_ERROR(
        (ret != RT_ERROR_NONE) || (devMem == nullptr), ret,
        "alloc func call memory failed, retCode=%#x, size=%" PRIu64 "(bytes), dev_id=%u", ret, allocSize, dev->Id_());

    memWaitValueTask->baseFuncCallSvmMem = devMem;
    // instr addr should align to 256b
    if ((RtPtrToValue(devMem) & 0xFFULL) != 0ULL) {
        // 2 ^ 8 is 256 align
        const uint64_t devMemAlign2 = (((RtPtrToValue(devMem)) >> 8U) + 1UL) << 8U;
        memWaitValueTask->funcCallSvmMem2 = RtValueToPtr<void*>(devMemAlign2);
    } else {
        memWaitValueTask->funcCallSvmMem2 = devMem;
    }

    void* devMem3 =
        RtValueToPtr<void*>(RtPtrToValue(memWaitValueTask->funcCallSvmMem2) + memWaitValueTask->funCallMemSize2);
    if ((RtPtrToValue(devMem3) & 0x1FULL) != 0ULL) {
        // 2 ^ 5 is 32 align
        const uint64_t devMemAlign3 = (((RtPtrToValue(devMem3)) >> 5U) + 1UL) << 5U;
        memWaitValueTask->writeValueAddr = RtValueToPtr<void*>(devMemAlign3);
    } else {
        memWaitValueTask->writeValueAddr = devMem3;
    }

    return RT_ERROR_NONE;
}

static void InitFuncCallParaForMemWaitTask(TaskInfo* taskInfo, RtStarsMemWaitValueInstrFcPara& fcPara)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    Stream* const stream = taskInfo->stream;
    const uint32_t rtsqDepth = stream->GetSqDepth();
    const uint32_t taskPosTail = stream->GetBindFlag() ? stream->GetCurSqPos() : stream->GetTaskPosTail();
    const uint32_t firstSqePos = taskPosTail;
    const uint32_t sqDepth = stream->GetSqDepth();

    fcPara.devAddr = memWaitValueTask->devAddr;
    fcPara.value = memWaitValueTask->value;
    fcPara.flag = memWaitValueTask->flag;
    fcPara.maxLoop = 15ULL; /* the max loop num */
    fcPara.sqId = stream->GetSqId();
    fcPara.sqIdMemAddr = stream->GetSqIdMemAddr();
    fcPara.sqHeadPre = (firstSqePos + 1U) % rtsqDepth;
    fcPara.awSize = memWaitValueTask->awSize;
    fcPara.sqHeadNext = (firstSqePos + MEM_WAIT_SQE_NUM) % sqDepth;
    fcPara.lastSqePos = (firstSqePos + MEM_WAIT_SQE_NUM - 1U) % sqDepth;
    fcPara.profSwitchAddr = stream->Device_()->GetProfSwitchAddr();
    fcPara.profSwitchValue = 0x1;
    fcPara.sqTailOffset = stream->Device_()->GetDevProperties().sqTailOffset;
    fcPara.sqRegAddrArray = RtPtrToValue(stream->Device_()->GetSqVirtualArrBaseAddr_());
    if (stream->IsSoftwareSqEnable()) {
        fcPara.sqTailRegAddr = UINT64_MAX;
    } else {
        fcPara.sqTailRegAddr = stream->GetSqRegVirtualAddr() + fcPara.sqTailOffset;
    }

    fcPara.profDisableAddr = memWaitValueTask->profDisableStatusAddr;
    fcPara.bindFlag = stream->GetBindFlag();

    RT_LOG(
        RT_LOG_INFO,
        "device_id=%u, stream_id=%d, task_id=%u, sqHeadPre=%u, sqHeadNext=%u, "
        "lastSqePos=%u, profDisableAddr=0x%lx, "
        "profSwitchAddr=0x%lx, sqIdMemAddr=0x%lx, sqRegAddrArray=0x%lx.",
        stream->Device_()->Id_(), stream->Id_(), static_cast<uint32_t>(taskInfo->id), fcPara.sqHeadPre,
        fcPara.sqHeadNext, fcPara.lastSqePos, fcPara.profDisableAddr, fcPara.profSwitchAddr, fcPara.sqIdMemAddr,
        fcPara.sqRegAddrArray);

    return;
}

rtError_t MemWaitValueTaskInit(TaskInfo* taskInfo, const void* const devAddr, const uint64_t value, const uint32_t flag)
{
    TaskCommonInfoInit(taskInfo);

    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;

    memWaitValueTask->devAddr = RtPtrToValue(devAddr);
    memWaitValueTask->value = value;
    memWaitValueTask->flag = flag;
    memWaitValueTask->baseFuncCallSvmMem = nullptr;
    memWaitValueTask->funcCallSvmMem2 = nullptr;
    memWaitValueTask->writeValueAddr = nullptr;
    memWaitValueTask->funCallMemSize2 = 0ULL;
    memWaitValueTask->awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_64BIT;
    rtError_t ret = AllocFuncCallMemForMemWaitTask(taskInfo);
    ERROR_RETURN(ret, "Alloc func call svm failed, retCode=%#x.", ret);

    Stream* const stream = taskInfo->stream;
    const uint32_t devId = stream->Device_()->Id_();
    void* addr = nullptr;
    ret =
        stream->Device_()->Driver_()->DevMemAlloc(&addr, static_cast<uint64_t>(sizeof(uint64_t)), RT_MEMORY_HBM, devId);
    ERROR_PROC_RETURN_MSG_INNER(
        ret, MemWaitTaskUnInit(taskInfo), "Alloc mem failed, device_id=%u, retCode=%#x", devId,
        static_cast<uint32_t>(ret));

    uint64_t initValue = 0UL;
    (void)stream->Device_()->Driver_()->MemCopySync(
        addr, sizeof(uint64_t), static_cast<const void*>(&initValue), sizeof(uint64_t), RT_MEMCPY_HOST_TO_DEVICE);
    memWaitValueTask->profDisableStatusAddr = RtPtrToValue(addr);
    return RT_ERROR_NONE;
}

static void ConstructSecondSqeForMemWaitValueTask(TaskInfo* taskInfo, rtStarsSqe_t* const command)
{
    Stream* const stream = taskInfo->stream;
    RtStarsWriteValueSqe* const sqe = &(command->writeValueSqe);

    (void)memset_s(sqe, sizeof(rtStarsSqe_t), 0, sizeof(rtStarsSqe_t));
    sqe->header.type = RT_STARS_SQE_TYPE_WRITE_VALUE;
    sqe->header.ie = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.pre_p = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.post_p = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.wr_cqe = stream->GetStarsWrCqeFlag();
    sqe->header.rt_stream_id = static_cast<uint16_t>(stream->Id_());
    sqe->header.task_id = taskInfo->id;

    sqe->va = 1U;
    sqe->kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;
    sqe->awsize = taskInfo->u.memWaitValueTask.awSize;

    constexpr uint64_t value = 0ULL;
    const uint64_t devAddr = RtPtrToValue(taskInfo->u.memWaitValueTask.writeValueAddr);
    if (devAddr == 0ULL) {
        sqe->header.type = RT_STARS_SQE_TYPE_INVALID;
        return;
    }
    sqe->write_value_part0 = static_cast<uint32_t>(value & MASK_32_BIT);
    sqe->write_value_part1 = static_cast<uint32_t>(value >> UINT32_BIT_NUM);
    sqe->write_addr_low = static_cast<uint32_t>(devAddr & MASK_32_BIT);
    sqe->write_addr_high = static_cast<uint32_t>((devAddr >> UINT32_BIT_NUM) & MASK_17_BIT);

    PrintSqe(command, "MemWaitValueTask second sqe");
    RT_LOG(
        RT_LOG_INFO,
        "MemWaitValueTask second sqe, stream_id=%d, task_id=%hu, devAddr=0x%llx, "
        "value=0x%llx",
        stream->Id_(), taskInfo->id, devAddr, value);
}

static void ConstructLastSqeForMemWaitValueTask(
    TaskInfo* taskInfo, rtStarsSqe_t* const command, const RtStarsMemWaitValueInstrFcPara& fcPara)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    RtStarsFunctionCallSqe& sqe = command->fuctionCallSqe;
    Stream* const stm = taskInfo->stream;
    rtError_t ret;
    uint64_t funcCallSize;

    (void)memset_s(&sqe, sizeof(rtStarsSqe_t), 0, sizeof(rtStarsSqe_t));

    if (taskInfo->stream->IsSoftwareSqEnable()) {
        RtStarsMemWaitValueLastInstrFcEx fcEx = {};
        funcCallSize = static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFcEx));
        ConstructMemWaitValueInstr2Ex(fcEx, fcPara);
        ret = taskInfo->stream->Device_()->Driver_()->MemCopySync(
            memWaitValueTask->funcCallSvmMem2, memWaitValueTask->funCallMemSize2, &fcEx, funcCallSize,
            RT_MEMCPY_HOST_TO_DEVICE);
    } else {
        RtStarsMemWaitValueLastInstrFc fc = {};
        funcCallSize = static_cast<uint64_t>(sizeof(RtStarsMemWaitValueLastInstrFc));
        ConstructMemWaitValueInstr2(fc, fcPara);
        ret = taskInfo->stream->Device_()->Driver_()->MemCopySync(
            memWaitValueTask->funcCallSvmMem2, memWaitValueTask->funCallMemSize2, &fc, funcCallSize,
            RT_MEMCPY_HOST_TO_DEVICE);
    }
    if (ret != RT_ERROR_NONE) {
        sqe.sqeHeader.type = RT_STARS_SQE_TYPE_INVALID;
        return;
    }

    sqe.kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;
    sqe.csc = 1U;
    sqe.sqeHeader.l1_lock = 0U;
    sqe.sqeHeader.l1_unlock = 0U;
    sqe.sqeHeader.type = RT_STARS_SQE_TYPE_COND;
    sqe.sqeHeader.wr_cqe = stm->GetStarsWrCqeFlag();
    sqe.sqeHeader.block_dim = 0U;
    sqe.sqeHeader.rt_stream_id = static_cast<uint16_t>(stm->Id_());
    sqe.sqeHeader.task_id = taskInfo->id;
    sqe.conds_sub_type = CONDS_SUB_TYPE_MEM_WAIT_VALUE;

    const uint64_t funcAddr = RtPtrToValue(memWaitValueTask->funcCallSvmMem2);

    // func call size is rs2[19:0]*4Byte
    ConstructFunctionCallInstr(funcAddr, (funcCallSize / 4UL), sqe);

    PrintSqe(command, "MemWaitValueTask last sqe");
    RT_LOG(
        RT_LOG_INFO,
        "MemWaitValueTask last sqe, stream_id=%d, task_id=%hu, devAddr=0x%llx, "
        "value=0x%llx, sqHeadPre=%u, flag=%u",
        stm->Id_(), taskInfo->id, fcPara.devAddr, fcPara.value, fcPara.sqHeadPre, fcPara.flag);
}

void ConstructPhSqeForMemWaitValueTask(TaskInfo* const taskInfo, rtStarsSqe_t* const command)
{
    Stream* const stream = taskInfo->stream;
    const uint32_t taskPosTail = stream->GetBindFlag() ? stream->GetCurSqPos() : stream->GetTaskPosTail();
    const uint32_t firstSqePos = taskPosTail;
    const uint32_t sqDepth = stream->GetSqDepth();

    RtStarsPhSqe* const sqe = &(command->phSqe);
    sqe->type = RT_STARS_SQE_TYPE_PLACE_HOLDER;
    sqe->ie = 0U;
    sqe->pre_p = 1U;
    sqe->post_p = 0U;
    sqe->wr_cqe = 0U;
    sqe->res0 = 0U;
    sqe->task_type = TS_TASK_TYPE_MEM_WAIT_PROF;
    sqe->rt_streamID = static_cast<uint16_t>(stream->Id_());
    sqe->task_id = taskInfo->id;
    sqe->kernel_credit = RT_STARS_DEFAULT_KERNEL_CREDIT;
    sqe->u.memWaitTask.dest_sqe_pos = (firstSqePos + 1U) % sqDepth;

    PrintSqe(command, "MemWaitValueTask ph sqe");
    RT_LOG(
        RT_LOG_INFO, "MemWaitValueTask ph sqe, stream_id:%d task_id:%u.", stream->Id_(),
        static_cast<uint32_t>(taskInfo->id));
}

void ConstructSqeForMemWaitValueTask(TaskInfo* taskInfo, rtStarsSqe_t* const command)
{
    RtStarsMemWaitValueInstrFcPara fcPara = {};
    InitFuncCallParaForMemWaitTask(taskInfo, fcPara);

    ConstructSqeForNopTask(taskInfo, &(command[MEM_WAIT_SQE_INDEX_0]));
    ConstructSecondSqeForMemWaitValueTask(taskInfo, &(command[MEM_WAIT_SQE_INDEX_1]));
    ConstructLastSqeForMemWaitValueTask(taskInfo, &(command[MEM_WAIT_SQE_INDEX_2]), fcPara);
    ConstructPhSqeForMemWaitValueTask(taskInfo, &(command[MEM_WAIT_SQE_INDEX_3]));
    return;
}

void DoCompleteSuccessForIpcWaitTask(TaskInfo* taskInfo, const uint32_t devId)
{
    MemWaitValueTaskInfo* memWaitValueTask = &taskInfo->u.memWaitValueTask;
    Stream* const stream = taskInfo->stream;
    COND_RETURN_VOID(memWaitValueTask->event == nullptr, "event is nullptr");
    IpcEvent* event = dynamic_cast<IpcEvent*>(memWaitValueTask->event);
    COND_RETURN_VOID(event == nullptr, "dynamic_cast failed: event is not IpcEvent");
    IpcHandleVa* vaHandle = event->GetIpcHandleVa();
    COND_RETURN_VOID(event->GetIpcHandleVa() == nullptr, "ipcHandleVa is nullptr");
    uint16_t curIndex = memWaitValueTask->curIndex;
    event->IpcVaLock();
    if (vaHandle->deviceMemRef[curIndex] > 0U) { // do complete success call
        vaHandle->deviceMemRef[curIndex]--;
    } else {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, event_id=%u, current_id=%u, count already is zero", devId, curIndex,
            vaHandle->currentIndex);
    }
    if (vaHandle->deviceMemRef[curIndex] == 0U) {
        uint8_t* addr = event->GetCurrentHostMem() + curIndex;
        (void)memset_s(RtPtrToPtr<void*>(addr), sizeof(uint8_t), 0, sizeof(uint8_t));
    }
    event->IpcEventCountSub();
    event->IpcVaUnLock();

    IpcEventDestroy(&event, MAX_INT32_NUM, false);
    RT_LOG(
        RT_LOG_INFO, "Ipc wait complete device_id=%u, stream_id=%d, task_id=%hu, event_id=%u", devId, stream->Id_(),
        taskInfo->id, curIndex);
}

rtError_t MemcpyAsyncTaskPrepare(TaskInfo* const updateTask, void** const hostAddr)
{
    Stream* const stream = updateTask->stream;
    const uint32_t devId = static_cast<uint32_t>(stream->Device_()->Id_());
    Driver* const driver = updateTask->stream->Device_()->Driver_();
    constexpr uint64_t allocSize = sizeof(rtStarsSqe_t);
    rtStarsSqe_t sqe = {};

    rtError_t error = driver->HostMemAlloc(hostAddr, allocSize, devId);
    ERROR_RETURN_MSG_INNER(error, "alloc host memory failed, retCode=%#x.", error);

    /* construct new sqe */
    RT_LOG(RT_LOG_INFO, "update task, device_id=%u, stream_id=%d, task_id=%hu", devId, stream->Id_(), updateTask->id);

    ToConstructSqe(updateTask, &sqe);
    error =
        driver->MemCopySync(*hostAddr, allocSize, static_cast<const void*>(&sqe), allocSize, RT_MEMCPY_HOST_TO_HOST);
    COND_PROC_RETURN_ERROR(
        error != RT_ERROR_NONE, error, (void)driver->HostMemFree(*hostAddr), "MemCopySync failed, retCode=%#x.",
        static_cast<uint32_t>(error));
    return RT_ERROR_NONE;
}

rtError_t UpdateLabelSwitchTask(TaskInfo* const updateTask)
{
    uint64_t physicPtr = 0UL;
    StreamSwitchTaskInfo* streamSwitchTask = &(updateTask->u.streamswitchTask);
    const int32_t devId = static_cast<int32_t>(updateTask->stream->Device_()->Id_());
    rtError_t error =
        updateTask->stream->Device_()->Driver_()->MemAddressTranslate(devId, streamSwitchTask->ptr, &physicPtr);
    ERROR_RETURN_MSG_INNER(
        error, "Convert memory address to dma physic failed,retCode=%#x,ptr=%#" PRIx64 ".", error,
        streamSwitchTask->ptr);

    uint64_t physicValuePtr = 0UL;
    error = updateTask->stream->Device_()->Driver_()->MemAddressTranslate(
        devId, streamSwitchTask->valuePtr, &physicValuePtr);
    ERROR_RETURN_MSG_INNER(
        error, "Convert memory address to dma physic failed,retCode=%#x,valuePtr=%#" PRIx64 ".", error,
        streamSwitchTask->valuePtr);

    streamSwitchTask->phyPtr = physicPtr;
    streamSwitchTask->phyValuePtr = physicValuePtr;
    return error;
}

rtError_t UpdateTaskD2HSubmit(const TaskInfo* const updateTask, void* sqeAddr, Stream* const stm)
{
    TaskInfo submitTask = {};
    rtError_t errorReason;
    const size_t allocSize = sizeof(rtStarsSqe_t);
    const uint32_t sqId = updateTask->stream->GetSqId();
    const uint32_t pos = updateTask->pos;

    TaskInfo* rtMemcpyAsyncTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_MEMCPY, errorReason);
    NULL_PTR_RETURN_MSG(rtMemcpyAsyncTask, errorReason);

    std::function<void()> const rtMemcpyAsyncTaskRecycle = [&stm, &rtMemcpyAsyncTask]() {
        (void)stm->Device_()->GetTaskFactory()->Recycle(rtMemcpyAsyncTask);
    };
    ScopeGuard taskGuard(rtMemcpyAsyncTaskRecycle);

    rtError_t error = UpdateD2HTaskInit(rtMemcpyAsyncTask, sqeAddr, allocSize, sqId, pos, 0U);
    if (error != RT_ERROR_NONE) {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, stream_id=%d, allocSize=%u, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(),
            allocSize, error);
        return error;
    }

    error = stm->Device_()->SubmitTask(rtMemcpyAsyncTask);
    if (error != RT_ERROR_NONE) {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, stream_id=%d, allocSize=%u, retCode=%#x.",
            updateTask->stream->Device_()->Id_(), stm->Id_(), allocSize, error);
        return error;
    }

    GET_THREAD_TASKID_AND_STREAMID(rtMemcpyAsyncTask, stm->AllocTaskStreamId());
    RT_LOG(
        RT_LOG_DEBUG, "device_id=%u, stream_id=%d, task_id=%hu, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(),
        updateTask->id, error);

    taskGuard.ReleaseGuard();
    return RT_ERROR_NONE;
}

static rtError_t UpdateModelUpdateTask(TaskInfo* const taskInfo)
{
    MdlUpdateTaskInfo* mdlUpdateTaskInfo = &(taskInfo->u.mdlUpdateTask);
    uint64_t tilingTaboffset = 0ULL;
    uint64_t tilingKeyOffset = 0ULL;
    uint64_t blockDimOffset = 0ULL;
    uint64_t descBufOffset = MAX_UINT64_NUM;
    void* devCopyMem = mdlUpdateTaskInfo->tilingTabAddr;

    rtError_t error = taskInfo->stream->Device_()->Driver_()->MemAddressTranslate(
        static_cast<int32_t>(taskInfo->stream->Device_()->Id_()),
        RtPtrToPtr<uintptr_t>(mdlUpdateTaskInfo->tilingKeyAddr), &tilingKeyOffset);
    ERROR_RETURN_MSG_INNER(error, "tilingKeyAddr MemAddressTranslate error=%d", error);

    error = taskInfo->stream->Device_()->Driver_()->MemAddressTranslate(
        static_cast<int32_t>(taskInfo->stream->Device_()->Id_()),
        RtPtrToPtr<uintptr_t>(mdlUpdateTaskInfo->blockDimAddr), &blockDimOffset);
    ERROR_RETURN_MSG_INNER(error, "blockDimAddr MemAddressTranslate error=%d", error);

    error = taskInfo->stream->Device_()->Driver_()->MemAddressTranslate(
        static_cast<int32_t>(taskInfo->stream->Device_()->Id_()), RtPtrToPtr<uintptr_t>(devCopyMem), &tilingTaboffset);
    ERROR_RETURN_MSG_INNER(error, "devCopyMem MemAddressTranslate error=%d", error);

    if (mdlUpdateTaskInfo->fftsPlusTaskDescBuf != nullptr) {
        error = taskInfo->stream->Device_()->Driver_()->MemAddressTranslate(
            static_cast<int32_t>(taskInfo->stream->Device_()->Id_()),
            RtPtrToPtr<uintptr_t>(mdlUpdateTaskInfo->fftsPlusTaskDescBuf), &descBufOffset);
    } else {
        error =
            SetMixDescBufOffset(taskInfo, mdlUpdateTaskInfo->desStreamId, mdlUpdateTaskInfo->destaskId, &descBufOffset);
    }
    ERROR_RETURN_MSG_INNER(error, "descBuf MemAddressTranslate error=%d", error);

    mdlUpdateTaskInfo->descBufOffset = descBufOffset;
    mdlUpdateTaskInfo->tilingKeyOffset = tilingKeyOffset;
    mdlUpdateTaskInfo->blockDimOffset = blockDimOffset;
    mdlUpdateTaskInfo->tilingTabOffset = tilingTaboffset;
    RT_LOG(
        RT_LOG_DEBUG, "descBufOffset=%lu, tilingKeyOffset=%lu, blockDimOffset=%u, tilingTabOffset=%u, prgHandle=%p.",
        descBufOffset, tilingKeyOffset, blockDimOffset, tilingTaboffset, mdlUpdateTaskInfo->prgHandle);
    return RT_ERROR_NONE;
}

rtError_t UpdateTaskH2DSubmit(TaskInfo* const updateTask, Stream* const stm, void* sqeDeviceAddr)
{
    TaskInfo submitTask = {};
    rtError_t errorReason;
    rtError_t error = RT_ERROR_NONE;
    constexpr uint64_t copySize = sizeof(rtStarsSqe_t);
    Driver* const curDrv = stm->Device_()->Driver_();

    if (updateTask->type == TS_TASK_TYPE_MODEL_TASK_UPDATE) {
        error = UpdateModelUpdateTask(updateTask);
    } else if (updateTask->type == TS_TASK_TYPE_STREAM_SWITCH) {
        error = UpdateLabelSwitchTask(updateTask);
    } else {
        // do nothing
    }
    COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "update dma or offset failed, ret=%d", error);
    TaskInfo* rtMemcpyAsyncTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_MEMCPY, errorReason);
    NULL_PTR_RETURN_MSG(rtMemcpyAsyncTask, errorReason);
    std::function<void()> const rtMemcpyAsyncTaskRecycle = [&stm, &rtMemcpyAsyncTask]() {
        (void)stm->Device_()->GetTaskFactory()->Recycle(rtMemcpyAsyncTask);
    };
    ScopeGuard taskGuard(rtMemcpyAsyncTaskRecycle);

    /* hostAddr is new sqe info */
    void* hostAddr = nullptr;
    error = MemcpyAsyncTaskPrepare(updateTask, &hostAddr);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "device_id=%u, stream_id=%d, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(), error);
        return error;
    }

    error = SqeUpdateH2DTaskInit(rtMemcpyAsyncTask, hostAddr, sqeDeviceAddr, copySize, nullptr, nullptr);
    if (error != RT_ERROR_NONE) {
        RT_LOG(
            RT_LOG_ERROR, "device_id=%u, stream_id=%d, allocSize=%llu, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(),
            copySize, error);
        (void)curDrv->HostMemFree(hostAddr);
        return error;
    }

    error = stm->Device_()->SubmitTask(rtMemcpyAsyncTask);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "device_id=%u, stream_id=%d, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(), error);
        return error;
    }
    GET_THREAD_TASKID_AND_STREAMID(rtMemcpyAsyncTask, stm->AllocTaskStreamId());
    RT_LOG(
        RT_LOG_DEBUG, "device_id=%u, stream_id=%d, task_id=%hu, retCode=%#x.", stm->Device_()->Id_(), stm->Id_(),
        rtMemcpyAsyncTask->id, error);
    taskGuard.ReleaseGuard();
    return RT_ERROR_NONE;
}

void IpcEventDestroy(IpcEvent** eventPtr, int32_t freeId, bool isNeedDestroy)
{
    COND_RETURN_VOID(*eventPtr == nullptr, "event is nullptr");
    (*eventPtr)->EventDestroyLock();
    bool canEventbeDelete = (*eventPtr)->TryFreeEventIdAndCheckCanBeDelete(freeId, isNeedDestroy);
    (*eventPtr)->EventDestroyUnLock();
    if (canEventbeDelete) {
        (void)(*eventPtr)->ReleaseDrvResource();
        delete *eventPtr;
        (*eventPtr) = nullptr;
    }
}

static void SetCommonTaskParams(rtTaskParams* const params)
{
    params->taskGrp = nullptr;
    params->opInfoPtr = nullptr;
    params->opInfoSize = 0U;
}

rtError_t GetCaptureRecordTaskParams(const TaskInfo* const taskInfo, rtTaskParams* const params)
{
    params->type = RT_TASK_EVENT_RECORD;
    SetCommonTaskParams(params);

    Event* event = taskInfo->u.memWriteValueTask.event;
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    params->eventRecordTaskParams.event = event;
    params->eventRecordTaskParams.eventFlag = event->GetEventFlag();

    return RT_ERROR_NONE;
}

rtError_t GetCaptureWaitTaskParams(const TaskInfo* const taskInfo, rtTaskParams* const params)
{
    params->type = RT_TASK_EVENT_WAIT;
    SetCommonTaskParams(params);

    Event* event = taskInfo->u.memWaitValueTask.event;
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    params->eventWaitTaskParams.event = event;
    params->eventWaitTaskParams.eventFlag = event->GetEventFlag();

    return RT_ERROR_NONE;
}

rtError_t GetCaptureResetTaskParams(const TaskInfo* const taskInfo, rtTaskParams* const params)
{
    params->type = RT_TASK_EVENT_RESET;
    SetCommonTaskParams(params);

    Event* event = taskInfo->u.memWriteValueTask.event;
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    params->eventResetTaskParams.event = event;
    params->eventResetTaskParams.eventFlag = event->GetEventFlag();

    return RT_ERROR_NONE;
}

rtError_t GetWriteValueTaskParams(const TaskInfo* const taskInfo, rtTaskParams* const params)
{
    params->type = RT_TASK_VALUE_WRITE;
    SetCommonTaskParams(params);

    params->valueWriteTaskParams.devAddr = RtValueToPtr<void*>(taskInfo->u.memWriteValueTask.devAddr);
    params->valueWriteTaskParams.value = taskInfo->u.memWriteValueTask.value;

    return RT_ERROR_NONE;
}

rtError_t GetWaitValueTaskParams(const TaskInfo* const taskInfo, rtTaskParams* const params)
{
    params->type = RT_TASK_VALUE_WAIT;
    SetCommonTaskParams(params);

    params->valueWaitTaskParams.devAddr = RtValueToPtr<void*>(taskInfo->u.memWaitValueTask.devAddr);
    params->valueWaitTaskParams.value = taskInfo->u.memWaitValueTask.value;
    params->valueWaitTaskParams.flag = taskInfo->u.memWaitValueTask.flag;

    return RT_ERROR_NONE;
}

static rtError_t CheckUpdatingTaskParams(TaskInfo* const taskInfo, rtTaskParams* const params)
{
    rtTaskType taskType;
    rtError_t error = ConvertTaskType(taskInfo, &taskType);
    ERROR_RETURN(error, "get task type failed, retCode=%#x.", error);
    // RT_TASK_DEFAULT表示外部不识别的类型，报错并打印RTS内部具体的Task类型
    COND_RETURN_ERROR(
        taskType == RT_TASK_DEFAULT, RT_ERROR_INVALID_VALUE, "current taskType(%d) is invalid", taskInfo->type);

    COND_RETURN_ERROR(params->taskGrp != nullptr, RT_ERROR_INVALID_VALUE, "taskGrp must be nullptr");
    COND_RETURN_ERROR(params->opInfoPtr != nullptr, RT_ERROR_INVALID_VALUE, "opInfoPtr must be nullptr");
    COND_RETURN_ERROR(params->opInfoSize != 0U, RT_ERROR_INVALID_VALUE, "opInfoSize must be 0");

    return RT_ERROR_NONE;
}

rtError_t UpdateWriteValueTaskParams(TaskInfo* const taskInfo, rtTaskParams* const params)
{
    ERROR_RETURN(CheckUpdatingTaskParams(taskInfo, params), "task type or input params is invalid");

    TaskUnInitProc(taskInfo);
    (void)MemWriteValueTaskInit(taskInfo, params->valueWriteTaskParams.devAddr, params->valueWriteTaskParams.value);
    taskInfo->u.memWriteValueTask.awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_64BIT;
    taskInfo->type = TS_TASK_TYPE_MEM_WRITE_VALUE;
    taskInfo->typeName = "MEM_WRITE_VALUE";

    Stream* stm = taskInfo->stream;
    Device* dev = stm->Device_();
    RT_LOG(
        RT_LOG_INFO,
        "update or convert to ValueWriteTask succ: device_id=%u, stream_id=%d, task_id=%hu, "
        "typeName=%s, taskType=%d, devAddr=%#llx, value=%llu",
        dev->Id_(), stm->Id_(), taskInfo->id, taskInfo->typeName, taskInfo->type, taskInfo->u.memWriteValueTask.devAddr,
        taskInfo->u.memWriteValueTask.value);
    return RT_ERROR_NONE;
}

rtError_t UpdateWaitValueTaskParams(TaskInfo* const taskInfo, rtTaskParams* const params)
{
    ERROR_RETURN(CheckUpdatingTaskParams(taskInfo, params), "task type or input params is invalid");

    TaskUnInitProc(taskInfo);
    // 需要先赋值类型，此类型会影响Init中的内存申请方式
    taskInfo->type = TS_TASK_TYPE_MEM_WAIT_VALUE;
    taskInfo->typeName = "MEM_WAIT_VALUE";
    rtError_t error = MemWaitValueTaskInit(
        taskInfo, params->valueWaitTaskParams.devAddr, params->valueWaitTaskParams.value,
        params->valueWaitTaskParams.flag);
    ERROR_RETURN_MSG_INNER(error, "mem wait value init failed, retCode=%#x.", error);
    taskInfo->u.memWaitValueTask.awSize = RT_STARS_WRITE_VALUE_SIZE_TYPE_64BIT;

    Stream* stm = taskInfo->stream;
    Device* dev = stm->Device_();
    RT_LOG(
        RT_LOG_INFO,
        "update or convert to ValueWaitTask succ: device_id=%u, stream_id=%d, task_id=%hu, "
        "typeName=%s, taskType=%d, devAddr=%#llx, value=%llu, flag=%u",
        dev->Id_(), stm->Id_(), taskInfo->id, taskInfo->typeName, taskInfo->type, taskInfo->u.memWaitValueTask.devAddr,
        taskInfo->u.memWaitValueTask.value, taskInfo->u.memWaitValueTask.flag);
    return RT_ERROR_NONE;
}

#endif

} // namespace runtime
} // namespace cce
