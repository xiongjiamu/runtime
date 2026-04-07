/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "api_impl_event.hpp"
#include "npu_driver.hpp"
#include "runtime/rt_mem_queue.h"
#include "runtime.hpp"
#include "ipc_event.hpp"

namespace cce {
namespace runtime {

rtError_t ApiImplEvent::IpcOpenEventHandle(rtIpcEventHandle_t *handle, IpcEvent** const event)
{
    // ApiErrorDecorator
    NULL_PTR_RETURN_MSG_OUTER(event, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(handle, RT_ERROR_INVALID_VALUE);
    // ApiProfileDecorator
    Runtime::Instance()->CallApiBegin(RT_PROF_API_DEVBINARY_REGISTER);
    // ApiImplEvent
    Context * const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device * const dev = curCtx->Device_();
    *event = new (std::nothrow) IpcEvent(dev, RT_EVENT_IPC, curCtx);
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, *event == nullptr, RT_ERROR_EVENT_NEW, "new event failed.");
    RT_LOG(RT_LOG_INFO, "new event success");
    const rtError_t error = (*event)->IpcOpenEventHandle(handle);
    COND_PROC(
        error != RT_ERROR_NONE, DELETE_O(*event);
        RT_LOG(RT_LOG_ERROR, "IpcOpenEventHandle failed, retCode=%#x", error));
    Runtime::Instance()->CallApiEnd(error);
    return error;
}

}  // namespace runtime
}  // namespace cce