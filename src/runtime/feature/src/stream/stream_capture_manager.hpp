/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_CAPTURE_MANAGER_HPP__
#define __CCE_RUNTIME_STREAM_CAPTURE_MANAGER_HPP__

#include <memory>
#include <mutex>
#include "base.hpp"
#include "stream_capture_types.hpp"

namespace cce {
namespace runtime {

class Stream;

class StreamCaptureManager {
public:
    StreamCaptureManager() = default;
    ~StreamCaptureManager() = default;

    // Capture stream
    Stream *GetCaptureStream() const { return captureStream_; }
    void SetCaptureStream(Stream *stm) { captureStream_ = stm; }

    // Capture SQE count
    uint32_t GetCaptureSqeNum() const { return captureSqeNum_; }
    void AddCaptureSqeNum(uint32_t num) { captureSqeNum_ += num; }
    void ResetCaptureSqeNum() { captureSqeNum_ = 0U; }

    // Capture status
    rtStreamCaptureStatus GetCaptureStatus() const { return captureStatus_; }
    void SetCaptureStatus(rtStreamCaptureStatus status) { captureStatus_ = status; }
    bool IsCapturing() const {
        return ((captureStatus_ == RT_STREAM_CAPTURE_STATUS_ACTIVE) ||
                (captureStatus_ == RT_STREAM_CAPTURE_STATUS_INVALIDATED));
    }

    // Cache op info switches (mutable — modified by const methods)
    uint32_t GetCacheOpInfoSwitch() const { return cacheOpInfoSwitch_; }
    void SetCacheOpInfoSwitch(uint32_t status) const { cacheOpInfoSwitch_ = status; }
    uint32_t GetCacheOpInfoOriginSwitch() const { return cacheOpInfoOriginSwitch_; }
    void SetCacheOpInfoOriginSwitch(uint32_t status) const { cacheOpInfoOriginSwitch_ = status; }

    // Capture lock
    std::mutex &GetCaptureLock() { return captureLock_; }

    // Orig/last level capture stream flags
    bool IsOrigCaptureStream() const { return isOrigCaptureStream_; }
    void MarkOrigCaptureStream(bool flag) { isOrigCaptureStream_ = flag; }
    bool IsLastLevelCaptureStream() const { return isLastLevelCaptureStream_; }
    void CancelLastLevelCaptureStream() { isLastLevelCaptureStream_ = false; }
    void ResetLastLevelCaptureStream() { isLastLevelCaptureStream_ = true; }

    // Capture mode
    rtStreamCaptureMode GetStreamCaptureMode() const { return streamCaptureMode_; }
    void SetStreamCaptureMode(rtStreamCaptureMode mode) { streamCaptureMode_ = mode; }

    // Task group status
    StreamTaskGroupStatus GetTaskGroupStatus() const { return taskGroupStatus_; }
    void SetTaskGroupStatus(StreamTaskGroupStatus status) { taskGroupStatus_ = status; }
    bool IsTaskGroupUpdate() const { return (taskGroupStatus_ == StreamTaskGroupStatus::UPDATE); }

    // Task group
    std::unique_ptr<TaskGroup> &GetCurrentTaskGroup() { return taskGroup_; }
    void UpdateCurrentTaskGroup(std::unique_ptr<TaskGroup> &taskGroup) { taskGroup_ = std::move(taskGroup); }
    void ResetTaskGroup() { taskGroup_ = nullptr; }

    // Task group mutex
    std::mutex &GetTaskGrpMutex() { return taskGroupMutex_; }

    // Update task group
    TaskGroup *GetUpdateTaskGroup() { return updateTaskGroup_; }
    void SetUpdateTaskGroup(TaskGroup *handle) {
        updateTaskGroup_ = handle;
        updateTaskGroup_->isUpdate = true;
        updateTaskGroup_->updateTaskIndex = 0;
    }
    void UpdateTaskIndex(uint32_t index) const { updateTaskGroup_->updateTaskIndex = index; }
    void ResetUpdateTaskGroup() {
        updateTaskGroup_->isUpdate = false;
        updateTaskGroup_->updateTaskIndex = 0;
        updateTaskGroup_ = nullptr;
    }

    // Begin capture thread ID
    uint32_t GetBeginCaptureThreadId() const { return beginCaptureThreadId_; }
    void SetBeginCaptureThreadId(uint32_t id) { beginCaptureThreadId_ = id; }

private:
    Stream *captureStream_{nullptr};
    uint32_t captureSqeNum_{0U};
    rtStreamCaptureStatus captureStatus_{RT_STREAM_CAPTURE_STATUS_NONE};
    mutable uint32_t cacheOpInfoOriginSwitch_{0U};
    mutable uint32_t cacheOpInfoSwitch_{0U};
    std::mutex captureLock_;
    bool isOrigCaptureStream_{false};
    bool isLastLevelCaptureStream_{true};
    rtStreamCaptureMode streamCaptureMode_{RT_STREAM_CAPTURE_MODE_MAX};
    StreamTaskGroupStatus taskGroupStatus_{StreamTaskGroupStatus::NONE};
    std::unique_ptr<TaskGroup> taskGroup_{nullptr};
    std::mutex taskGroupMutex_;
    TaskGroup *updateTaskGroup_{nullptr};
    uint32_t beginCaptureThreadId_{UINT32_MAX};

    friend class Stream;
};

}  // namespace runtime
}  // namespace cce

#endif // __CCE_RUNTIME_STREAM_CAPTURE_MANAGER_HPP__
