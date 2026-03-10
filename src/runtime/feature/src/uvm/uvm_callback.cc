/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "uvm_callback.hpp"
#include "base.hpp"
#include "npu_driver.hpp"

namespace cce {
namespace runtime {

void UvmCallback::MemsetAsyncCallback(void *fnData)
{
    NULL_PTR_RETURN_DIRECTLY(fnData);
    auto *params = static_cast<MemsetCallbackStruct*>(fnData);
    RT_LOG(RT_LOG_ERROR, "ptr = %p, destMax=%" PRIu64 ", value=%u, count=%" PRIu64, params->ptr, params->destMax, params->val, params->cnt);
    rtError_t ret = Runtime::Instance()->driverFactory_.GetDriver(NPU_DRIVER)->
        MemSetSync(params->ptr, params->destMax, params->val, params->cnt);
    if (ret != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "MemSetAsync failed when calling MemSetSync, ret is %u.", static_cast<uint32_t>(ret));
    }
    uint8_t *fnData_ = RtPtrToPtr<uint8_t*>(fnData);
    DELETE_A(fnData_);
    return;
}

}
}