/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_DFX_HELPER_HPP__
#define __CCE_RUNTIME_STREAM_DFX_HELPER_HPP__

#include <mutex>
#include <string>
#include <unordered_map>
#include "base.hpp"

namespace cce {
namespace runtime {

class Device;

class StreamDfxHelper {
public:
    StreamDfxHelper();
    ~StreamDfxHelper() = default;

    // Online profiling addresses
    void *GetOnProfDeviceAddr() const { return onProfDeviceAddr_; }
    void SetOnProfDeviceAddr(void *addr) { onProfDeviceAddr_ = addr; }
    void *GetOnProfHostRtAddr() const { return onProfHostRtAddr_; }
    void SetOnProfHostRtAddr(void *addr) { onProfHostRtAddr_ = addr; }
    void *GetOnProfHostTsAddr() const { return onProfHostTsAddr_; }
    void SetOnProfHostTsAddr(void *addr) { onProfHostTsAddr_ = addr; }

    // Debug/overflow flags
    bool IsDebugRegister() const { return isDebugRegister_; }
    void SetDebugRegister(bool flag) { isDebugRegister_ = flag; }
    bool GetOverflowSwitch() const { return isOverflowSwitchOn_; }
    void SetOverflowSwitch(bool flag) { isOverflowSwitchOn_ = flag; }
    bool IsOverflowEnable() const { return (isDebugRegister_ || isOverflowSwitchOn_); }

    // GE operation tag
    uint32_t GetStreamTag() const { return streamGeOpTag_; }
    void SetStreamTag(uint32_t tag) { streamGeOpTag_ = tag; }

    // Task tag map (mutex-protected)
    void AddTaskTag(uint16_t taskId, const std::string &taskTag);
    void DelTaskTag(uint16_t taskId);
    const std::string GetTaskTag(uint16_t taskId);
    void ClearTaskTags();

    // Sync model identification (timeout diagnostics)
    const std::string &SyncMdlName() const { return syncMdlName_; }
    int32_t SyncMdlId() const { return syncMdlId_; }
    void SetSyncMdlId(int32_t id) { syncMdlId_ = id; }

    // Online profiling cleanup
    void FreeOnlineProf(Device *device) const;

    // Reset profiling addresses to nullptr
    void ResetProfAddrs();

private:
    void *onProfDeviceAddr_;
    void *onProfHostRtAddr_;
    void *onProfHostTsAddr_;
    bool isDebugRegister_;
    bool isOverflowSwitchOn_;
    uint32_t streamGeOpTag_;
    std::mutex taskIdToTaskTagMapMutex_;
    std::unordered_map<uint16_t, std::string> taskIdToTaskTagMap_;
    std::string syncMdlName_;
    int32_t syncMdlId_;

    friend class Stream;
};

}  // namespace runtime
}  // namespace cce

#endif // __CCE_RUNTIME_STREAM_DFX_HELPER_HPP__
