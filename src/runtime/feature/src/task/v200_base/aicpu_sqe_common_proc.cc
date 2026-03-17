/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream.hpp"
#include "runtime.hpp"
#include "event_david.hpp"
#include "task_manager.h"
#include "stars.hpp"
#include "stars_david.hpp"
#include "device.hpp"
#include "task_info.h"
#include "error_code.h"
#include "task_execute_time.h"
namespace cce {
namespace runtime {

static void ConstructDavidAICpuSqeForDavinciTaskResField(AicpuTaskInfo *const aicpuTaskInfo, rtDavidSqe_t *const davidSqe,
    const Stream * const stm, const uint8_t kernelFlag)
{
    RtDavidStarsAicpuKernelSqe *const sqe = &(davidSqe->aicpuSqe);

    /* word4-5 */
    uint64_t addr = RtPtrToValue(aicpuTaskInfo->soName);
    sqe->taskSoAddrLow = static_cast<uint32_t>(addr);
    sqe->taskSoAddrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);

    /* word6-7 */
    const uint8_t *tmpAddr = RtPtrToPtr<const uint8_t *, void *>(aicpuTaskInfo->comm.args);
    const void *paramAddr = tmpAddr + aicpuTaskInfo->headParamOffset;
    addr = RtPtrToValue(paramAddr);
    sqe->paramAddrLow = static_cast<uint32_t>(addr);
    sqe->paramAddrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);
    // for kfcArgsFmtOffset, A1算子目前不用，先赋默认值
    sqe->res5 = 0xFFFFU;

    /* word8-9 */
    addr = RtPtrToValue(aicpuTaskInfo->funcName);
    sqe->taskNameStrPtrLow = static_cast<uint32_t>(addr);
    sqe->taskNameStrPtrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);

    /* word10-11 */
    sqe->pL2ctrlLow = 0U;
    sqe->pL2ctrlHigh = 0U;
    sqe->overflowEn = stm->IsOverflowEnable();
    sqe->dumpEn = 0U;
    if ((kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) {
        sqe->dumpEn = 1U; // 1: aicpu dump enable
        sqe->kernelCredit = RT_STARS_ADJUST_KERNEL_CREDIT;
    }
    sqe->debugDumpEn = 0U;
    if (stm->IsDebugRegister() && stm->GetBindFlag()) {
        sqe->debugDumpEn = 1U;
    }

    return;
}

