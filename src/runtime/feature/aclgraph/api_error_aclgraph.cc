/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_error.hpp"
#include "api_error_aclgraph.hpp"
#include "aclgraph_capture_event.h"
#include "api.hpp"
#include "capture_model_utils.hpp"
#include "context.hpp"
#include "context_aclgraph.hpp"
#include "event.hpp"
#include "stream.hpp"
#include "capture_adapt.hpp"
#include <mutex>

namespace cce {
namespace runtime {
rtError_t HandleCaptureStreamWaitEvent(Api * const impl, Stream * const stm, Event * const evt, const uint32_t timeout,
    Context * const curCtx, Stream * const curStm, bool &handled)
{
    UNUSED(stm);
    handled = false;
    if (evt->IsCapturing()) {
        handled = true;
        COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID,
            ErrorCode::EE1011, __func__, StreamFlagsToString(curStm->Flags()), "stream flag",
            "Stream " + std::to_string(curStm->Id_()) + " does not support the ACL Graph");
        COND_RETURN_AND_MSG_OUTER(curStm == curCtx->DefaultStream_(), RT_ERROR_STREAM_CAPTURE_IMPLICIT,
            ErrorCode::EE1017, __func__, "stream", "The default stream cannot be used in the ACL Graph");
        COND_RETURN_AND_MSG_OUTER(evt->IsEventWithoutWaitTask(), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__,
            EventFlagsToString(evt->GetEventFlag()), "event flag",
            "Event " + std::to_string(evt->EventId_()) + " does not support the ACL Graph");
        const std::lock_guard<std::mutex> lk(ContextAclgraph::Get(curCtx).GetCaptureLock());
        if (evt->IsCapturing()) {
            const rtError_t retCode = AclgraphCaptureEvent::Wait(impl, curCtx, curStm, evt, timeout);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm), "Capture wait event failed.");
            return RT_ERROR_NONE;
        }
    } else if (curStm->IsCapturing()) {
        if ((!(evt->IsNewMode())) && (evt->GetEventFlag() != RT_EVENT_EXTERNAL)) {
            RT_LOG(RT_LOG_WARNING, "Event created via the API rtEventCreate and rtEventCreateWithFlag are not"
                " supported, except for the RT_EVENT_EXTERNAL type, mode=%d, flag=%" PRIu64 "",
                evt->IsNewMode(), evt->GetEventFlag());
            return RT_ERROR_FEATURE_NOT_SUPPORT;
        }
        if ((evt->IsNewMode()) && (evt->HasRecord())) {
            RT_LOG(RT_LOG_ERROR, "The record corresponding to the event not be captured, mode=%d", evt->IsNewMode());
            return RT_ERROR_STREAM_CAPTURE_ISOLATION;
        }
    }

    return RT_ERROR_NONE;
}

rtError_t HandleCaptureEventRecord(Api * const impl, Event * const evt, Stream * const stm, Context * const curCtx,
    Stream * const curStm, bool &handled)
{
    UNUSED(stm);
    handled = false;
    if (evt->ToBeCaptured(curStm)) {
        handled = true;
        const bool supportFlag = (evt->IsNewMode() || (evt->GetEventFlag() == RT_EVENT_DEFAULT)) &&
            (curStm->GetModelNum() != 0U);
        COND_RETURN_WARN(supportFlag, RT_ERROR_FEATURE_NOT_SUPPORT,
            "Not support current mode bind stm, mode=%d, flag=%" PRIu64 ", isModel=%d.",
            evt->IsNewMode(), evt->GetEventFlag(), (curStm->GetModelNum() != 0U));
        COND_RETURN_AND_MSG_OUTER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
            ErrorCode::EE1010, __func__, "stream");
        COND_RETURN_WARN(!evt->IsNewMode(), RT_ERROR_FEATURE_NOT_SUPPORT,
            "Not support call rtEventCreate or rtEventCreateWithFlag without external flag, mode=%d",
            evt->IsNewMode());
        COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID,
            ErrorCode::EE1011, __func__, StreamFlagsToString(curStm->Flags()), "stream flag",
            "Stream " + std::to_string(curStm->Id_()) + " does not support the ACL Graph");
        COND_RETURN_AND_MSG_OUTER(curStm == curCtx->DefaultStream_(), RT_ERROR_STREAM_CAPTURE_IMPLICIT,
            ErrorCode::EE1017, __func__, "stream", "The default stream cannot be used in the ACL Graph");
        COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_NONE,
            "The event flag %" PRIu64 " is not supported in capture mode.", evt->GetEventFlag());
        const std::lock_guard<std::mutex> lk(ContextAclgraph::Get(curCtx).GetCaptureLock());
        if (evt->ToBeCaptured(curStm)) {
            const rtError_t retCode = AclgraphCaptureEvent::Record(impl, curCtx, evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm), "Capture event record failed.");
            return RT_ERROR_NONE;
        }
    }

    return RT_ERROR_NONE;
}

