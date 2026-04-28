/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "runtime/rt_inner_symbols.h"
#include "symbol/symbol_table.hpp"
#include "runtime.hpp"
#include "context/context.hpp"
#include "api_c.h"

using namespace cce::runtime;

void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
                        size_t size, uint32_t flags, void *reserve)
{
    (void)reserve;
    const rtError_t error = SymbolTable::Instance()->Register(binHandle, hostVar, deviceVarName, size, flags);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Register variable failed, hostVar=%p, deviceVarName=%s, error=%#x",
            hostVar, deviceVarName, static_cast<uint32_t>(error));
    }
}

rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(devPtr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(size, RT_ERROR_INVALID_VALUE);

    Context *const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    NULL_PTR_RETURN_MSG_OUTER(curCtx->Device_(), RT_ERROR_DEVICE_NULL);
    const uint32_t deviceId = static_cast<uint32_t>(curCtx->Device_->Id_());

    rtError_t error = SymbolTable::Instance()->GetDeviceAddress(hostVar, deviceId, devPtr);
    if (error != RT_ERROR_NONE) {
        return GetRtExtErrCodeAndSetGlobalErr(error);
    }

    error = SymbolTable::Instance()->GetSize(hostVar, size);
    if (error != RT_ERROR_NONE) {
        return GetRtExtErrCodeAndSetGlobalErr(error);
    }
    return ACL_RT_SUCCESS;
}