void ConstructDavidAICpuSqeForDavinciTaskBase(TaskInfo *const taskInfo, rtDavidSqe_t *const davidSqe, uint64_t sqBaseAddr)
{
    UNUSED(sqBaseAddr);
    ConstructDavidSqeForHeadCommon(taskInfo, davidSqe);
    RtDavidStarsAicpuKernelSqe *const sqe = &(davidSqe->aicpuSqe);

    AicpuTaskInfo *aicpuTaskInfo = &(taskInfo->u.aicpuTaskInfo);
    Stream * const stm = taskInfo->stream;

    /* word0-1 */
    sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_H;    // modified by kernelFlag
    if (stm->IsDebugRegister() && (!stm->GetBindFlag())) {
        sqe->header.postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
    }
    sqe->header.wrCqe = stm->GetStarsWrCqeFlag();
    sqe->header.blockDim = aicpuTaskInfo->comm.dim;

    /* word2 */
    sqe->kernelType = static_cast<uint16_t>(aicpuTaskInfo->aicpuKernelType);
    sqe->batchMode = 0U;

    const uint8_t kernelFlag = aicpuTaskInfo->comm.kernelFlag;
    if ((kernelFlag & RT_KERNEL_HOST_FIRST) == RT_KERNEL_HOST_FIRST) {
        sqe->topicType = TOPIC_TYPE_HOST_AICPU_FIRST;
    } else if ((kernelFlag & RT_KERNEL_HOST_ONLY) == RT_KERNEL_HOST_ONLY) {
        sqe->topicType = TOPIC_TYPE_HOST_AICPU_ONLY;
    } else if ((kernelFlag & RT_KERNEL_DEVICE_FIRST) == RT_KERNEL_DEVICE_FIRST) {
        sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
        sqe->topicType = TOPIC_TYPE_DEVICE_AICPU_FIRST;
    } else {
        sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
        sqe->topicType = TOPIC_TYPE_DEVICE_AICPU_ONLY;
    }

    // MC2走fusion的A1算子流程
    if ((stm->Device_()->IsSupportHcomcpu() == 1U) && (sqe->kernelType == KERNEL_TYPE_AICPU_KFC)
        && (aicpuTaskInfo->comm.dim == 1U)) {
        sqe->header.type = RT_DAVID_SQE_TYPE_FUSION;
        sqe->resv.fusionSubTypeDesc.subType = 1U;
    }

    sqe->qos = GetAICpuQos(taskInfo);

    /* word3 */
    sqe->sqeIndex = 0U; // useless
    const bool isSupportTimeout =
        ((sqe->kernelType == KERNEL_TYPE_AICPU_KFC) || (sqe->kernelType == KERNEL_TYPE_CUSTOM_KFC));
    const bool isNeedNoTimeout = ((aicpuTaskInfo->timeout > RUNTIME_DAVINCI_MAX_TIMEOUT) && isSupportTimeout) ||
        (aicpuTaskInfo->timeout == MAX_UINT64_NUM);
    sqe->kernelCredit = isNeedNoTimeout ? RT_STARS_NEVER_TIMEOUT_KERNEL_CREDIT :
                        static_cast<uint8_t>(GetAicpuKernelCredit(aicpuTaskInfo->timeout));
    sqe->sqeLength = 0U;

    /* words4-13 use reserved field */
    /* word4-11 */
    ConstructDavidAICpuSqeForDavinciTaskResField(aicpuTaskInfo, davidSqe, stm, kernelFlag);

    /* word12-13 */
    sqe->extraFieldLow = taskInfo->taskSn;  // send task id info to aicpu
    sqe->extraFieldHigh = 0U;

    /* word14 */
    sqe->subTopicId = 0U;
    sqe->topicId = 3U; // EVENT_TS_HWTS_KERNEL
    sqe->groupId = 0U;
    sqe->usrDataLen = 40U; /* size: word4-13 */

    /* word15 */
    sqe->destPid = 0U;

    return;
}

static void ConstructAicpuSubSqeResField(TaskInfo * const taskInfo, rtDavidSqe_t *const davidSqe, const Stream * const stm,
    const uint32_t kernelFlag, uint32_t aicpuIndex)
{
    FusionTaskInfo * const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    RtDavidStarsAicpuKernelSqe *const sqe = &(davidSqe->aicpuSqe);

    /* word4-5 */
    uint64_t addr = RtPtrToValue(fusionKernelTask->aicpuArgsDesc[aicpuIndex].soName);
    sqe->taskSoAddrLow = static_cast<uint32_t>(addr);
    sqe->taskSoAddrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);

    /* word6-7 */
    addr = RtPtrToValue(fusionKernelTask->args);
    sqe->paramAddrLow = static_cast<uint32_t>(addr);
    sqe->paramAddrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);
    sqe->res5 = fusionKernelTask->argsInfo->aicpuArgs[aicpuIndex].kfcArgsFmtOffset;

    /* word8-9 */
    addr = RtPtrToValue(fusionKernelTask->aicpuArgsDesc[aicpuIndex].funcName);
    sqe->taskNameStrPtrLow = static_cast<uint32_t>(addr);
    sqe->taskNameStrPtrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);

    /* word10-11 */
    sqe->pL2ctrlLow = 0U;
    sqe->pL2ctrlHigh = 0U;
    sqe->overflowEn = stm->IsOverflowEnable();
    sqe->dumpEn = 0U;
    if ((kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) {
        sqe->dumpEn = 1U; // 1: aicpu dump enable
        sqe->kernelCredit = RT_STARS_ADJUST_KERNEL_CREDIT;
    }
    sqe->debugDumpEn = 0U;
    if (stm->IsDebugRegister() && stm->GetBindFlag()) {
        sqe->debugDumpEn = 1U;
    }

    /* word12-13 */
    sqe->extraFieldLow = taskInfo->taskSn;  // send task id info to aicpu
    sqe->extraFieldHigh = 0U;

    return;
}

