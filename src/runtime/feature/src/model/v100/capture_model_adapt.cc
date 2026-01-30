/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "capture_model.hpp"
#include "context.hpp"
#include "stream_sqcq_manage.hpp"
#include "task_info.h"
#include "event.hpp"
#include "notify.hpp"
#include "profiler.hpp"
#include "api_impl.hpp"
#include "api.hpp"
#include "capture_adapt.hpp"
#include "thread_local_container.hpp"
#include "stream_task.h"
#include "device_sq_cq_pool.hpp"
#include "sq_addr_memory_pool.hpp"
#include "inner_thread_local.hpp"

namespace cce {
namespace runtime {

rtError_t CaptureModel::BindSqCqAndSendSqe(void)
{
    rtError_t error = SendSqe();
    ERROR_RETURN_MSG_INNER(error, "send sqe failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    (void)UpdateAsyncDmaTask();

    error = BindSqCq();
    ERROR_RETURN_MSG_INNER(error, "bind sq cq failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));

    error = BindStreamToModel();
    ERROR_RETURN_MSG_INNER(error, "bind stream to model failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));
    
    error = ConfigSqTail();
    ERROR_RETURN_MSG_INNER(error, "config sq tail failed, model_id=%u, retCode=%#x.", Id_(), static_cast<uint32_t>(error));
    return error;
}

rtError_t CaptureModel::UpdateAsyncDmaTask(void)
{
    return RT_ERROR_NONE;
}

} // namespace runtime
} // namespace cce
