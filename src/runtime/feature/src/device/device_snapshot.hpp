/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_DEVICE_SNAPSHOT_HPP
#define CCE_RUNTIME_DEVICE_SNAPSHOT_HPP
#include <vector>
#include <unordered_map>
#include "base.hpp"
#include "h2d_copy_mgr.hpp"
#include "task_info.hpp"

namespace cce {
namespace runtime {
class Device;
class Stream;
class Model;

class DeviceSnapshot : public NoCopy {
public:
    explicit DeviceSnapshot(Device *dev);

    ~DeviceSnapshot() noexcept override;

    void AddOpVirtualAddr(void* addr, size_t size)
    {
        opVirtualAddrs_.push_back(std::make_pair(addr, size));
        opTotalHostMemSize_ += size;
    }
 
    std::vector<std::pair<void*, size_t>> GetOpVirtualAddrs()
    {
        return opVirtualAddrs_;
    }
 
    std::unique_ptr<uint8_t []> &GetOpBackUpAddr()
    {
        return opBackUpAddrs_;
    }

    void SetOpBackUpAddr(std::unique_ptr<uint8_t []> &hostAddr)
    {
        opBackUpAddrs_ = std::move(hostAddr);
    }

    void AddArgPcieBar(void *addr, size_t size)
    {
        argPcieBarInfos_.push_back(std::make_pair(addr, size));
    }

    const std::vector<std::pair<void*, size_t>>& GetArgPcieBarInfos(void) const
    {
        return argPcieBarInfos_;
    }

    size_t GetOpTotalHostMemSize(void) const
    {
        return opTotalHostMemSize_;
    }

    virtual void RecordOpAddrAndSize(const Stream* const stm) = 0;
    void GetOpTotalMemoryInfo(const Model *const mdl);
    void RecordFuncCallAddrAndSize(TaskInfo *const task);
    virtual void RecordArgsAddrAndSize(TaskInfo* const task) = 0;
    rtError_t OpMemoryBackup(void);
    rtError_t OpMemoryRestore(void);
    rtError_t ArgsPoolRestore(void) const;
    rtError_t ArgsPoolConvertAddr(H2DCopyMgr *const mgr) const;
    void OpMemoryInfoInit(void);
protected:
    using TaskHandlerFunc = void (*)(TaskInfo* const, DeviceSnapshot*);
    using TaskHandlerFuncMap = std::unordered_map<int, TaskHandlerFunc>;
    virtual const TaskHandlerFuncMap& GetHandlerMap() const = 0;
private:
    std::vector<std::pair<void*, size_t>> opVirtualAddrs_{};
    std::unique_ptr<uint8_t[]> opBackUpAddrs_ = nullptr;
    std::vector<std::pair<void*, size_t>> argPcieBarInfos_{};
    size_t opTotalHostMemSize_ = 0U;
    Device *device_ = nullptr;
};
}
}

namespace TaskHandlers {
void HandleStreamSwitch(TaskInfo* const task, cce::runtime::DeviceSnapshot* snapshot);
void HandleStreamLabelSwitchByIndex(TaskInfo* const task, cce::runtime::DeviceSnapshot* snapshot);
void HandleMemWaitValue(TaskInfo* const task, cce::runtime::DeviceSnapshot* snapshot);
void HandleRdmaPiValueModify(TaskInfo* const task, cce::runtime::DeviceSnapshot* snapshot);
void HandleStreamActive(TaskInfo* const task, cce::runtime::DeviceSnapshot* snapshot);
} // namespace TaskHandlers

#endif  // CCE_RUNTIME_DEVICE_SNAPSHOT_HPP