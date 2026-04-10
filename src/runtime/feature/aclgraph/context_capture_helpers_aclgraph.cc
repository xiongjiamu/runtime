/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "context.hpp"
#include <cinttypes>
#include <queue>
#include <thread>
#include "securec.h"
#include "memcpy_c.hpp"
#include "runtime.hpp"
#include "coprocessor_stream.hpp"
#include "event.hpp"
#include "notify.hpp"
#include "count_notify.hpp"
#include "device.hpp"
#include "program.hpp"
#include "module.hpp"
#include "uma_arg_loader.hpp"
#include "npu_driver.hpp"
#include "onlineprof.hpp"
#include "task.hpp"
#include "osal.hpp"
#include "error_message_manage.hpp"
#include "profiler.hpp"
#include "thread_local_container.hpp"
#include "inner_thread_local.hpp"
#include "dvpp_grp.hpp"
#include "task_info.hpp"
#include "task_submit.hpp"
#include "task_to_sqe.hpp"
#include "stream_state_callback_manager.hpp"
#if (!defined(CFG_VECTOR_CAST))
#include <algorithm>
#endif
#include "heterogenous.h"
#include "notify_record_task.h"
#include "capture_model.hpp"
#include "capture_model_utils.hpp"
#include "stars_common_task.h"
#include "random_num_task.h"
#include "memory_task.h"
#include "stream_factory.hpp"
#include "stub_task.hpp"
#include "capture_adapt.hpp"
#include "para_convertor.hpp"
#include "binary_loader.hpp"
#include "buffer_allocator.hpp"
#include "ctrl_sq.hpp"
#include "raw_device.hpp"

namespace cce {
namespace runtime {

rtError_t Context::UpdateEndGraphTask(Stream * const origCaptureStream, Stream * const exeStream, Notify *ntf) const
{
    uint16_t taskId = origCaptureStream->GetLastTaskId();
    TaskInfo *rtNotifyRecord = origCaptureStream->Device_()->GetTaskFactory()->GetTask(origCaptureStream->Id_(), taskId);
    COND_RETURN_ERROR(rtNotifyRecord == nullptr, RT_ERROR_STREAM_CAPTURED, "EndGraph task is NULL");

    COND_RETURN_ERROR(rtNotifyRecord->type != TS_TASK_TYPE_NOTIFY_RECORD, RT_ERROR_STREAM_INVALID,
        "EndGraph task type=%u", rtNotifyRecord->type);
    rtNotifyRecord->u.notifyrecordTask.notifyId = ntf->GetNotifyId();
    uint8_t sqeMem[RT_STARS_SQE_LEN] = {0};
    ConstructStarsSqeForNotifyRecordTask(rtNotifyRecord, sqeMem);

    void *targetAddrOfUpdatedSqe = RtValueToPtr<void *>(origCaptureStream->GetSqBaseAddr() +
        (rtNotifyRecord->pos * sizeof(rtStarsSqe_t)));
    uint64_t realSize = 0U;
    auto error = MemcopyAsync(
        targetAddrOfUpdatedSqe, sizeof(rtStarsSqe_t), sqeMem, sizeof(sqeMem), RT_MEMCPY_HOST_TO_DEVICE_EX, exeStream,
        &realSize);
    COND_RETURN_ERROR(error != RT_ERROR_NONE, error, "update task fail error=0x%x", error);
    RT_LOG(RT_LOG_WARNING, "exec stream_id=%d target stream_id=%u pos=%u",
        exeStream->Id_(), origCaptureStream->Id_(), rtNotifyRecord->pos);
    return error;
}

rtError_t Context::AllocCascadeCaptureStream(const Stream * const stm, Model *const captureModel, Stream **newCaptureStream)
{
    Stream *newCaptureStreamTmp = nullptr;

    if (captureModel == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Capture model is null, device_id=%u, original stream_id=%d.",
            device_->Id_(), stm->Id_());
        return RT_ERROR_MODEL_NULL;
    }

    CaptureModel *captureModelTmp = dynamic_cast<CaptureModel *>(captureModel);
    const uint32_t flag = GetCaptureStreamFlag();
    /* create capture stream */
    rtError_t error = StreamCreate(0U, flag, &newCaptureStreamTmp, nullptr, captureModelTmp->IsSoftwareSqEnable());
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Capture stream create failed, device_id=%u, original stream_id=%d, retCode=%#x.",
            device_->Id_(), stm->Id_(), error);
        return error;
    }

    if (captureModelTmp->IsSoftwareSqEnable()) {
        /* add stream to model */
        error = ModelAddStream(captureModel, newCaptureStreamTmp, RT_INVALID_FLAG);
    } else {
        /* bind stream to model */
        error = ModelBindStream(captureModel, newCaptureStreamTmp, RT_INVALID_FLAG);
    }

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Bind capture stream failed, device_id=%u, model_id=%u, stream_id=%d, "
            "original stream_id=%d, retCode=%#x.",
            device_->Id_(), captureModel->Id_(), newCaptureStreamTmp->Id_(), stm->Id_(), error);
        StreamDestroy(newCaptureStreamTmp);
        return error;
    }

    *newCaptureStream = newCaptureStreamTmp;

    return RT_ERROR_NONE;
}

