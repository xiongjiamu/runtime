/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_FUSION_KERNEL_TASK_H
#define CCE_RUNTIME_FUSION_KERNEL_TASK_H

#include "task_info.hpp"
#include "sqe/v200_base/stars_david.hpp"

namespace cce {
namespace runtime {

void ConstructAicpuSubSqeBase(TaskInfo * const taskInfo, rtDavidSqe_t * const davidSqe, uint32_t &sqeIndex,
    uint32_t aicpuIndex, uint32_t taskIdx, uint64_t sqBaseAddr);
void ConstructAicpuSubSqe(TaskInfo * const taskInfo, rtDavidSqe_t * const davidSqe, uint32_t &sqeIndex,
    uint32_t aicpuIndex, uint32_t taskIdx, uint64_t sqBaseAddr);
void DoCompleteSuccessForFusionKernelTask(TaskInfo* taskInfo, const uint32_t devId);
void FusionKernelTaskUnInit(TaskInfo* taskInfo);
void PrintErrorInfoForFusionKernelTask(TaskInfo* taskInfo, const uint32_t devId);
void SetStarsResultForFusionKernelTask(TaskInfo* taskInfo, const rtLogicCqReport_t &logicCq);
rtError_t LaunchFusionKernel(Stream* stm, void* const fusionKernelInfo, rtFusionArgsEx_t* argsInfo);
void GetAicAivTypeForFusion(uint8_t mixType, rtKernelAttrType kernelAttrType, uint8_t &aicAivType);
void AixKernelTaskInitForFusion(
    TaskInfo* const taskInfo, const rtAicAivFusionInfo_t* const aicAivInfo,
    const LaunchTaskCfgInfo_t* const launchTaskCfg);
void FusionKernelTaskInit(TaskInfo* taskInfo);
void ConstructDavidSqeForFusionKernelTask(TaskInfo* const taskInfo, rtDavidSqe_t* const davidSqe, uint64_t sqBaseAddr);

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_FUSION_KERNEL_TASK_H