void ConstructAicpuSubSqeBase(TaskInfo * const taskInfo, rtDavidSqe_t * const davidSqe, uint32_t &sqeIndex,
    uint32_t aicpuIndex, uint32_t taskIdx, uint64_t sqBaseAddr)
{
    FusionTaskInfo * const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    rtFunsionTaskInfo_t * const fusionKernelInfo =
        RtPtrToPtr<rtFunsionTaskInfo_t *>(RtPtrToUnConstPtr<void *>(fusionKernelTask->fusionKernelInfo));
    rtDavidSqe_t *sqeAddr = &davidSqe[sqeIndex];
    if (sqBaseAddr != 0ULL) {
        const uint32_t pos = taskInfo->id + sqeIndex;
        sqeAddr = GetSqPosAddr(sqBaseAddr, pos);
    }
    ConstructDavidSqeForHeadCommon(taskInfo, sqeAddr);
    RtDavidStarsAicpuKernelSqe * const sqe = &(sqeAddr->aicpuSqe);
    Stream * const stm = taskInfo->stream;
    const uint16_t aicpuKernelType = static_cast<uint16_t>(fusionKernelInfo->subTask[taskIdx].task.aicpuInfo.kernelType);
    const uint32_t kernelFlag = fusionKernelInfo->subTask[taskIdx].task.aicpuInfo.flags;

    /* word0-1 */
    sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_H;
    sqe->header.blockDim = static_cast<uint16_t>(fusionKernelInfo->subTask[taskIdx].task.aicpuInfo.blockDim);

    /* word2 */
    sqe->kernelType = aicpuKernelType;
    sqe->batchMode = 0U;

    if ((kernelFlag & RT_KERNEL_HOST_FIRST) == RT_KERNEL_HOST_FIRST) {
        sqe->topicType = TOPIC_TYPE_HOST_AICPU_FIRST;
    } else if ((kernelFlag & RT_KERNEL_HOST_ONLY) == RT_KERNEL_HOST_ONLY) {
        sqe->topicType = TOPIC_TYPE_HOST_AICPU_ONLY;
    } else if ((kernelFlag & RT_KERNEL_DEVICE_FIRST) == RT_KERNEL_DEVICE_FIRST) {
        sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
        sqe->topicType = TOPIC_TYPE_DEVICE_AICPU_FIRST;
    } else {
        sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
        sqe->topicType = TOPIC_TYPE_DEVICE_AICPU_ONLY;
    }

    sqe->sqeLength = 0U;
    sqe->kernelCredit = static_cast<uint8_t>(GetAicpuKernelCredit(0UL));
    sqe->qos = taskInfo->stream->Device_()->GetTsdQos();

    /* word3 */
    sqe->sqeIndex = 0U; // useless

    /* words4-13 use reserved field */
    /* words4-13 */
    ConstructAicpuSubSqeResField(taskInfo, sqeAddr, stm, kernelFlag, aicpuIndex);

    /* word14 */
    sqe->subTopicId = 0U;
    sqe->topicId = 3U; // EVENT_TS_HWTS_KERNEL
    sqe->groupId = 0U;
    sqe->usrDataLen = 40U; /* size: word4-13 */

    /* word15 */
    sqe->destPid = 0U;

    if (taskIdx == 0) {
        sqe->header.type = RT_DAVID_SQE_TYPE_FUSION;
        sqe->resv.fusionSubTypeDesc.subType = fusionKernelTask->sqeSubType;
        sqe->resv.fusionSubTypeDesc.aic = fusionKernelTask->aicAivType;
        sqe->sqeLength = fusionKernelTask->sqeLen - 1U;
        sqe->kernelCredit = RT_STARS_DEFAULT_KERNEL_CREDIT_DAVID;
    }

    RT_LOG(RT_LOG_INFO, "taskIdx=%u, sqeIndex=%u, aicpuIndex=%u, kfcArgsFmtOffset=%hu, kernelFlag=%u, aicpuKernelType=%hu.",
        taskIdx, sqeIndex, aicpuIndex, sqe->res4, kernelFlag, aicpuKernelType);

    return;
}

