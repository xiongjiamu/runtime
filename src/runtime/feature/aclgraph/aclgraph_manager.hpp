/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_ACLGRAPH_MANAGER_HPP
#define CCE_RUNTIME_ACLGRAPH_MANAGER_HPP

#include <mutex>

#include "context.hpp"

namespace cce {
namespace runtime {

class AclgraphManager {
public:
    explicit AclgraphManager(Context * const context) : context_(context) {}
    AclgraphManager(const AclgraphManager &) = delete;
    AclgraphManager &operator=(const AclgraphManager &) = delete;

    static AclgraphManager &Get(Context *context);
    static void Erase(Context *context);
    static rtError_t CheckRuntimeOperation(Context *ctx, const char *funcName);

    std::mutex &GetCaptureLock() const;
    rtStreamCaptureMode GetContextCaptureMode(void) const;
    void SetContextCaptureMode(rtStreamCaptureMode mode);
    uint32_t GetCaptureModeRefNum(rtStreamCaptureMode mode) const;
    void CaptureModeRefNumInc(rtStreamCaptureMode mode);
    void CaptureModeRefNumDec(rtStreamCaptureMode mode);
    bool IsCaptureModeSupport(void) const;
    rtError_t StreamBeginCapture(Stream * const stm, const rtStreamCaptureMode mode);
    rtError_t StreamEndCapture(Stream * const stm, Model ** const captureMdl);
    rtError_t StreamGetCaptureInfo(const Stream * const stm, rtStreamCaptureStatus * const status,
        Model ** const captureMdl) const;
    rtError_t ThreadExchangeCaptureMode(rtStreamCaptureMode * const mode) const;
    void CaptureModeEnter(Stream * const stm, rtStreamCaptureMode mode);
    void CaptureModeExit(Stream * const stm);
    rtError_t UpdateEndGraphTask(Stream * const origCaptureStream, Stream * const exeStream, Notify *ntf) const;
    rtError_t AllocCascadeCaptureStream(const Stream * const stm, Model * const captureModel,
        Stream **newCaptureStream) const;
    rtError_t StreamAddToCaptureModelProc(Stream * const stm, Model * const captureMdl,
        const bool isOriginal = false) const;
    rtError_t CheckCaptureModelValidity(Model * const captureMdl) const;
    rtError_t CreateNotify(Notify **notify, uint32_t flag) const;
    rtError_t AddNotifyToAddedCaptureStream(Stream * const oriSingleStm, CaptureModel * const captureMdl) const;
    rtError_t SetNotifyForExeModel(CaptureModel * const captureMdl) const;
    rtError_t ModelGetNodes(const Model * const mdl, uint32_t * const num) const;
    rtError_t ModelDebugDotPrint(const Model * const mdl) const;
    rtError_t ModelDebugJsonPrint(const Model * const mdl, const char *path, const uint32_t flags) const;
    rtError_t StreamAddToModel(Stream * const stm, Model * const captureMdl) const;
    rtError_t StreamBeginTaskGrp(Stream * const stm) const;
    rtError_t StreamEndTaskGrp(Stream * const stm, TaskGroup ** const handle) const;
    rtError_t StreamBeginTaskUpdate(Stream * const stm, TaskGroup *handle) const;
    rtError_t StreamEndTaskUpdate(Stream * const stm) const;

private:
    struct ContextMap;
    static ContextMap &Map();

    rtError_t PrepareCaptureModelAndStream(Stream * const stm, Model * const captureMdl,
        CaptureModel **captureModel, Stream **captureStream) const;
    rtError_t CheckStreamEndCapture(Stream * const stm, const rtStreamCaptureStatus status,
        Stream *&captureStream, Model *&captureModel);

    Context *context_;
    mutable std::mutex captureLock_;
    rtStreamCaptureMode captureMode_{RT_STREAM_CAPTURE_MODE_MAX};
    uint32_t captureModeRefNum_[RT_STREAM_CAPTURE_MODE_MAX] = {0U};
};

inline AclgraphManager &GetAclgraphManager(Context * const context)
{
    return AclgraphManager::Get(context);
}

} // namespace runtime
} // namespace cce

#endif  // CCE_RUNTIME_ACLGRAPH_MANAGER_HPP