rtError_t HandleCaptureEventReset(Event * const evt, Stream * const stm, Context * const curCtx,
    Stream * const curStm, bool &handled)
{
    UNUSED(stm);
    handled = false;
    if (evt->IsCapturing()) {
        handled = true;
        COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID,
            ErrorCode::EE1011, __func__, StreamFlagsToString(curStm->Flags()), "stream flag",
            "Stream " + std::to_string(curStm->Id_()) + " does not support the ACL Graph");
        COND_RETURN_AND_MSG_OUTER(curStm == curCtx->DefaultStream_(), RT_ERROR_STREAM_CAPTURE_IMPLICIT,
            ErrorCode::EE1017, __func__, "stream", "The default stream cannot be used in the ACL Graph");
        COND_RETURN_AND_MSG_OUTER(evt->IsEventWithoutWaitTask(), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__,
            EventFlagsToString(evt->GetEventFlag()), "event flag",
            "Event " + std::to_string(evt->EventId_()) + " does not support the ACL Graph");
        const std::lock_guard<std::mutex> lk(ContextAclgraph::Get(curCtx).GetCaptureLock());
        if (evt->IsCapturing()) {
            const rtError_t retCode = AclgraphCaptureEvent::Reset(evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm),
                "Capture event Reset failed, eventId=%u, streamId=%d.", evt->EventId_(), curStm->Id_());
            return RT_ERROR_NONE;
        }
    } else if ((curStm != curCtx->DefaultStream_()) && (evt->ToBeCaptured(curStm))) {
        RT_LOG(RT_LOG_WARNING, "Not support call rtEventCreate or rtEventCreateWithFlag without external flag");
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }

    return RT_ERROR_NONE;
}

rtError_t ApiErrorDecorator::StreamBeginCapture(Stream * const stm, const rtStreamCaptureMode mode)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(((mode >= RT_STREAM_CAPTURE_MODE_MAX) || (mode < RT_STREAM_CAPTURE_MODE_GLOBAL)), 
        RT_ERROR_INVALID_VALUE, mode, "[" + std::to_string(RT_STREAM_CAPTURE_MODE_GLOBAL) + ", " 
        + std::to_string(RT_STREAM_CAPTURE_MODE_MAX) +")");
    COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__,
        StreamFlagsToString(stm->Flags()), "stream flag",
        "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph"); 
    return impl_->StreamBeginCapture(stm, mode);
}

rtError_t ApiErrorDecorator::StreamEndCapture(Stream * const stm, Model ** const captureMdl)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(captureMdl, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__,
        StreamFlagsToString(stm->Flags()), "stream flag",
        "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph");

    return impl_->StreamEndCapture(stm, captureMdl);
}

