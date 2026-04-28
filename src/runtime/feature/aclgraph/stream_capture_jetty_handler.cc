/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "stream_capture_jetty_handler.hpp"
#include "stream.hpp"
#include "driver.hpp"
#include "npu_driver.hpp"
#include "task_info.h"
#include "task_base.hpp"
#include "error_code.h"
#include "securec.h"
#include "runtime.hpp"
#include "error_message_manage.hpp"
#include "stars_david.hpp"
#include "task.hpp"
#include <algorithm>

namespace cce {
namespace runtime {

constexpr uint32_t WQE_MAX_COPY_SIZE = 256U * 1024U * 1024U;

bool StreamCaptureJettyHandler::IsUbDmaCopyType(uint32_t copyType)
{
    if ((Runtime::Instance()->GetConnectUbFlag()) && ((copyType == RT_MEMCPY_DIR_H2D)
        || (copyType == RT_MEMCPY_DIR_D2H) || (copyType == RT_MEMCPY_DIR_D2D_UB))) {
        return true;
    }
    return false;
}

bool StreamCaptureJettyHandler::IsUbDmaTaskType(tsTaskType_t taskType)
{
    if (!Runtime::Instance()->GetConnectUbFlag()) {
        return false;
    }
    return (taskType == TS_TASK_TYPE_MEMCPY);
}

JettyType StreamCaptureJettyHandler::GetJettyTypeFromTask(const TaskInfo *task)
{
    if (task == nullptr) {
        return JettyType::JETTY_TYPE_MAX;
    }

    const MemcpyAsyncTaskInfo *memcpyInfo = &(task->u.memcpyAsyncTaskInfo);
    uint32_t copyType = memcpyInfo->copyType;

    return ConvertCopyTypeToJettyType(copyType);
}

JettyType StreamCaptureJettyHandler::ConvertCopyTypeToJettyType(uint32_t copyType)
{
    if (copyType == RT_MEMCPY_DIR_H2D || copyType == RT_MEMCPY_DIR_D2H) {
        return JettyType::JETTY_TYPE_H2D;
    }
    return JettyType::JETTY_TYPE_D2D;
}

rtError_t StreamCaptureJettyHandler::GetDriverAndDeviceId(Stream *stream, Driver *&driver, uint32_t &deviceId)
{
    if (stream == nullptr || stream->Device_() == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Stream or device is null");
        return RT_ERROR_INVALID_VALUE;
    }

    driver = stream->Device_()->Driver_();
    deviceId = stream->Device_()->Id_();

    if (driver == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Driver is null, device_id=%u", deviceId);
        return RT_ERROR_INVALID_VALUE;
    }

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::GetOrCreateCaptureJettyContext(
    Stream *stream,
    JettyType jettyType,
    uint32_t modelId,
    StreamCaptureJettyContext *&context)
{
    if (stream == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    int32_t streamId = static_cast<int32_t>(stream->Id_());
    context = JettyManager::Instance().GetOrCreateCaptureJettyContext(streamId, jettyType);
    if (context == nullptr) {
        RT_LOG(RT_LOG_ERROR, "GetOrCreateCaptureJettyContext failed, stream_id=%u", streamId);
        return RT_ERROR_MEMORY_ALLOCATION;
    }

    if (context->wqeBuffers.empty()) {
        context->jettyType = jettyType;
        context->isLargeDepth = false;
    }

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::CreateAndAppendWqe(
    Stream *stream,
    TaskInfo *task,
    StreamCaptureJettyContext *context)
{
    Driver *driver = nullptr;
    uint32_t deviceId = 0;
    rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    MemcpyAsyncTaskInfo *memcpyInfo = &(task->u.memcpyAsyncTaskInfo);
    void *src = memcpyInfo->src;
    void *dst = memcpyInfo->destPtr;
    uint64_t size = memcpyInfo->size;

    uint64_t remainingSize = size;
    uint64_t currentOffset = 0;
    uint32_t totalWqeCount = 0;

    while (remainingSize > 0) {
        uint64_t copySize = std::min(remainingSize, static_cast<uint64_t>(WQE_MAX_COPY_SIZE));

        AsyncWqeInputPara input = {};
        input.dst = reinterpret_cast<uint64_t*>(dst) + (currentOffset / sizeof(uint64_t));
        input.src = reinterpret_cast<uint64_t*>(src) + (currentOffset / sizeof(uint64_t));
        input.len = &copySize;
        input.count = 1;
        input.fixedSize = 0;

        uint8_t wqeBuffer[StreamCaptureJettyContext::WQE_SIZE] = {0};
        AsyncWqeOutputPara output = {};
        output.wqe = wqeBuffer;

        error = driver->AsyncDmaWqeConvert(deviceId, &input, &output);
        ERROR_RETURN_MSG_INNER(error, "AsyncDmaWqeConvert failed, device_id=%u, copySize=%llu, ret=%d",
            deviceId, copySize, error);

        if (context->validWqeCount >= context->capacity) {
            error = context->GrowBuffer(driver);
            ERROR_RETURN_MSG_INNER(error, "GrowBuffer failed, stream_id=%u, ret=%d", stream->Id_(), error);
        }

        uint32_t wqeIndex = 0;
        error = context->AppendWqe(wqeBuffer, static_cast<int32_t>(output.size), wqeIndex);
        ERROR_RETURN_MSG_INNER(error, "AppendWqe failed, stream_id=%u, ret=%d", stream->Id_(), error);
        totalWqeCount++;
        currentOffset += copySize;
        remainingSize -= copySize;
    }
    // 记录 taskId 和 totalWqeCount，用于后续刷新 dieId/funcId/jettyId/pi
    context->sqePositions.push_back(std::pair<uint32_t, uint32_t>(task->id, totalWqeCount));

    RT_LOG(RT_LOG_INFO, "CreateAndAppendWqe success, stream_id=%u, task_id=%u, size=%llu, wqeCount=%u",
        stream->Id_(), task->id, size, totalWqeCount);

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::ProcessUbDmaTask(
    Stream *stream,
    TaskInfo *task,
    uint32_t modelId,
    JettyType jettyType,
    StreamCaptureJettyContext *context)
{
    if (stream == nullptr || task == nullptr || context == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    if (context->validWqeCount >= context->capacity) {
        Driver *driver = nullptr;
        uint32_t deviceId = 0;
        rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
        COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

        error = context->GrowBuffer(driver);
        ERROR_RETURN_MSG_INNER(error,"GrowBuffer failed in ProcessUbDmaTask, stream_id=%u, ret=%d",
            stream->Id_(), error);
        context->isLargeDepth = (context->capacity > JETTY_DEPTH_STANDARD);
    }

    rtError_t error = CreateAndAppendWqe(stream, task, context);
    ERROR_RETURN_MSG_INNER(error,"CreateAndAppendWqe failed, stream_id=%u, ret=%d",
        stream->Id_(), error);

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::HandleCaptureBegin(
    Stream *stream,
    TaskInfo *task,
    uint32_t modelId,
    JettyType jettyType)
{
    if (stream == nullptr || task == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    MemcpyAsyncTaskInfo *memcpyInfo = &(task->u.memcpyAsyncTaskInfo);
    uint32_t copyType = memcpyInfo->copyType;

    if (!IsUbDmaCopyType(copyType)) {
        return RT_ERROR_NONE;
    }

    StreamCaptureJettyContext *context = nullptr;
    // when jettyContext create, reserve jetty
    rtError_t error = GetOrCreateCaptureJettyContext(stream, jettyType, modelId, context);
    ERROR_RETURN_MSG_INNER(error, "GetOrCreateCaptureJettyContext failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
    error = ProcessUbDmaTask(stream, task, modelId, jettyType, context);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "ProcessUbDmaTask failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
        (void)JettyManager::Instance().ReleaseJettyForStream(
            static_cast<int32_t>(stream->Id_()), jettyType);
        return error;
    }

    RT_LOG(RT_LOG_INFO, "HandleCaptureBegin success, stream_id=%u, model_id=%u, jettyType=%d, validWqeCount=%u, capacity=%u",
        stream->Id_(), modelId, static_cast<int32_t>(jettyType), context->validWqeCount, context->capacity);

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::FillNopWqeForPartialBuffer(
    Stream *stream,
    StreamCaptureJettyContext *context)
{
    if (stream == nullptr || context == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    if (context->validWqeCount == 0) {
        return RT_ERROR_NONE;
    }

    Driver *driver = nullptr;
    uint32_t deviceId = 0;
    rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    if (context->wqeBuffers.empty()) {
        RT_LOG(RT_LOG_INFO, "No wqeBuffers to fill NOP, stream_id=%u", stream->Id_());
        return RT_ERROR_NONE;
    }

    uint32_t capacity = context->wqeBuffers.size() * StreamCaptureJettyContext::WQE_BUFFER_DEPTH;

    uint8_t nopWqe[StreamCaptureJettyContext::WQE_SIZE] = {0};

    if (context->validWqeCount >= capacity) {
        RT_LOG(RT_LOG_INFO, "All buffers are full, stream_id=%u, validWqeCount=%u, capacity=%u",
            stream->Id_(), context->validWqeCount, capacity);
        return RT_ERROR_NONE;
    }

    uint32_t remainingToFill = capacity - context->validWqeCount;

    RT_LOG(RT_LOG_INFO, "FillNopWqeForPartialBuffer, stream_id=%u, validWqeCount=%u, capacity=%u, remainingToFill=%u",
        stream->Id_(), context->validWqeCount, capacity, remainingToFill);

    uint32_t filledCount = 0;
    while (remainingToFill > 0) {
        if (context->validWqeCount >= context->capacity) {
            error = context->GrowBuffer(driver);
            ERROR_RETURN_MSG_INNER(error, "GrowBuffer failed during NOP fill, stream_id=%u, ret=%d",
                stream->Id_(), error);
        }

        uint32_t wqeIndex = 0;
        error = context->AppendNopWqe(nopWqe, static_cast<int32_t>(sizeof(nopWqe)), 1);
        ERROR_RETURN_MSG_INNER(error, "AppendNopWqe failed, stream_id=%u, ret=%d",
            stream->Id_(), error);

        filledCount++;
        remainingToFill--;
    }

    RT_LOG(RT_LOG_INFO, "FillNopWqeForPartialBuffer success, stream_id=%u, filledCount=%u, finalValidWqeCount=%u",
        stream->Id_(), filledCount, context->validWqeCount);

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::HandleCaptureEnd(Stream *stream, uint32_t modelId, JettyType jettyType)
{
    if (stream == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    int32_t streamId = static_cast<int32_t>(stream->Id_());
    StreamCaptureJettyContext *context = JettyManager::Instance().GetCaptureJettyContext(streamId, jettyType);
    if (context == nullptr) {
        RT_LOG(RT_LOG_INFO, "No capture context for stream_id=%u, jettyType=%d", streamId, static_cast<int32_t>(jettyType));
        return RT_ERROR_NONE;
    }

    if (context->validWqeCount == 0) {
        RT_LOG(RT_LOG_INFO, "No WQE to fill NOP, stream_id=%u", streamId);
        return RT_ERROR_NONE;
    }

    rtError_t error = FillNopWqeForPartialBuffer(stream, context);
    ERROR_RETURN_MSG_INNER(error, "FillNopWqeForPartialBuffer failed, stream_id=%u, ret=%d",
        stream->Id_(), error);

    RT_LOG(RT_LOG_INFO, "HandleCaptureEnd success, stream_id=%u, model_id=%u, totalValidWqeCount=%u",
        streamId, modelId, context->validWqeCount);

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::SyncWqeBufferToDevice(
    Stream *stream,
    StreamCaptureJettyContext *context,
    JettyInfo &jettyInfo)
{
    if (stream == nullptr || context == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }
    if (context->wqeBuffers.empty() || context->validWqeCount == 0) {
        RT_LOG(RT_LOG_INFO, "No WQE buffer to sync, stream_id=%u", stream->Id_());
        return RT_ERROR_NONE;
    }

    Driver *driver = nullptr;
    uint32_t deviceId = 0;
    rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    AsyncWqeFillInfo fillInfo = {};
    fillInfo.jetty_handle.handle = jettyInfo.handle;

    uint32_t totalSynced = 0;
    uint64_t offset = 0;

    for (size_t i = 0; i < context->wqeBuffers.size() && totalSynced < context->validWqeCount; ++i) {
        if (context->wqeBuffers[i] == nullptr) {
            continue;
        }
        uint32_t wqeCount = StreamCaptureJettyContext::WQE_BUFFER_DEPTH;
        if (totalSynced + wqeCount > context->validWqeCount) {
            wqeCount = context->validWqeCount - totalSynced;
        }
        uint64_t size = static_cast<uint64_t>(wqeCount) * StreamCaptureJettyContext::WQE_SIZE;

        fillInfo.offset = offset;
        fillInfo.src_wqe = context->wqeBuffers[i].get();
        fillInfo.size = size;

        error = driver->AsyncDmaWqeFill(deviceId, &fillInfo);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "AsyncDmaWqeFill failed, stream_id=%u, bufIdx=%zu, ret=%d",
                   stream->Id_(), i, error);
            return error;
        }
        totalSynced += wqeCount;
        offset += size;
    }

    RT_LOG(RT_LOG_INFO, "SyncWqeBufferToDevice success, stream_id=%u, totalSynced=%u",
           stream->Id_(), totalSynced);
    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::UpdateUbdmaSqeWithJettyInfo(
    Stream *stream,
    StreamCaptureJettyContext *context,
    JettyInfo &jettyInfo)
{
    if (stream == nullptr || context == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    if (context->sqePositions.empty()) {
        RT_LOG(RT_LOG_INFO, "No SQE positions to update, stream_id=%u", stream->Id_());
        return RT_ERROR_NONE;
    }

    Driver *driver = nullptr;
    uint32_t deviceId = 0;
    rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);
    for (const auto &pos : context->sqePositions) {
        uint32_t taskId = pos.first;
        uint32_t wqeCount = pos.second;
        TaskInfo *taskInfo = stream->Device_()->GetTaskFactory()->GetTask(stream->Id_(), taskId);
        if (taskInfo == nullptr) {
            continue;
        }
        MemcpyAsyncTaskInfo *memcpyAsyncTaskInfo = &(taskInfo->u.memcpyAsyncTaskInfo);
        memcpyAsyncTaskInfo->ubDma.jettyId = jettyInfo.jettyId;
        memcpyAsyncTaskInfo->ubDma.dieId = jettyInfo.dieId;
        memcpyAsyncTaskInfo->ubDma.functionId = jettyInfo.functionId;
        memcpyAsyncTaskInfo->ubDma.wqeLen = wqeCount;
        rtDavidSqe_t davidSqe[SQE_NUM_PER_DAVID_TASK_MAX];
        rtDavidSqe_t *sqeAddr = davidSqe;
        const uint64_t sqBaseAddr = stream->GetSqBaseAddr();
        if (sqBaseAddr != 0U) {
            sqeAddr = RtValueToPtr<rtDavidSqe_t *>(sqBaseAddr + (taskInfo->pos << SHIFT_SIX_SIZE));
        }
        ConstructDavidAsyncUbDbSqe(taskInfo, sqeAddr);
        RT_LOG(RT_LOG_INFO, "UpdateUbdmaSqeWithJettyInfo, stream_id=%u, task_id=%u, wqeCount=%u, "
            "jetty_id=%u, die_id=%u, func_id=%u",
            stream->Id_(), taskId, wqeCount, jettyInfo.jettyId, jettyInfo.dieId, jettyInfo.functionId);
    }

    RT_LOG(RT_LOG_INFO, "UpdateUbdmaSqeWithJettyInfo success, stream_id=%u, posCount=%u",
        stream->Id_(), context->sqePositions.size());

    return RT_ERROR_NONE;
}

rtError_t StreamCaptureJettyHandler::SubmitWqeToHostSq(
    Stream *stream,
    StreamCaptureJettyContext *context)
{
    if (stream == nullptr || context == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    if (context->wqeBuffers.empty() || context->validWqeCount == 0) {
        RT_LOG(RT_LOG_INFO, "No WQE to submit, stream_id=%u", stream->Id_());
        return RT_ERROR_NONE;
    }

    Driver *driver = nullptr;
    uint32_t deviceId = 0;
    rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    RT_LOG(RT_LOG_INFO, "SubmitWqeToHostSq called, stream_id=%u, wqeCount=%u",
        stream->Id_(), context->validWqeCount);

    return RT_ERROR_NONE;
}

}
}