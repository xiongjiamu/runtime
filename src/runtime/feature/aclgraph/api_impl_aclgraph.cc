/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "cond_c.hpp"
#include "internal_error_define.hpp"
#include "label_c.hpp"
#include "dvpp_c.hpp"
#include "stars_common_task.h"
#include "cmo_barrier_c.hpp"
#include "api_impl.hpp"
#include "base.hpp"
#include "stream.hpp"
#include "stream_sqcq_manage.hpp"
#include "event.hpp"
#include "ipc_event.hpp"
#include "program.hpp"
#include "notify.hpp"
#include "group_device.hpp"
#include "task.hpp"
#include "host_task.hpp"
#include "osal.hpp"
#include "profiler.hpp"
#include "npu_driver.hpp"
#include "device_state_callback_manager.hpp"
#include "task_fail_callback_manager.hpp"
#include "prof_ctrl_callback_manager.hpp"
#include "event_state_callback_manager.hpp"
#include "profiling_agent.hpp"
#include "error_message_manage.hpp"
#include "device_msg_handler.hpp"
#include "thread_local_container.hpp"
#include "inner_thread_local.hpp"
#include "dvpp_grp.hpp"
#include "driver/ascend_hal.h"
#include "task_submit.hpp"
#include "platform/platform_info.h"
#include "stream_factory.hpp"
#include "device/device_error_proc.hpp"
#include "stream_state_callback_manager.hpp"
#include "heterogenous.h"
#include "capture_model.hpp"
#include "capture_model_utils.hpp"
#include "capture_adapt.hpp"
#include "stars_engine.hpp"
#include "memcpy_c.hpp"
#include "binary_loader.hpp"
#include "args_handle_allocator.hpp"
#include "para_convertor.hpp"
#include "stub_task.hpp"
#include "soc_info.h"
#include "task_execute_time.h"
#include "register_memory.hpp"
#include "global_state_manager.hpp"
#include "mem_type.hpp"
#include "inner_kernel.h"
#include "rt_inner_model.h"
#include "rt_inner_stream.h"
#include "rt_inner_device.h"
#include "rt_inner_task.h"
#include "kernel_dfx_info.hpp"
#include "aicpu_c.hpp"
#include "event_task.h"
#include "kernel_utils.hpp"
#include "uvm_callback.hpp"
#include "api_soma.hpp"

#define RT_DRV_FAULT_CNT 25U
#define NULL_STREAM_PTR_RETURN_MSG(STREAM)     NULL_PTR_RETURN_MSG((STREAM), RT_ERROR_STREAM_NULL)


namespace {
constexpr uint32_t MEM_POLICY_MASK = 0xFFU;
constexpr uint32_t MEM_TYPE_MASK = 0xFF00U;
constexpr int32_t MEMCPY_BATCH_ASYNC_FEATURE = 3;

}

namespace cce {
namespace runtime {

rtError_t ApiImpl::StreamBeginCapture(Stream * const stm, const rtStreamCaptureMode mode)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    COND_RETURN_ERROR_MSG_INNER(stm->Model_() != nullptr, RT_ERROR_STREAM_MODEL,
        "stream is binded, stream_id=%d, model_id=%u.", stm->Id_(), stm->Model_()->Id_());
    COND_RETURN_ERROR_MSG_INNER((stm == curCtx->DefaultStream_()), RT_ERROR_FEATURE_NOT_SUPPORT,
        "the default stream cannot be captured.");

    return curCtx->StreamBeginCapture(stm, mode);
}

rtError_t ApiImpl::StreamEndCapture(Stream * const stm, Model ** const captureMdl)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    COND_RETURN_ERROR_MSG_INNER(stm->Model_() != nullptr, RT_ERROR_STREAM_MODEL,
        "stream is binded, stream_id=%d, model_id=%u.", stm->Id_(), stm->Model_()->Id_());
    COND_RETURN_ERROR_MSG_INNER((stm == curCtx->DefaultStream_()), RT_ERROR_FEATURE_NOT_SUPPORT,
        "the default stream cannot be captured.");

    return curCtx->StreamEndCapture(stm, captureMdl);
}

rtError_t ApiImpl::StreamBeginTaskUpdate(Stream * const stm, TaskGroup * handle)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    return curCtx->StreamBeginTaskUpdate(stm, handle);
}

rtError_t ApiImpl::StreamEndTaskUpdate(Stream * const stm)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    return curCtx->StreamEndTaskUpdate(stm);
}

rtError_t ApiImpl::StreamGetCaptureInfo(const Stream * const stm, rtStreamCaptureStatus * const status,
                                        Model ** const captureMdl)
{
    Stream *captureStream = stm->GetCaptureStream();
    const rtStreamCaptureStatus statusTmp = stm->GetCaptureStatus();
    Model *mdlTmp = nullptr;

    if ((statusTmp != RT_STREAM_CAPTURE_STATUS_NONE) && (captureStream != nullptr)) {
        mdlTmp = captureStream->Model_();
        if (mdlTmp == nullptr) {
            RT_LOG(RT_LOG_WARNING, "stream is not in capture status, stream_id=%d.", stm->Id_());
        }
    }

    if (status != nullptr) {
        *status = statusTmp;
    }

    if (captureMdl != nullptr) {
        *captureMdl = mdlTmp;
    }

    return RT_ERROR_NONE;
}

rtError_t ApiImpl::ModelGetNodes(const Model * const mdl, uint32_t * const num)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT,
        "model context is not current ctx, model_id=%u.", mdl->Id_());

    return curCtx->ModelGetNodes(mdl, num);
}

rtError_t ApiImpl::ModelDebugDotPrint(const Model * const mdl)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT,
        "model context is not current ctx, model_id=%u.", mdl->Id_());

    return curCtx->ModelDebugDotPrint(mdl);
}

rtError_t ApiImpl::ModelDebugJsonPrint(const Model * const mdl, const char* path, const uint32_t flags)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(mdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT,
        "model context is not current ctx, model_id=%u.", mdl->Id_());

    return curCtx->ModelDebugJsonPrint(mdl, path, flags);
}

rtError_t ApiImpl::StreamAddToModel(Stream * const stm, Model * const captureMdl)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    COND_RETURN_ERROR_MSG_INNER(stm->Model_() != nullptr, RT_ERROR_STREAM_MODEL,
        "stream is binded, stream_id=%d, model_id=%u.", stm->Id_(), stm->Model_()->Id_());
    COND_RETURN_ERROR_MSG_INNER(captureMdl->Context_() != curCtx, RT_ERROR_MODEL_CONTEXT,
        "model context is not current ctx, model_id=%u.", captureMdl->Id_());
    COND_RETURN_ERROR_MSG_INNER((stm == curCtx->DefaultStream_()), RT_ERROR_FEATURE_NOT_SUPPORT,
        "the default stream cannot be captured.");

    return curCtx->StreamAddToModel(stm, captureMdl);
}

rtError_t ApiImpl::ThreadExchangeCaptureMode(rtStreamCaptureMode * const mode)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    return curCtx->ThreadExchangeCaptureMode(mode);
}

rtError_t ApiImpl::StreamBeginTaskGrp(Stream * const stm)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    return curCtx->StreamBeginTaskGrp(stm);
}

rtError_t ApiImpl::StreamEndTaskGrp(Stream * const stm, TaskGroup ** const handle)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream is not in current ctx, stream_id=%d.", stm->Id_());
    return curCtx->StreamEndTaskGrp(stm, handle);
}

} // namespace runtime
} // namespace cce