void Context::FreeCascadeCaptureStream(Stream * const cascadeCaptureStm)
{
    if (cascadeCaptureStm == nullptr) {
        RT_LOG(RT_LOG_ERROR, "cascade capture stream is null.");
        return;
    }

    if (cascadeCaptureStm->Model_() != nullptr) {
        CaptureModel *captureModelTmp = dynamic_cast<CaptureModel *>(cascadeCaptureStm->Model_());
        if (captureModelTmp->IsSoftwareSqEnable()) {
            /* steam is add to model, only need del from model */
            (void)ModelDelStream(cascadeCaptureStm->Model_(), cascadeCaptureStm);
        } else {
            /* steam is bind to model, only need unbind from model */
            (void)ModelUnbindStream(cascadeCaptureStm->Model_(), cascadeCaptureStm);
        }
    }

    (void)StreamDestroy(cascadeCaptureStm, true);

    return;
}

rtError_t Context::StreamAddToCaptureModelProc(Stream * const stm, Model * const captureMdl, const bool isOriginal)
{
    Stream *captureStream = nullptr;
    const int32_t streamId = stm->Id_();
    if (captureMdl == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Capture model is null, device_id=%u, original stream_id=%d.", device_->Id_(), streamId);
        return RT_ERROR_MODEL_NULL;
    }

    if (captureMdl->GetModelType() != RT_MODEL_CAPTURE_MODEL) {
        RT_LOG(RT_LOG_ERROR, "model type not match, device_id=%u, original stream_id=%d, model_id=%u.",
            device_->Id_(), streamId, captureMdl->Id_());
        return RT_ERROR_INVALID_VALUE;
    }

    CaptureModel *captureModelTmp = dynamic_cast<CaptureModel *>(captureMdl);
    if (captureModelTmp->IsCaptureFinish() || captureModelTmp->IsCaptureInvalid()) {
        RT_LOG(RT_LOG_ERROR, "model capture status mismatch, device_id=%u, original stream_id=%d, model_id=%u.",
            device_->Id_(), streamId, captureMdl->Id_());
        return RT_ERROR_MODEL_CAPTURE_STATUS;
    }

    const uint32_t flag = GetCaptureStreamFlag();
    /* create capture stream */
    rtError_t error = StreamCreate(0U, flag, &captureStream, nullptr, captureModelTmp->IsSoftwareSqEnable());
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Capture stream create failed, device_id=%u, original stream_id=%d, retCode=%#x.",
            device_->Id_(), streamId, error);
        return error;
    }

    if (captureModelTmp->IsSoftwareSqEnable()) {
        /* add stream to model */
        error = ModelAddStream(captureMdl, captureStream, RT_HEAD_STREAM);
    } else {
        /* bind stream to model */
        error = ModelBindStream(captureMdl, captureStream, RT_HEAD_STREAM);
    }

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Bind capture stream failed, device_id=%u, model_id=%u, stream_id=%d, "
            "original stream_id=%d, retCode=%#x.",
            device_->Id_(), captureMdl->Id_(), captureStream->Id_(), streamId, error);
        (void)StreamDestroy(captureStream);
        return error;
    }

    /* stm begin capture */
    const rtStreamCaptureStatus status = stm->GetCaptureStatus();
    /* check capture status again */
    if (status != RT_STREAM_CAPTURE_STATUS_NONE) {
        RT_LOG(RT_LOG_ERROR, "stream is already in capture status, device_id=%u, stream_id=%d, status=%s.",
            device_->Id_(), streamId, ((status == RT_STREAM_CAPTURE_STATUS_ACTIVE) ? "active" : "invalidated"));

        if (captureModelTmp->IsSoftwareSqEnable()) {
            /* steam is add to model, only need destroy model */
            (void)ModelDelStream(captureMdl, captureStream);
        } else {
            /* steam is bind to model, only need destroy model */
            (void)ModelUnbindStream(captureMdl, captureStream);
        }
        (void)StreamDestroy(captureStream);
        return RT_ERROR_STREAM_CAPTURED;
    }

    captureStream->MarkOrigCaptureStream(isOriginal);
    stm->EnterCapture(captureStream);
    return RT_ERROR_NONE;
}

bool Context::IsCaptureModeSupport(void) const
{
    const rtStreamCaptureMode contextCaptureMode = GetContextCaptureMode();
    /* no capture scene, support */
    if (contextCaptureMode == RT_STREAM_CAPTURE_MODE_MAX) {
        return true;
    }

    const rtStreamCaptureMode threadCaptureMode = InnerThreadLocalContainer::GetThreadCaptureMode();
    const rtStreamCaptureMode exchangeCaptureMode = InnerThreadLocalContainer::GetThreadExchangeCaptureMode();
    if (exchangeCaptureMode == RT_STREAM_CAPTURE_MODE_RELAXED) {
        return true;
    }

    if (exchangeCaptureMode == RT_STREAM_CAPTURE_MODE_GLOBAL) {
        if ((contextCaptureMode == RT_STREAM_CAPTURE_MODE_GLOBAL) ||
            (threadCaptureMode == RT_STREAM_CAPTURE_MODE_THREAD_LOCAL)) {
            return false;
        }
    }

    if (exchangeCaptureMode == RT_STREAM_CAPTURE_MODE_THREAD_LOCAL) {
        if ((threadCaptureMode == RT_STREAM_CAPTURE_MODE_GLOBAL) ||
            (threadCaptureMode == RT_STREAM_CAPTURE_MODE_THREAD_LOCAL)) {
            return false;
        }
    }

    return true;
}


} // namespace runtime
} // namespace cce
