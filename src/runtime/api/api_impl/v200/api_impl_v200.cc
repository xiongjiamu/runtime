/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl_david.hpp"
#include "base.hpp"
#include "inner_thread_local.hpp"
#include "runtime.hpp"
#include "runtime/dev.h"
#include "error_message_manage.hpp"
#include "para_convertor.hpp"
#include "aix_c.hpp"
#include "context.hpp"
#include "stream_c.hpp"
#include "xpu/xpu_aicpu_c.hpp"
#include "xpu/xpu_device.hpp"
#include "tprt_api.h"
#include "tprt.hpp"

namespace cce {
namespace runtime {

rtError_t ApiImplDavid::XpuProfilingCommandHandle(uint32_t type, void *data, uint32_t len)
{
    if (type != PROF_CTRL_SWITCH) {
        RT_LOG(RT_LOG_WARNING, "dose not support the type: %u", type);
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }
    RT_LOG(RT_LOG_DEBUG, "len:%u.", len);
    NULL_PTR_RETURN_MSG(data, RT_ERROR_INVALID_VALUE);
 
    if (len != sizeof(rtProfCommandHandle_t)) {
        RT_LOG_OUTER_MSG_INVALID_PARAM(len, sizeof(rtProfCommandHandle_t));
        return RT_ERROR_INVALID_VALUE;
    }

    rtProfCommandHandle_t * const profilerConfig = static_cast<rtProfCommandHandle_t *>(data);
    if (profilerConfig->type == PROF_COMMANDHANDLE_TYPE_START) {
        Context * const curCtx = CurrentContext();
        CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
        XpuDevice * const xpuDevice = static_cast<XpuDevice *>(curCtx->Device_());
        xpuDevice->SetXpuTaskReportEnable(true);
        TprtProfilingEnable(true);
        return RT_ERROR_NONE;
    } else if (profilerConfig->type == PROF_COMMANDHANDLE_TYPE_STOP) {
        Context * const curCtx = CurrentContext();
        CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
        XpuDevice * const xpuDevice = static_cast<XpuDevice *>(curCtx->Device_());
        xpuDevice->SetXpuTaskReportEnable(false);
        TprtProfilingEnable(false);
        return RT_ERROR_NONE;
    } else {
        RT_LOG(RT_LOG_INFO, "runtime does not support type:%u", profilerConfig->type);
    }
    return RT_ERROR_NONE;
}

rtError_t ApiImplDavid::LaunchKernelV2(Kernel * const kernel, uint32_t blockDim, const RtArgsWithType * const argsWithType,
                                  Stream * const stm, const rtKernelLaunchCfg_t * const cfg)
{
    TaskCfg taskCfg = {};
    rtError_t error = ConvertLaunchCfgToTaskCfg(taskCfg, cfg);
    ERROR_RETURN(error, "convert task cfg failed, retCode=%#x.", error);

    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    NULL_PTR_RETURN_MSG(dev, RT_ERROR_DEVICE_NULL);

    Stream *curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);

    COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "Kernel launch with handle failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());
    
    if (IS_SUPPORT_CHIP_FEATURE(dev->GetChipType(), RtOptionalFeatureType::RT_FEATURE_XPU)) {
        return XpuLaunchKernelV2(kernel, blockDim, argsWithType, stm, taskCfg);
    }

    if (!kernel->Program_()->IsDeviceSoAndNameValid(curCtx->Device_()->Id_())) {
        RT_LOG(RT_LOG_WARNING, "kernel is invalid, device_id=%d", curCtx->Device_()->Id_());
        return RT_ERROR_KERNEL_INVALID;
    }
    // For the new launch logic, the nop task delivery is hidden in the launchKernel. only for aic/aiv kernel
    if ((kernel->GetKernelRegisterType() == RT_KERNEL_REG_TYPE_NON_CPU) && (taskCfg.isExtendValid == 1U) && (taskCfg.extend.blockTaskPrefetch)) {
        const uint8_t prefetchCnt = PREFETCH_CNT_CLOUD_V2;
        for (uint8_t cntIdx = 0U; cntIdx < prefetchCnt; cntIdx++) {
            error = NopTask(curStm);
            ERROR_RETURN_MSG_INNER(error, "launch nop task error, error=%#x.", error);
        }
    }

    return LaunchKernelByArgsWithType(kernel, blockDim, curStm, argsWithType, taskCfg);
}

}
}
