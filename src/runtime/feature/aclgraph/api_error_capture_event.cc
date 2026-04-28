/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_error.hpp"

#include <mutex>

#include "aclgraph_capture_event.h"
#include "capture_adapt.hpp"
#include "capture_model_utils.hpp"
#include "context_aclgraph.hpp"
#include "context.hpp"
#include "event.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
rtError_t ApiErrorDecorator::StreamWaitEvent(Stream * const stm, Event * const evt, const uint32_t timeout)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");
    COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "flag=%" PRIu64 " does not support, not need wait for event.", evt->GetEventFlag());

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Stream * const curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);

    if (evt->IsCapturing()) {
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
            const rtError_t retCode = AclgraphCaptureEventWait(impl_, curCtx, curStm, evt, timeout);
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

    const rtError_t error = impl_->StreamWaitEvent(stm, evt, timeout);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Stream wait event failed.");
    return error;
}

rtError_t ApiErrorDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Stream * const curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);

    if (evt->ToBeCaptured(curStm)) {
        const bool supportFlag = (evt->IsNewMode() || (evt->GetEventFlag() == RT_EVENT_DEFAULT)) &&
            (curStm->GetModelNum() != 0);
        COND_RETURN_WARN(supportFlag, RT_ERROR_FEATURE_NOT_SUPPORT,
            "Not support current mode bind stm, mode=%d, flag=%" PRIu64 ", isModel=%d.",
            evt->IsNewMode(), evt->GetEventFlag(), (curStm->GetModelNum() != 0));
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
            const rtError_t retCode = AclgraphCaptureEventRecord(impl_, curCtx, evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm), "Capture event record failed.");
            return RT_ERROR_NONE;
        }
    }

    const rtError_t error = impl_->EventRecord(evt, stm);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Record event failed.");
    return error;
}

rtError_t ApiErrorDecorator::EventReset(Event * const evt, Stream * const stm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, __func__, "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventReset api");
    COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "flag=%" PRIu64 " does not support, not need reset for event.", evt->GetEventFlag());

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Stream * const curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);

    if (evt->IsCapturing()) {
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
            const rtError_t retCode = AclgraphCaptureEventReset(evt, curStm);
            ERROR_PROC_RETURN_MSG_INNER(retCode, TerminateCapture(evt, curStm),
                "Capture event Reset failed, eventId=%u, streamId=%d.", evt->EventId_(), curStm->Id_());
            return RT_ERROR_NONE;
        }
    } else if ((curStm != curCtx->DefaultStream_()) && (evt->ToBeCaptured(curStm))) {
        RT_LOG(RT_LOG_WARNING, "Not support call rtEventCreate or rtEventCreateWithFlag without external flag");
        return RT_ERROR_FEATURE_NOT_SUPPORT;
    }

    const rtError_t error = impl_->EventReset(evt, stm);
    COND_RETURN_ERROR((error != RT_ERROR_NONE) && (error != RT_ERROR_FEATURE_NOT_SUPPORT),
        error, "Reset event failed.");
    return error;
}
} // namespace runtime
} // namespace cce
