/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "aicpu_c.hpp"
#include "base.hpp"

namespace cce {
namespace runtime {

rtError_t StreamLaunchKernelEx(const void * const args, const uint32_t argsSize, const uint32_t flags,
    Stream * const stm)
{
    UNUSED(args);
    UNUSED(argsSize);
    UNUSED(flags);
    UNUSED(stm);
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}

rtError_t StreamLaunchCpuKernel(const rtKernelLaunchNames_t * const launchNames, const uint32_t coreDim,
        const rtArgsEx_t * const argsInfo, Stream * const stm, const uint32_t flag)
{
    UNUSED(launchNames);
    UNUSED(coreDim);
    UNUSED(argsInfo);
    UNUSED(stm);
    UNUSED(flag);
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}

rtError_t StreamLaunchCpuKernelExWithArgs(const uint32_t coreDim, const rtAicpuArgsEx_t * const argsInfo,
    const TaskCfg * const taskCfg, Stream * const stm, const uint32_t flag, const uint32_t kernelType,
    const Kernel * const kernel, const size_t cpuParamHeadOffset)
{
    UNUSED(coreDim);
    UNUSED(argsInfo);
    UNUSED(taskCfg);
    UNUSED(stm);
    UNUSED(flag);
    UNUSED(kernelType);
    UNUSED(kernel);
    UNUSED(cpuParamHeadOffset);
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}

} // namespace runtime
} // namespace cce