void ConstructDavidSqeForAddEndGraphTaskBase(TaskInfo * const taskInfo, rtDavidSqe_t *const davidSqe, uint64_t sqBaseAddr)
{
    UNUSED(sqBaseAddr);
    ConstructDavidSqeForHeadCommon(taskInfo, davidSqe);
    RtDavidStarsAicpuKernelSqe * const sqe = &(davidSqe->aicpuSqe);
    Stream * const stm = taskInfo->stream;

    sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
    sqe->header.blockDim = 1U;
    sqe->kernelType = (static_cast<uint16_t>(TS_AICPU_KERNEL_AICPU));
    sqe->batchMode = 0U;
    sqe->topicType = 0U;

    sqe->qos = stm->Device_()->GetTsdQos();
    sqe->res2 = 0U;
    sqe->sqeIndex = 0U; // useless
    sqe->kernelCredit = RT_STARS_DEFAULT_KERNEL_CREDIT_DAVID;
    sqe->sqeLength = 0U;

    // soname aicpu no need
    uint64_t addr = 0ULL;
    sqe->taskSoAddrLow = static_cast<uint32_t>(addr);
    sqe->taskSoAddrHigh = static_cast<uint16_t>(addr >> UINT32_BIT_NUM);

    sqe->paramAddrLow = static_cast<uint32_t>(taskInfo->u.addEndGraphTask.argptr);
    sqe->paramAddrHigh = static_cast<uint16_t>(taskInfo->u.addEndGraphTask.argptr >> UINT32_BIT_NUM);

    sqe->taskNameStrPtrLow = static_cast<uint32_t>(taskInfo->u.addEndGraphTask.endGraphNamePtr);
    sqe->taskNameStrPtrHigh = static_cast<uint16_t>(taskInfo->u.addEndGraphTask.endGraphNamePtr >> UINT32_BIT_NUM);
    sqe->pL2ctrlLow = 0U;
    sqe->pL2ctrlHigh = 0U;
    sqe->overflowEn = 0U;
    sqe->extraFieldLow = taskInfo->taskSn; // send task id info to aicpu
    sqe->extraFieldHigh = 0U;

    sqe->subTopicId = 0U;
    sqe->topicId = 3U; // EVENT_TS_HWTS_KERNEL
    sqe->groupId = 0U;
    sqe->usrDataLen = 40U; // size: word4-13
    sqe->destPid = 0U;

    sqe->res5 = 0xFFFFU;

    PrintDavidSqe(davidSqe, "AddEndGraphTask");
    RT_LOG(RT_LOG_INFO, "AddEndGraphTask:ConstructDavidSqe, topicType=%u, sqe addr=%p, device_id=%u, stream_id=%d,"
        "task_id=%hu", static_cast<uint32_t>(sqe->topicType), davidSqe, taskInfo->stream->Device_()->Id_(),
        stm->Id_(), taskInfo->id);
}

void ConstructDavidSqeForModelToAicpuTaskBase(TaskInfo * const taskInfo, rtDavidSqe_t *const davidSqe,
    uint64_t sqBaseAddr)
{
    UNUSED(sqBaseAddr);
    ConstructDavidSqeForHeadCommon(taskInfo, davidSqe);
    RtDavidStarsAicpuControlSqe *const sqe = &(davidSqe->aicpuControlSqe);
    Stream * const stm = taskInfo->stream;
    sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
    sqe->header.blockDim = 1U;

    sqe->kernelType = static_cast<uint16_t>(TS_AICPU_KERNEL_AICPU);
    sqe->batchMode = 0U;
    sqe->topicType = 0U;

    sqe->qos = stm->Device_()->GetTsdQos();
    sqe->res2 = 0U;
    sqe->sqeIndex = 0U; // useless
    sqe->kernelCredit = RT_STARS_DEFAULT_KERNEL_CREDIT_DAVID;
    sqe->sqeLength = 0U;

    sqe->usrData.pid = 0U;
    sqe->usrData.cmdType = static_cast<uint8_t>(TS_AICPU_MODEL_OPERATE);
    sqe->usrData.vfId = 0U;
    sqe->usrData.tid = 0U;
    sqe->usrData.tsId = 0U;
    sqe->usrData.u.modelOperate.streamId = static_cast<uint16_t>(stm->Id_());
    sqe->usrData.u.modelOperate.cmdType = static_cast<uint8_t>(taskInfo->u.modelToAicpuTask.cmdType);
    sqe->usrData.u.modelOperate.modelId = static_cast<uint16_t>(taskInfo->u.modelToAicpuTask.modelId);
    sqe->usrData.u.modelOperate.modelInfoAddrLow = static_cast<uint32_t>(taskInfo->u.modelToAicpuTask.modelArgPtr);
    sqe->usrData.u.modelOperate.modelInfoAddrHigh =
        static_cast<uint16_t>(taskInfo->u.modelToAicpuTask.modelArgPtr >> UINT32_BIT_NUM);

    sqe->subTopicId = 0U;
    sqe->topicId = 5U; // EVENT_TS_CTRL_MSG
    sqe->groupId = 0U;
    sqe->usrDataLen = 24U;

    sqe->destPid = 0U;
    PrintDavidSqe(davidSqe, "ModelToAicpuTask");
    RT_LOG(RT_LOG_INFO, "ModelToAicpuTask:ConstructDavidSqe, topic_type=%u, cmd_type=%u, device_id=%u,"
        "stream_id=%d, task_id=%hu", static_cast<uint32_t>(sqe->topicType),
        taskInfo->u.modelToAicpuTask.cmdType, taskInfo->stream->Device_()->Id_(), stm->Id_(), taskInfo->id);
}

