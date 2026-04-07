/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "fusion_sqe.hpp"
#include "runtime.hpp"
#include "ccu_sqe.hpp"

namespace cce {
namespace runtime {

static uint16_t GetFusionSchemMode(const Kernel* const kernel, uint8_t schemMode)
{
    if (schemMode == RT_SCHEM_MODE_END) {
        if (kernel != nullptr) {
            return static_cast<uint16_t>(kernel->GetSchedMode());
        } else {
            return static_cast<uint16_t>(RT_SCHEM_MODE_NORMAL);
        }
    }
    return static_cast<uint16_t>(schemMode);
}

static void CheckFusionBlockDim(const Stream* const stm, const uint16_t sqeType, const uint16_t blockDim)
{
    rtDevResLimitType_t coreType = RT_DEV_RES_TYPE_MAX;
    if (sqeType == RT_DAVID_SQE_TYPE_AIC) {
        coreType = RT_DEV_RES_CUBE_CORE;
    } else if (sqeType == RT_DAVID_SQE_TYPE_AIV) {
        coreType = RT_DEV_RES_VECTOR_CORE;
    } else {
        return;
    }

    const uint32_t coreNum = stm->Device_()->GetResInitValue(coreType);
    COND_RETURN_VOID_WARN(
        blockDim > coreNum, "blockDim exceeds coreNum, drv deviceId=%u, coreType=%d, blockDim=%hu, coreNum=%u",
        stm->Device_()->Id_(), coreType, blockDim, coreNum);
}

static void ConfigFusionDieFriendly(
    const TaskInfo* taskInfo, RtDavidStarsAicAivKernelSqe* const sqe, const Stream* const stm)
{
    sqe->dieFriendly = 1U;
#ifndef CFG_DEV_PLATFORM_PC
    const uint8_t dieNum = stm->Device_()->GetDavidDieNum();
    if (dieNum <= 1U) {
        sqe->dieFriendly = 0U;
    }
#else
    UNUSED(stm);
#endif

    const uint16_t blkDim = taskInfo->u.fusionKernelTask.aicPart.dim;
    const uint16_t groupDim = taskInfo->u.fusionKernelTask.aicPart.groupDim;
    const uint16_t groupBlockDim = taskInfo->u.fusionKernelTask.aicPart.groupBlockDim;

    if (groupDim != 0U) {
        sqe->groupDim = groupDim;
        sqe->groupBlockdim = groupBlockDim;
        sqe->header.blockDim = groupDim * groupBlockDim;
        return;
    }

    sqe->groupDim = static_cast<uint16_t>(sqe->header.blockDim <= 1U ? 1U : 2U);
    const uint16_t value = static_cast<uint16_t>(blkDim / sqe->groupDim);
    sqe->groupBlockdim = (static_cast<uint16_t>(sqe->header.blockDim % sqe->groupDim) == 0U) ? value : (value + 1U);
}

static void ConstructFusionCommonAicAivSqePart(
    const FusionTaskInfoAicPart* const kernelInfo, RtDavidStarsAicAivKernelSqe* const sqe, const TaskInfo* taskInfo,
    const Stream* const stm)
{
    const Kernel* kernelPtr = taskInfo->u.fusionKernelTask.aicPart.kernel;
    uint32_t minStackSize = 0U;
    if (kernelPtr != nullptr) {
        minStackSize = kernelPtr->GetMinStackSize1();
    }
    if (((kernelInfo->kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) || (stm->IsDebugRegister() && (!stm->GetBindFlag()))) {
        sqe->header.postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
    }
    sqe->header.blockDim = kernelInfo->dim;

    ConfigFusionDieFriendly(taskInfo, sqe, stm);
    sqe->kernelCredit = static_cast<uint8_t>(GetAicoreKernelCredit(taskInfo->u.aicTaskInfo.timeout));
    sqe->mix = 0U;
    sqe->loose = 1U;
    sqe->sqeLength = 0U;

    if ((!stm->GetBindFlag()) && (Runtime::Instance()->GetBiuperfProfFlag())) {
        if (sqe->header.postP == RT_STARS_SQE_INT_DIR_TO_TSCPU) {
            RT_LOG(RT_LOG_WARNING, "post-p has already be set, service scenarios conflict.");
        } else {
            sqe->header.postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
            sqe->featureFlag = static_cast<uint8_t>(sqe->featureFlag | SQE_BIZ_FLAG_BIUPERF);
        }
    }

    if ((kernelInfo->kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) {
        if (stm->IsOverflowEnable()) {
            sqe->header.preP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        }
        sqe->featureFlag = static_cast<uint8_t>(sqe->featureFlag | SQE_BIZ_FLAG_DATADUMP);
    }

    if (Runtime::Instance()->GetL2CacheProfFlag()) {
        sqe->header.postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        sqe->featureFlag = static_cast<uint8_t>(sqe->featureFlag | SQE_BIZ_FLAG_L2CACHE);
    }

    RT_LOG(
        RT_LOG_INFO, "sqe dieFriendly=%u, blockdim=%u, groupDim=%u, groupBlockDim=%u, featureFlag=%u.",
        sqe->dieFriendly, sqe->header.blockDim, sqe->groupDim, sqe->groupBlockdim, sqe->featureFlag);
    uint64_t stackPhyBase = RtPtrToValue(stm->Device_()->GetStackPhyBase32k());
    if (unlikely(minStackSize > KERNEL_STACK_SIZE_32K)) {
        stackPhyBase = RtPtrToValue(stm->Device_()->GetCustomerStackPhyBase());
        const uint32_t stackLevel = stm->Device_()->GetDeviceCustomerStackLevel();
        sqe->aicTaskParamPtrHigh = (sqe->aicTaskParamPtrHigh & 0x000FFFFFU) | (stackLevel << 20U);
        sqe->aivTaskParamPtrHigh = (sqe->aivTaskParamPtrHigh & 0x000FFFFFU) | (stackLevel << 20U);
    }
    sqe->stackPhyBaseLow = static_cast<uint32_t>(stackPhyBase);
    sqe->stackPhyBaseHigh = static_cast<uint32_t>(stackPhyBase >> UINT32_BIT_NUM);
}

static void ConstructFusionMixSqePart(
    FusionTaskInfoAicPart* const kernelInfo, RtDavidStarsAicAivKernelSqe* const sqe, uint64_t addr)
{
    uint8_t mixType = static_cast<uint8_t>(NO_MIX);
    const uint64_t funcAddr = kernelInfo->funcAddr;
    const uint64_t funcAddr2 = kernelInfo->funcAddr1;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    if (kernelInfo->kernel != nullptr) {
        mixType = kernelInfo->kernel->GetMixType();
        prefetchCnt1 = kernelInfo->kernel->PrefetchCnt1_();
        prefetchCnt2 = kernelInfo->kernel->PrefetchCnt2_();
    }
    sqe->mix = 0U;
    sqe->piMix = 0U;
    sqe->aivSimtDcuSmSize = kernelInfo->simtDcuSmSize;
    switch (mixType) {
        case MIX_AIC:
            sqe->aicPmg = 0U;
            sqe->aicPartId = kernelInfo->partId;
            sqe->aicQos = kernelInfo->qos;
            sqe->aicWrrRd = RT_DAVID_AIC_WRR_RD;
            sqe->aicWrrWr = RT_DAVID_AIC_WRR_WR;
            sqe->aicIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
            sqe->aivIcachePrefetchCnt = 0U;
            sqe->aivPmg = 0U;
            sqe->aivPartId = 0U;
            sqe->res4 = 0U;
            sqe->aivQos = 0U;
            sqe->aivWrrRd = 0U;
            sqe->aivWrrWr = 0U;
            sqe->aicStartPcLow = static_cast<uint32_t>(funcAddr);
            sqe->aivStartPcLow = 0U;
            sqe->aicStartPcHigh = static_cast<uint16_t>(funcAddr >> UINT32_BIT_NUM);
            sqe->aivStartPcHigh = 0U;
            sqe->aicTaskParamPtrLow = static_cast<uint32_t>(addr);
            sqe->aicTaskParamPtrHigh =
                (sqe->aicTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
            sqe->aivTaskParamPtrLow = 0U;
            sqe->aivTaskParamPtrHigh = 0U;
            break;
        case MIX_AIV:
            sqe->aicPmg = 0U;
            sqe->aicPartId = 0U;
            sqe->aicQos = 0U;
            sqe->aicWrrRd = 0U;
            sqe->aicWrrWr = 0U;
            sqe->aicIcachePrefetchCnt = 0U;
            sqe->aivIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
            sqe->aivPmg = 0U;
            sqe->aivPartId = kernelInfo->partId;
            sqe->res4 = 0U;
            sqe->aivQos = kernelInfo->qos;
            sqe->aivWrrRd = RT_DAVID_AIV_WRR_RD;
            sqe->aivWrrWr = RT_DAVID_AIV_WRR_WR;
            sqe->aicStartPcLow = 0U;
            sqe->aivStartPcLow = static_cast<uint32_t>(funcAddr);
            sqe->aicStartPcHigh = 0U;
            sqe->aivStartPcHigh = static_cast<uint16_t>(funcAddr >> UINT32_BIT_NUM);
            sqe->aicTaskParamPtrLow = 0U;
            sqe->aicTaskParamPtrHigh = 0U;
            sqe->aivTaskParamPtrLow = static_cast<uint32_t>(addr);
            sqe->aivTaskParamPtrHigh =
                (sqe->aivTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
            break;
        case MIX_AIC_AIV_MAIN_AIC:
        case MIX_AIC_AIV_MAIN_AIV:
            sqe->mix = 1U;
            sqe->aicPmg = 0U;
            sqe->aicPartId = kernelInfo->partId;
            sqe->piMix = 1U;
            sqe->aicQos = kernelInfo->qos;
            sqe->aicWrrRd = RT_DAVID_AIC_WRR_RD;
            sqe->aicWrrWr = RT_DAVID_AIC_WRR_WR;
            sqe->aicIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
            sqe->aivIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt2);
            sqe->aivPmg = 0U;
            sqe->aivPartId = kernelInfo->partId;
            sqe->res4 = 0U;
            sqe->aivQos = kernelInfo->qos;
            sqe->aivWrrRd = RT_DAVID_AIV_WRR_RD;
            sqe->aivWrrWr = RT_DAVID_AIV_WRR_WR;
            sqe->aicStartPcLow = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            sqe->aivStartPcLow = static_cast<uint32_t>(funcAddr2 & MASK_32_BIT);
            sqe->aicStartPcHigh = static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            sqe->aivStartPcHigh = static_cast<uint16_t>((funcAddr2 >> UINT32_BIT_NUM) & MASK_32_BIT);
            sqe->aicTaskParamPtrLow = static_cast<uint32_t>(addr);
            sqe->aicTaskParamPtrHigh =
                (sqe->aicTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
            sqe->aivTaskParamPtrLow = static_cast<uint32_t>(addr);
            sqe->aivTaskParamPtrHigh =
                (sqe->aivTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
            break;
        default:
            RT_LOG(RT_LOG_ERROR, "DavinciKernelTask mix error. ");
            return;
    }
}

static void ConstructFusionAicSqePart(
    FusionTaskInfoAicPart* const kernelInfo, RtDavidStarsAicAivKernelSqe* const sqe, uint64_t addr,
    const Stream* const stm)
{
    uint8_t schemMode = kernelInfo->schemMode;
    const Kernel* kernel = kernelInfo->kernel;
    const uint64_t funcAddr = kernelInfo->funcAddr;
    uint32_t prefetchCnt1 = 0U;
    if (kernel != nullptr) {
        prefetchCnt1 = kernel->PrefetchCnt1_();
    }
    sqe->header.type = RT_DAVID_SQE_TYPE_AIC;
    sqe->aicPmg = 0U;
    sqe->aicPartId = kernelInfo->partId;
    sqe->piMix = 0U;
    sqe->aicQos = kernelInfo->qos;
    sqe->aicWrrRd = RT_DAVID_AIC_WRR_RD;
    sqe->aicWrrWr = RT_DAVID_AIC_WRR_WR;
    sqe->aicIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
    sqe->aivIcachePrefetchCnt = 0U;
    sqe->aivPmg = 0U;
    sqe->aivPartId = 0U;
    sqe->res4 = 0U;
    sqe->aivQos = 0U;
    sqe->aivWrrRd = 0U;
    sqe->aivWrrWr = 0U;
    uint16_t curSchemMode = GetFusionSchemMode(kernel, schemMode);
    sqe->schem = curSchemMode;
    if (curSchemMode == RT_SCHEM_MODE_BATCH) {
        const uint16_t sqeType = sqe->header.type;
        const uint16_t blockDim = sqe->header.blockDim;
        CheckFusionBlockDim(stm, sqeType, blockDim);
    }
    sqe->ratio = 1U;
    sqe->aicStartPcLow = static_cast<uint32_t>(funcAddr);
    sqe->aivStartPcLow = 0U;
    sqe->aicStartPcHigh = static_cast<uint16_t>(funcAddr >> UINT32_BIT_NUM);
    sqe->aivStartPcHigh = 0U;
    sqe->aivSimtDcuSmSize = kernelInfo->simtDcuSmSize;
    sqe->aicTaskParamPtrLow = static_cast<uint32_t>(addr);
    sqe->aicTaskParamPtrHigh = (sqe->aicTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
    sqe->aivTaskParamPtrLow = 0U;
    sqe->aivTaskParamPtrHigh = 0U;
    RT_LOG(
        RT_LOG_INFO, "set cfgInfo schemMode=%u, sqe_schem=%u, ratio=%u, aivSimtDcuSmSize=%u.", schemMode, sqe->schem,
        sqe->ratio, sqe->aivSimtDcuSmSize);
}

static void ConstructFusionAivSqePart(
    const FusionTaskInfoAicPart* const kernelInfo, RtDavidStarsAicAivKernelSqe* const sqe, uint64_t addr,
    const Stream* const stm)
{
    const uint64_t funcAddr = kernelInfo->funcAddr;
    uint8_t schemMode = kernelInfo->schemMode;
    const Kernel* kernel = kernelInfo->kernel;
    uint32_t prefetchCnt1 = 0U;
    if (kernel != nullptr) {
        prefetchCnt1 = kernel->PrefetchCnt1_();
    }
    sqe->header.type = RT_DAVID_SQE_TYPE_AIV;
    sqe->aicPmg = 0U;
    sqe->aicPartId = 0U;
    sqe->piMix = 0U;
    sqe->aicQos = 0U;
    sqe->aicWrrRd = 0U;
    sqe->aicWrrWr = 0U;
    sqe->aicIcachePrefetchCnt = 0U;
    sqe->aivIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
    sqe->aivPmg = 0U;
    sqe->aivPartId = kernelInfo->partId;
    sqe->res4 = 0U;
    sqe->aivQos = kernelInfo->qos;
    sqe->aivWrrRd = RT_DAVID_AIV_WRR_RD;
    sqe->aivWrrWr = RT_DAVID_AIV_WRR_WR;
    uint16_t curSchemMode = GetFusionSchemMode(kernel, schemMode);
    sqe->schem = curSchemMode;
    if (curSchemMode == RT_SCHEM_MODE_BATCH) {
        const uint16_t sqeType = sqe->header.type;
        const uint16_t blockDim = sqe->header.blockDim;
        CheckFusionBlockDim(stm, sqeType, blockDim);
    }
    sqe->ratio = 1U;
    sqe->aicStartPcLow = 0U;
    sqe->aivStartPcLow = static_cast<uint32_t>(funcAddr);
    sqe->aicStartPcHigh = 0U;
    sqe->aivStartPcHigh = static_cast<uint16_t>(funcAddr >> UINT32_BIT_NUM);
    sqe->aivSimtDcuSmSize = kernelInfo->simtDcuSmSize;
    sqe->aicTaskParamPtrLow = 0U;
    sqe->aicTaskParamPtrHigh = 0U;
    sqe->aivTaskParamPtrLow = static_cast<uint32_t>(addr);
    sqe->aivTaskParamPtrHigh = (sqe->aivTaskParamPtrHigh & 0xFFF00000U) | static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
    RT_LOG(
        RT_LOG_INFO, "set cfgInfo schemMode=%u, sqe_schem=%u, ratio=%u, aivSimtDcuSmSize=%u.", schemMode, sqe->schem,
        sqe->ratio, sqe->aivSimtDcuSmSize);
}

static void ConstructCommonAicAivSubSqe(const TaskInfo* taskInfo, rtDavidSqe_t* const davidSqe)
{
    RtDavidStarsAicAivKernelSqe* sqe = &(davidSqe->aicAivSqe);
    const FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    Stream* const stm = taskInfo->stream;
    ConstructFusionCommonAicAivSqePart(&(fusionKernelTask->aicPart), sqe, taskInfo, stm);
}

static void ConstructAicSubSqe(
    const TaskInfo* taskInfo, rtDavidSqe_t* const davidSqe, uint32_t idx, uint64_t sqBaseAddr)
{
    rtDavidSqe_t* sqeAddr = &davidSqe[idx];
    if (sqBaseAddr != 0ULL) {
        const uint32_t pos = taskInfo->id + idx;
        sqeAddr = GetSqPosAddr(sqBaseAddr, pos);
    }
    ConstructDavidSqeForHeadCommon(taskInfo, sqeAddr);
    ConstructCommonAicAivSubSqe(taskInfo, sqeAddr);

    RtDavidStarsAicAivKernelSqe* sqe = &(sqeAddr->aicAivSqe);
    const FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    const uint64_t addr = RtPtrToValue(fusionKernelTask->args);
    Stream* const stm = taskInfo->stream;
    ConstructFusionAicSqePart(&(fusionKernelTask->aicPart), sqe, addr, stm);

    PrintDavidSqe(sqeAddr, "FusionKernelTask-Aic");
}

static void ConstructAivSubSqe(
    const TaskInfo* taskInfo, rtDavidSqe_t* const davidSqe, uint32_t idx, uint64_t sqBaseAddr)
{
    rtDavidSqe_t* sqeAddr = &davidSqe[idx];
    if (sqBaseAddr != 0ULL) {
        const uint32_t pos = taskInfo->id + idx;
        sqeAddr = GetSqPosAddr(sqBaseAddr, pos);
    }
    ConstructDavidSqeForHeadCommon(taskInfo, sqeAddr);
    ConstructCommonAicAivSubSqe(taskInfo, sqeAddr);
    RtDavidStarsAicAivKernelSqe* sqe = &(sqeAddr->aicAivSqe);
    const FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    const uint64_t addr = RtPtrToValue(fusionKernelTask->args);
    Stream* const stm = taskInfo->stream;
    ConstructFusionAivSqePart(&(fusionKernelTask->aicPart), sqe, addr, stm);

    PrintDavidSqe(sqeAddr, "FusionKernelTask-Aiv");
}

static void SetMixStartPcAndParamForFusionKernel(const TaskInfo* taskInfo, rtDavidSqe_t* const davidSqe)
{
    RtDavidStarsAicAivKernelSqe* sqe = &(davidSqe->aicAivSqe);
    const FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    const uint64_t addr = RtPtrToValue(fusionKernelTask->args);
    ConstructFusionMixSqePart(&(fusionKernelTask->aicPart), sqe, addr);
}

static void ConstructMixSubSqe(
    const TaskInfo* const taskInfo, rtDavidSqe_t* const davidSqe, uint32_t idx, uint64_t sqBaseAddr)
{
    rtDavidSqe_t* sqeAddr = &davidSqe[idx];
    if (sqBaseAddr != 0ULL) {
        const uint32_t pos = taskInfo->id + idx;
        sqeAddr = GetSqPosAddr(sqBaseAddr, pos);
    }
    ConstructDavidSqeForHeadCommon(taskInfo, sqeAddr);
    ConstructCommonAicAivSubSqe(taskInfo, sqeAddr);

    RtDavidStarsAicAivKernelSqe* sqe = &(sqeAddr->aicAivSqe);
    Stream* const stm = taskInfo->stream;
    const FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    const FusionTaskInfoAicPart* aicPart = &(fusionKernelTask->aicPart);
    uint8_t taskRation = 0U;
    uint8_t mixType = static_cast<uint8_t>(NO_MIX);
    uint8_t schemMode = aicPart->schemMode;
    const Kernel* kernel = aicPart->kernel;
    if (kernel != nullptr) {
        taskRation = static_cast<uint8_t>(kernel->GetTaskRation());
        mixType = kernel->GetMixType();
    }

    if ((mixType == static_cast<uint8_t>(MIX_AIC)) || (mixType == static_cast<uint8_t>(MIX_AIC_AIV_MAIN_AIC))) {
        sqe->header.type = RT_DAVID_SQE_TYPE_AIC;
    } else {
        sqe->header.type = RT_DAVID_SQE_TYPE_AIV;
    }

    SetMixStartPcAndParamForFusionKernel(taskInfo, sqeAddr);

    uint16_t curSchemMode = GetFusionSchemMode(kernel, schemMode);
    sqe->schem = curSchemMode;
    if (curSchemMode == RT_SCHEM_MODE_BATCH) {
        const uint16_t sqeType = sqe->header.type;
        const uint16_t blockDim = sqe->header.blockDim;
        CheckFusionBlockDim(stm, sqeType, blockDim);
    }
    sqe->ratio = 1U;
    if (sqe->mix == 1U) {
        sqe->ratio = taskRation;
        if ((sqe->header.type == RT_DAVID_SQE_TYPE_AIC) && (sqe->ratio == DEFAULT_TASK_RATION)) {
            sqe->loose = 0U;
        }
    }
    RT_LOG(
        RT_LOG_INFO,
        "sqeIndex=%u, mixType=%u, cfgInfo schemMode=%u, sqe_schem=%hu, ratio=%hhu, loose=%u, piMix=%u, "
        "aivSimtDcuSmSize=%u.",
        idx, mixType, schemMode, sqe->schem, sqe->ratio, sqe->loose, sqe->piMix, sqe->aivSimtDcuSmSize);

    PrintDavidSqe(sqeAddr, "FusionKernelTask-Mix");
}

static void UpdateHeaderForFusionKernel(
    const TaskInfo* const taskInfo, rtDavidSqe_t* const davidSqe, const uint32_t sqeIndex, const uint64_t sqBaseAddr)
{
    rtDavidSqe_t* sqeHeadAddr = &davidSqe[0];
    rtDavidSqe_t* sqeAixAddr = &davidSqe[sqeIndex];
    if (sqBaseAddr != 0ULL) {
        sqeHeadAddr = GetSqPosAddr(sqBaseAddr, static_cast<uint32_t>(taskInfo->id));
        sqeAixAddr = GetSqPosAddr(sqBaseAddr, static_cast<uint32_t>(taskInfo->id) + sqeIndex);
    }
    rtDavidStarsCommonSqe_t* sqeHead = &(sqeHeadAddr->commonSqe);
    RtDavidStarsAicAivKernelSqe* sqeAix = &(sqeAixAddr->aicAivSqe);
    if ((sqeAix->featureFlag & SQE_BIZ_FLAG_DATADUMP) == 0U) {
        return;
    }
    sqeHead->sqeHeader.preP = sqeAix->header.preP;
    sqeHead->sqeHeader.postP = sqeAix->header.postP;
    PrintDavidSqe(sqeHeadAddr, "FusionKernelTask-FirstSqe");
}

static void ConstructAicAivSubSqe(
    const TaskInfo* const taskInfo, rtDavidSqe_t* const davidSqe, uint32_t& sqeIndex, const uint64_t sqBaseAddr)
{
    const FusionTaskInfoAicPart* aicPart = &(taskInfo->u.fusionKernelTask.aicPart);
    const uint8_t mixType = (aicPart->kernel != nullptr) ? aicPart->kernel->GetMixType() : static_cast<uint8_t>(NO_MIX);
    if (mixType != static_cast<uint8_t>(NO_MIX)) {
        ConstructMixSubSqe(taskInfo, davidSqe, sqeIndex, sqBaseAddr);
    } else {
        if (taskInfo->u.fusionKernelTask.aicAivType == 0) {
            ConstructAicSubSqe(taskInfo, davidSqe, sqeIndex, sqBaseAddr);
        } else {
            ConstructAivSubSqe(taskInfo, davidSqe, sqeIndex, sqBaseAddr);
        }
    }
    RT_LOG(
        RT_LOG_INFO, "sqeIndex=%u, mixType=%hhu, aicAivType=%hhu.", sqeIndex, mixType,
        taskInfo->u.fusionKernelTask.aicAivType);

    UpdateHeaderForFusionKernel(taskInfo, davidSqe, sqeIndex, sqBaseAddr);
    sqeIndex++;
}

void ConstructDavidSqeForFusionKernelTask(TaskInfo* const taskInfo, rtDavidSqe_t* const davidSqe, uint64_t sqBaseAddr)
{
    rtError_t error = RT_ERROR_NONE;
    FusionTaskInfo* const fusionKernelTask = &(taskInfo->u.fusionKernelTask);
    rtFunsionTaskInfo_t* const fusionKernelInfo = static_cast<rtFunsionTaskInfo_t*>(fusionKernelTask->fusionKernelInfo);
    uint32_t aicpuIndex = 0U;
    uint32_t sqeIndex = 0U;

    for (uint32_t idx = 0U; idx < fusionKernelInfo->subTaskNum; idx++) {
        switch (fusionKernelInfo->subTask[idx].type) {
            case RT_FUSION_AICORE:
                ConstructAicAivSubSqe(taskInfo, davidSqe, sqeIndex, sqBaseAddr);
                break;
            case RT_FUSION_AICPU:
            case RT_FUSION_HCOM_CPU:
                ConstructAicpuSubSqe(taskInfo, davidSqe, sqeIndex, aicpuIndex, idx, sqBaseAddr);
                aicpuIndex++;
                break;
            case RT_FUSION_CCU:
                error = ConstructCcuSubSqe(taskInfo, davidSqe, sqeIndex, idx, sqBaseAddr);
                break;
            default:
                break;
        }
        if (error != RT_ERROR_NONE) {
            davidSqe->commonSqe.sqeHeader.type = RT_DAVID_SQE_TYPE_INVALID;
            RT_LOG(RT_LOG_ERROR, "Fusion kernel sqe proc failed, ret=%#x.", error);
        }
    }
    RT_LOG(
        RT_LOG_INFO, "FusionTask, device_id=%u, stream_id=%d, task_id=%hu, task_sn=%u, sub_type=%hhu.",
        taskInfo->stream->Device_()->Id_(), taskInfo->stream->Id_(), taskInfo->id, taskInfo->taskSn,
        fusionKernelTask->sqeSubType);
}

} // namespace runtime
} // namespace cce
