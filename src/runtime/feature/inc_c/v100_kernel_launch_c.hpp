/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_V100_KERNEL_LAUNCH_C_HPP
#define CCE_RUNTIME_V100_KERNEL_LAUNCH_C_HPP

#include "args_inner.h"
#include "runtime/base.h"
#include "runtime/kernel.h"

namespace cce {
namespace runtime {
class Context;
class Stream;
class Kernel;

rtError_t OBPLaunchKernel(Context * const curCtx, const void * const stubFunc, const uint32_t coreDim,
                       const rtArgsEx_t *argsInfo, rtL2Ctrl_t *l2ctrl, Stream *stm, const uint32_t flag,
                       const TaskCfg * const taskcfg, const bool isLaunchVec = false);

rtError_t OBPLaunchKernel(Context * const curCtx, Kernel * const kernel, const uint32_t coreDim, const rtArgsEx_t *argsInfo,
                       Stream *stm, const TaskCfg * const taskcfg, const bool isLaunchVec = false);

rtError_t OBPLaunchKernelWithHandle(Context * const curCtx, void * const hdl, const uint64_t tilingKey,
                                 const uint32_t coreDim, const rtArgsEx_t *argsInfo, rtL2Ctrl_t *l2ctrl,
                                 Stream *stm, const uint32_t flag, const rtTaskCfgInfo_t * const cfgInfo,
                                 const bool isLaunchVec = false);

// rtError_t OBPLaunchKernelEx(Context * const curCtx, const void * const args, const uint32_t argsSize,
//                          const uint32_t flags, Stream * const stm);
//
// rtError_t OBPLaunchCpuKernel(Context * const curCtx, const rtKernelLaunchNames_t * const launchNames,
//                           const uint32_t coreDim, const rtArgsEx_t * const argsInfo, Stream * const stm,
//                           const uint32_t flag);
//
// rtError_t OBPLaunchCpuKernelExWithArgs(Context * const curCtx, const uint32_t coreDim,
//                                     const rtAicpuArgsEx_t * const argsInfo, Stream * const stm,
//                                     const uint32_t flag, const uint32_t kernelType);
//
// rtError_t OBPLaunchCpuKernelExWithArgs(Context * const curCtx, const Kernel * const kernel, const uint32_t coreDim,
//                                     const rtCpuKernelArgs_t * const argsInfo, const TaskCfg &taskCfg,
//                                     Stream * const stm, const uint32_t flag);
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_V100_KERNEL_LAUNCH_C_HPP