void ConstructDavidSqeForTimeoutSetTaskBase(TaskInfo *taskInfo, rtDavidSqe_t * const davidSqe,
    uint64_t sqBaseAddr)
{
    TimeoutSetTaskInfo * const timeoutSetTask = &(taskInfo->u.timeoutSetTask);
    Stream * const stm = taskInfo->stream;
    UNUSED(sqBaseAddr);
    ConstructDavidSqeForHeadCommon(taskInfo, davidSqe);
    RtDavidStarsAicpuControlSqe *const sqe = &(davidSqe->aicpuControlSqe);
    sqe->header.type = RT_DAVID_SQE_TYPE_AICPU_D;
    sqe->header.blockDim = 1U;

    sqe->kernelType = static_cast<uint16_t>(TS_AICPU_KERNEL_AICPU);
    sqe->batchMode = 0U;
    sqe->topicType = 0U;

    sqe->qos = stm->Device_()->GetTsdQos();
    sqe->res2 = 0U;
    sqe->sqeIndex = 0U; // useless
    sqe->kernelCredit = RT_STARS_DEFAULT_AICPU_KERNEL_CREDIT;

    sqe->usrData.pid = 0U;
    sqe->usrData.cmdType = static_cast<uint8_t>(TS_AICPU_TIMEOUT_CONFIG);
    sqe->usrData.vfId = 0U;
    sqe->usrData.tid = 0U;
    sqe->usrData.tsId = 0U;
    sqe->usrData.u.timeoutCfg.opWaitTimeoutEn = timeoutSetTask->opWaitTimeoutEn;
    sqe->usrData.u.timeoutCfg.opWaitTimeout = timeoutSetTask->opWaitTimeout;

    sqe->usrData.u.timeoutCfg.opExecuteTimeoutEn = timeoutSetTask->opExecuteTimeoutEn;
    if ((timeoutSetTask->opExecuteTimeoutEn) && (timeoutSetTask->opExecuteTimeout == 0U)) {
        sqe->usrData.u.timeoutCfg.opExecuteTimeout = RT_STARS_AICPU_DEFAULT_TIMEOUT;
    } else {
        sqe->usrData.u.timeoutCfg.opExecuteTimeout = timeoutSetTask->opExecuteTimeout;
    }

    sqe->subTopicId = 0U;
    sqe->topicId = 5U; // EVENT_TS_CTRL_MSG
    sqe->groupId = 0U;
    sqe->usrDataLen = 20U;

    sqe->destPid = 0U;
    PrintDavidSqe(davidSqe, "TaskTimeoutSetTask");
    RT_LOG(RT_LOG_INFO, "TaskTimeoutSetTask, device_id=%u, stream_id=%d, task_id=%hu, task_sn=%u, "
        "topicType=%u, cmdType=%u.", stm->Device_()->Id_(), stm->Id_(), taskInfo->id, taskInfo->taskSn,
        static_cast<uint32_t>(sqe->topicType), sqe->usrData.cmdType);
}

}  // namespace runtime
}  // namespace cce