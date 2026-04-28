/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_CAPTURE_JETTY_HANDLER_HPP__
#define __CCE_RUNTIME_STREAM_CAPTURE_JETTY_HANDLER_HPP__

#include <cstdint>
#include "jetty_pool.h"
#include "jetty_manager.h"
#include "stream_capture_jetty_context.hpp"

namespace cce {
namespace runtime {

class StreamCaptureJettyHandler {
public:
    static rtError_t HandleCaptureBegin(
        Stream *stream,
        TaskInfo *task,
        uint32_t modelId,
        JettyType jettyType);

    static rtError_t HandleCaptureEnd(Stream *stream, uint32_t modelId, JettyType jettyType);

    static rtError_t GetOrCreateCaptureJettyContext(
        Stream *stream,
        JettyType jettyType,
        uint32_t modelId,
        StreamCaptureJettyContext *&context);

    static bool IsUbDmaCopyType(uint32_t copyType);

    static bool IsUbDmaTaskType(tsTaskType_t taskType);

    static JettyType GetJettyTypeFromTask(const TaskInfo *task);

    static JettyType ConvertCopyTypeToJettyType(uint32_t copyType);

    static rtError_t SyncWqeBufferToDevice(
        Stream *stream,
        StreamCaptureJettyContext *context,
        JettyInfo &jettyInfo);

    static rtError_t UpdateUbdmaSqeWithJettyInfo(
        Stream *stream,
        StreamCaptureJettyContext *context,
        JettyInfo &jettyInfo);

    static rtError_t SubmitWqeToHostSq(
        Stream *stream,
        StreamCaptureJettyContext *context);

private:
    static rtError_t ProcessUbDmaTask(
        Stream *stream,
        TaskInfo *task,
        uint32_t modelId,
        JettyType jettyType,
        StreamCaptureJettyContext *context);

    static rtError_t CreateAndAppendWqe(
        Stream *stream,
        TaskInfo *task,
        StreamCaptureJettyContext *context);

    static rtError_t FillNopWqeForPartialBuffer(
        Stream *stream,
        StreamCaptureJettyContext *context);

    static rtError_t GetDriverAndDeviceId(
        Stream *stream,
        Driver *&driver,
        uint32_t &deviceId);
};

}
}

#endif
