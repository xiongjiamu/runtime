/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_error_event_common.hpp"

#include <string>

#include "context.hpp"
#include "context_manage.hpp"
#include "context_protect.hpp"
#include "event.hpp"
#include "runtime.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
namespace {
rtError_t CheckMc2EventFlag(const Event * const evt, const char_t * const funcName)
{
    COND_RETURN_AND_MSG_OUTER(
        ((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_MC2)) ||
        (((evt->GetEventFlag() & static_cast<uint32_t>(RT_EVENT_MC2)) != 0U) &&
        ((evt->GetEventFlag() & (~static_cast<uint32_t>(RT_EVENT_MC2))) != 0U))),
        RT_ERROR_INVALID_VALUE, ErrorCode::EE1006, funcName,
        "evt.eventFlag_=" + std::to_string(evt->GetEventFlag()));
    return RT_ERROR_NONE;
}

rtError_t InitEventContext(ApiErrorEventContextGuard &contextGuard, Stream * const stm, Stream *&curStm)
{
    rtError_t ret = contextGuard.Init();
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);

    Context * const curCtx = contextGuard.Get();
    curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);
    return RT_ERROR_NONE;
}
} // namespace

ApiErrorEventContextGuard::~ApiErrorEventContextGuard()
{
    const ContextProtect contextProtect(ctx_);
}

rtError_t ApiErrorEventContextGuard::Init()
{
    if (ctx_ != nullptr) {
        return RT_ERROR_NONE;
    }

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    const bool isValidFlag = ContextManage::CheckContextIsValid(curCtx, true);
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_GE, !isValidFlag, RT_ERROR_CONTEXT_NULL, "ctx is NULL!");
    ctx_ = curCtx;
    return RT_ERROR_NONE;
}

Context *ApiErrorEventContextGuard::Get() const
{
    return ctx_;
}

rtError_t CheckStreamWaitEventCommon(Stream * const stm, Event * const evt, const char_t * const funcName,
    ApiErrorEventContextGuard &contextGuard, Stream *&curStm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    rtError_t ret = CheckMc2EventFlag(evt, funcName);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");
    COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "flag=%" PRIu64 " does not support, not need wait for event.", evt->GetEventFlag());

    ret = InitEventContext(contextGuard, stm, curStm);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    ret = CheckStreamWaitEventModelBind(evt, curStm);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    Context * const curCtx = contextGuard.Get();
    COND_RETURN_AND_MSG_INVALID_CONTEXT(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "stream " + std::to_string(curStm->Id_()));
    return RT_ERROR_NONE;
}

rtError_t CheckEventRecordCommon(Event * const evt, Stream * const stm, const char_t * const funcName,
    ApiErrorEventContextGuard &contextGuard, Stream *&curStm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    rtError_t ret = CheckMc2EventFlag(evt, funcName);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    COND_RETURN_WARN(((evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC)) && (stm != nullptr) &&
        (stm->IsCapturing())), RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in capture stream flag");

    ret = InitEventContext(contextGuard, stm, curStm);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    return RT_ERROR_NONE;
}

rtError_t CheckEventResetCommon(Event * const evt, Stream * const stm, const char_t * const funcName,
    ApiErrorEventContextGuard &contextGuard, Stream *&curStm)
{
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    rtError_t ret = CheckMc2EventFlag(evt, funcName);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    COND_RETURN_WARN(evt->GetEventFlag() == static_cast<uint32_t>(RT_EVENT_IPC),
        RT_ERROR_FEATURE_NOT_SUPPORT, "Not support ipc event in rtEventReset api");
    COND_RETURN_WARN(evt->IsEventWithoutWaitTask(), RT_ERROR_FEATURE_NOT_SUPPORT,
        "flag=%" PRIu64 " does not support, not need reset for event.", evt->GetEventFlag());

    ret = InitEventContext(contextGuard, stm, curStm);
    COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    return RT_ERROR_NONE;
}
} // namespace runtime
} // namespace cce
