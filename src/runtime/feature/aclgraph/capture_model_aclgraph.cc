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

rtError_t CaptureModel::ResetCaptureEvents(Stream * const stm) const
{
    return ResetCaptureEventsProc(this, stm);
}

rtError_t CaptureModel::AddStreamToCaptureModel(Stream * const stm)
{
    int32_t streamId = stm->Id_();
    auto it = addStreamMap_.find(stm);
    if (it == addStreamMap_.end()) { 
        rtError_t error = Context_()->StreamAddToCaptureModelProc(stm, this);
        if ((error != RT_ERROR_NONE) || (stm->GetCaptureStream() == nullptr)) {
            RT_LOG(RT_LOG_ERROR,
                "add stream to capture model failed, model_id=%u, device_id=%u, add stream_id=%d, retCode=%#x.",
                Id_(), Context_()->Device_()->Id_(), streamId, error);
            TerminateCapture();
            return error;
        }
        SetAddStreamMap(stm, stm->GetCaptureStream());
        RT_LOG(RT_LOG_INFO,
 	        "add stream to capture model, device_id=%u, model_id=%u, "
 	        "add stream_id=%d, stream_status=%d, capture stream_id=%d, retCode=%#x.", Context_()->Device_()->Id_(),
 	        Id_(), streamId, stm->GetCaptureStatus(), stm->GetCaptureStream()->Id_(), error);
    } else {
        RT_LOG(RT_LOG_WARNING,
            "already add stream_id=%d to capture model, device_id=%u, model_id=%u.", streamId, Context_()->Device_()->Id_(), Id_());
    }
    return RT_ERROR_NONE;
}

void* CaptureModel::GetShapeInfo(const int32_t streamId, const uint32_t taskId, size_t &infoSize) const
{
    void *infoPtr = nullptr;
    infoSize = 0;
    const auto &it = shapeInfos_.find(streamId);
    if (it != shapeInfos_.end()) {
        const auto &it2 = it->second.find(taskId);
        if (it2 != it->second.end()) {
            MsprofShapeInfo *shapeInfo = RtPtrToPtr<MsprofShapeInfo *, uint8_t *>(it2->second.get());
            if (shapeInfo != nullptr) {
                uint8_t *headerCursor = shapeInfo->data;
                infoPtr = RtPtrToPtr<void *, uint8_t *>(headerCursor + MS_PROF_SHAPE_HEADER_SIZE);
                infoSize = static_cast<size_t>(shapeInfo->dataLen - MS_PROF_SHAPE_HEADER_SIZE);
            }
        }
    }

    return infoPtr;
}

} // namespace runtime
} // namespace cce
