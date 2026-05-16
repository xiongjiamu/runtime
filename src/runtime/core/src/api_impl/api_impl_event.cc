/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under
 * the terms and conditions of CANN Open Software License Agreement Version 2.0
 * (the "License"). Please refer to the License for details. You may not use
 * this file except in compliance with the License. THIS SOFTWARE IS PROVIDED ON
 * AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS
 * FOR A PARTICULAR PURPOSE. See LICENSE in the root of the software repository
 * for the full text of the License.
 */

#include "api_impl_event.hpp"

#include "ipc_event.hpp"
#include "npu_driver.hpp"
#include "runtime.hpp"
#include "runtime/rt_mem_queue.h"

namespace cce {
namespace runtime {

rtError_t ApiImplEvent::IpcOpenEventHandle(rtIpcEventHandle_t* handle, IpcEvent** const event)
{
    // Error checking
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    // Profiling start
    Runtime::Instance()->CallApiBegin(RT_PROF_API_OPEN_EVENT_HANDLE);
    // Core implementation
    Context* const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device* const dev = curCtx->Device_();
    *event = new (std::nothrow) IpcEvent(dev, RT_EVENT_IPC, curCtx);
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *event == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
    RT_LOG(RT_LOG_INFO, "new event success");
    const rtError_t error = (*event)->IpcOpenEventHandle(handle);
    // Error handling
    COND_PROC(error != RT_ERROR_NONE, DELETE_O(*event);
              RT_LOG(RT_LOG_ERROR, "IpcOpenEventHandle failed, retCode=%#x", error));
    // Profiling end
    Runtime::Instance()->CallApiEnd(error);
    return error;
}

rtError_t ApiImplEvent::IpcGetEventHandle(IpcEvent * const evt, rtIpcEventHandle_t *handle)
{
    // Error checking
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(evt, RT_ERROR_INVALID_VALUE);
    COND_RETURN_OUT_ERROR_MSG_CALL(evt->GetEventFlag() != RT_EVENT_IPC, RT_ERROR_INVALID_VALUE,
        "only support RT_EVENT_IPC call rtIpcGetEventHandle, current flag %" PRIu64 ".", evt->GetEventFlag());
    // Profiling start
    Runtime::Instance()->CallApiBegin(RT_PROF_API_GET_EVENT_HANDLE);
    // Core implementation
    const rtError_t error = evt->IpcGetEventHandle(handle);
    // Profiling end
    Runtime::Instance()->CallApiEnd(error);
    return error;
}

} // namespace runtime
} // namespace cce