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

rtError_t StreamCaptureJettyHandler::GetOrCreateCaptureContext(
    Stream *stream,
    JettyType jettyType,
    uint32_t modelId,
    StreamCaptureJettyContext *&context)
{
    if (stream == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    int32_t streamId = static_cast<int32_t>(stream->Id_());
    context = JettyManager::Instance().GetOrCreateCaptureContext(streamId, jettyType);
    if (context == nullptr) {
        RT_LOG(RT_LOG_ERROR, "GetOrCreateCaptureContext failed, stream_id=%u", streamId);
        return RT_ERROR_MEMORY_ALLOCATION;
    }

    if (context->wqeBuffers.empty()) {
        context->jettyType = jettyType;
        context->isLargeDepth = false;
        context->requiredDepth = JETTY_DEPTH_STANDARD;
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
    if (error != RT_ERROR_NONE) {
        return error;
    }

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
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "AsyncDmaWqeConvert failed, device_id=%u, copySize=%llu, ret=%d",
                deviceId, copySize, error);
            return error;
        }

        if (context->validWqeCount >= context->totalCapacity) {
            error = context->GrowBuffer(driver);
            if (error != RT_ERROR_NONE) {
                RT_LOG(RT_LOG_ERROR, "GrowBuffer failed, stream_id=%u, ret=%d", stream->Id_(), error);
                return error;
            }
        }

        uint32_t wqeIndex = 0;
        error = context->AppendWqe(wqeBuffer, static_cast<int32_t>(output.size), wqeIndex);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "AppendWqe failed, stream_id=%u, ret=%d", stream->Id_(), error);
            return error;
        }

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

    if (context->validWqeCount >= context->totalCapacity) {
        Driver *driver = nullptr;
        uint32_t deviceId = 0;
        rtError_t error = GetDriverAndDeviceId(stream, driver, deviceId);
        if (error != RT_ERROR_NONE) {
            return error;
        }

        context->requiredDepth += JETTY_DEPTH_STANDARD;
        context->isLargeDepth = (context->requiredDepth > JETTY_DEPTH_STANDARD);

        error = context->GrowBuffer(driver);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "GrowBuffer failed in ProcessUbDmaTask, stream_id=%u, ret=%d",
                stream->Id_(), error);
            return error;
        }
    }

    rtError_t error = CreateAndAppendWqe(stream, task, context);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "CreateAndAppendWqe failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
        return error;
    }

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
    rtError_t error = GetOrCreateCaptureContext(stream, jettyType, modelId, context);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "GetOrCreateCaptureContext failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
        return error;
    }

    JettyInfo jettyInfo;
    error = JettyManager::Instance().ReserveJettyForStream(jettyType, jettyInfo);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "ReserveJettyForStream failed, stream_id=%u, type=%d, ret=%d",
            stream->Id_(), static_cast<int32_t>(jettyType), error);
        return error;
    }

    error = ProcessUbDmaTask(stream, task, modelId, jettyType, context);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "ProcessUbDmaTask failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
        (void)JettyManager::Instance().ReleaseJettyForStream(
            static_cast<int32_t>(stream->Id_()), jettyType);
        return error;
    }

    RT_LOG(RT_LOG_INFO, "HandleCaptureBegin success, stream_id=%u, model_id=%u, jettyType=%d, jettyHandle=%lu, "
        "validWqeCount=%u, requiredDepth=%u",
        stream->Id_(), modelId, static_cast<int32_t>(jettyType), jettyInfo.handle,
        context->validWqeCount, context->requiredDepth);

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
    if (error != RT_ERROR_NONE) {
        return error;
    }

    if (context->wqeBuffers.empty()) {
        RT_LOG(RT_LOG_INFO, "No wqeBuffers to fill NOP, stream_id=%u", stream->Id_());
        return RT_ERROR_NONE;
    }

    uint32_t totalCapacity = context->wqeBuffers.size() * StreamCaptureJettyContext::WQE_BUFFER_DEPTH;

    uint8_t nopWqe[StreamCaptureJettyContext::WQE_SIZE] = {0};

    if (context->validWqeCount >= totalCapacity) {
        RT_LOG(RT_LOG_INFO, "All buffers are full, stream_id=%u, validWqeCount=%u, capacity=%u",
            stream->Id_(), context->validWqeCount, totalCapacity);
        return RT_ERROR_NONE;
    }

    uint32_t remainingToFill = totalCapacity - context->validWqeCount;

    RT_LOG(RT_LOG_INFO, "FillNopWqeForPartialBuffer, stream_id=%u, validWqeCount=%u, totalCapacity=%u, remainingToFill=%u",
        stream->Id_(), context->validWqeCount, totalCapacity, remainingToFill);

    uint32_t filledCount = 0;
    while (remainingToFill > 0) {
        if (context->validWqeCount >= context->totalCapacity) {
            error = context->GrowBuffer(driver);
            if (error != RT_ERROR_NONE) {
                RT_LOG(RT_LOG_ERROR, "GrowBuffer failed during NOP fill, stream_id=%u, ret=%d",
                    stream->Id_(), error);
                return error;
            }
        }

        uint32_t wqeIndex = 0;
        error = context->AppendNopWqe(nopWqe, static_cast<int32_t>(sizeof(nopWqe)), 1);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "AppendNopWqe failed, stream_id=%u, ret=%d",
                stream->Id_(), error);
            return error;
        }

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
    StreamCaptureJettyContext *context = JettyManager::Instance().GetCaptureContext(streamId, jettyType);
    if (context == nullptr) {
        RT_LOG(RT_LOG_INFO, "No capture context for stream_id=%u, jettyType=%d", streamId, static_cast<int32_t>(jettyType));
        return RT_ERROR_NONE;
    }

    if (context->validWqeCount == 0) {
        RT_LOG(RT_LOG_INFO, "No WQE to fill NOP, stream_id=%u", streamId);
        return RT_ERROR_NONE;
    }

    rtError_t error = FillNopWqeForPartialBuffer(stream, context);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "FillNopWqeForPartialBuffer failed, stream_id=%u, ret=%d",
            stream->Id_(), error);
        return error;
    }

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

    uint64_t totalSize = static_cast<uint64_t>(context->validWqeCount) * StreamCaptureJettyContext::WQE_SIZE;

    RT_LOG(RT_LOG_INFO, "SyncWqeBufferToDevice called, stream_id=%u, size=%llu, jetty_id=%u, die_id=%u, func_id=%u",
        stream->Id_(), totalSize, jettyInfo.jettyId, jettyInfo.dieId, jettyInfo.functionId);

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
    if (error != RT_ERROR_NONE) {
        return error;
    }

    for (const auto &pos : context->sqePositions) {
        uint32_t sqPos = pos.first;
        uint32_t wqeCount = pos.second;

        RT_LOG(RT_LOG_INFO, "UpdateUbdmaSqeWithJettyInfo, stream_id=%u, sqPos=%u, wqeCount=%u, "
            "jetty_id=%u, die_id=%u, func_id=%u",
            stream->Id_(), sqPos, wqeCount, jettyInfo.jettyId, jettyInfo.dieId, jettyInfo.functionId);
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
    if (error != RT_ERROR_NONE) {
        return error;
    }

    RT_LOG(RT_LOG_INFO, "SubmitWqeToHostSq called, stream_id=%u, wqeCount=%u",
        stream->Id_(), context->validWqeCount);

    return RT_ERROR_NONE;
}

}
}