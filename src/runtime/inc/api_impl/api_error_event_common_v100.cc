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

#include "event.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
rtError_t CheckStreamWaitEventModelBind(const Event * const evt, const Stream * const stm)
{
    const bool supFlag = ((evt->IsNewMode()) || ((!evt->IsNotify()) && (evt->GetEventFlag() == RT_EVENT_DEFAULT))) &&
        (stm->GetModelNum() != 0U);
    COND_RETURN_WARN(supFlag, RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support current mode bind stream, mode=%d, flag=%" PRIu64 ", isNotify=%d, isModel=%d, stream_id=%d.",
        evt->IsNewMode(), evt->GetEventFlag(), evt->IsNotify(), (stm->GetModelNum() != 0U), stm->Id_());
    return RT_ERROR_NONE;
}
} // namespace runtime
} // namespace cce