rtError_t ApiErrorDecorator::StreamGetCaptureInfo(const Stream * const stm, rtStreamCaptureStatus * const status,
                                                  Model ** const captureMdl)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    COND_RETURN_OUT_ERROR_MSG_CALL((status == nullptr) && (captureMdl == nullptr), RT_ERROR_INVALID_VALUE,
        "status and captureMdl cannot both be nullptr.");

    return impl_->StreamGetCaptureInfo(stm, status, captureMdl);
}

rtError_t ApiErrorDecorator::StreamBeginTaskUpdate(Stream * const stm, TaskGroup * handle)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);

    COND_RETURN_AND_MSG_OUTER((stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006,
        __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");
    
    COND_RETURN_OUT_ERROR_MSG_CALL(stm->GetModelNum() != 0, RT_ERROR_STREAM_MODEL ,
        "only support single operator stream.");

    return impl_->StreamBeginTaskUpdate(stm, handle);
}

rtError_t ApiErrorDecorator::StreamEndTaskUpdate(Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);

    COND_RETURN_AND_MSG_OUTER((stm->IsCapturing()), RT_ERROR_STREAM_CAPTURED, ErrorCode::EE1006,
        __func__, "stream " + std::to_string(stm->Id_()) + " during the capture stage");
    
    COND_RETURN_OUT_ERROR_MSG_CALL(stm->GetModelNum() != 0, RT_ERROR_STREAM_MODEL ,
        "only support single operator stream.");

    return impl_->StreamEndTaskUpdate(stm);
}

rtError_t ApiErrorDecorator::ModelGetNodes(const Model * const mdl, uint32_t * const num)
{
    NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(num, RT_ERROR_INVALID_VALUE);

    return impl_->ModelGetNodes(mdl, num);
}

rtError_t ApiErrorDecorator::ModelDebugDotPrint(const Model * const mdl)
{
    NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_INVALID_VALUE);

    return impl_->ModelDebugDotPrint(mdl);
}

rtError_t ApiErrorDecorator::ModelDebugJsonPrint(const Model * const mdl, const char* path, const uint32_t flags)
{
    NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(path, RT_ERROR_INVALID_VALUE);
    return impl_->ModelDebugJsonPrint(mdl, path, flags);
}

rtError_t ApiErrorDecorator::StreamAddToModel(Stream * const stm, Model * const captureMdl)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(captureMdl, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(captureMdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_INVALID_VALUE, 
        ErrorCode::EE1006, __func__, "non aclGraph mode");
    
    COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(stm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__,
        StreamFlagsToString(stm->Flags()), "stream flag",
        "Stream " + std::to_string(stm->Id_()) + " does not support the ACL Graph");

    return impl_->StreamAddToModel(stm, captureMdl);
}

rtError_t ApiErrorDecorator::ThreadExchangeCaptureMode(rtStreamCaptureMode * const mode)
{
    NULL_PTR_RETURN_MSG_OUTER(mode, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM((static_cast<uint32_t>(*mode) >= RT_STREAM_CAPTURE_MODE_MAX), 
        RT_ERROR_INVALID_VALUE, *mode, "less than " + std::to_string(RT_STREAM_CAPTURE_MODE_MAX));

    return impl_->ThreadExchangeCaptureMode(mode);
}

rtError_t ApiErrorDecorator::StreamBeginTaskGrp(Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER((!stm->IsCapturing()), RT_ERROR_STREAM_NOT_CAPTURED, ErrorCode::EE1006,
        __func__, "stream " + std::to_string(stm->Id_()) + " is not in the capture stage");
    return impl_->StreamBeginTaskGrp(stm);
}

rtError_t ApiErrorDecorator::StreamEndTaskGrp(Stream * const stm, TaskGroup ** const handle)
{
    NULL_PTR_RETURN_MSG_OUTER(stm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER((!stm->IsCapturing()), RT_ERROR_STREAM_NOT_CAPTURED, ErrorCode::EE1006,
        __func__, "stream " + std::to_string(stm->Id_()) + " is not in the capture stage");
    return impl_->StreamEndTaskGrp(stm, handle);
}

} // namespace runtime
} // namespace cce
