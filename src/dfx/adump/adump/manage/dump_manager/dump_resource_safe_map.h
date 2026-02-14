/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef DUMP_RESOURCE_MAP_H
#define DUMP_RESOURCE_MAP_H

#include <map>
#include <mutex>
#include <string>
#include <iostream>
#include <memory>
#include <condition_variable>
#include <chrono>
#include "acl/acl_base.h"
#include "acl/acl_rt.h"
#include "log/adx_log.h"
#include "adump_pub.h"
#include "dump_tensor.h"

namespace Adx {
typedef struct DumpStreamInfo {
    aclrtStream stm;
    aclrtEvent mainStmEvt;
    aclrtEvent dumpStmEvt;
    std::vector<DumpTensor> inputTensors;
    std::vector<DumpTensor> outputTensors;
    std::string mainStreamKey;
    std::string opType;
    std::string opName;
    int32_t isDump;   // 是否进行了Dump，0 否，1 是
    std::mutex cvMtx;              // 条件变量的互斥锁
    std::condition_variable cv;     // 条件变量
    bool completed;                 // 完成标志
} DumpStreamInfo;

int32_t DumpStreamCreate(DumpStreamInfo **ptr);
void DumpStreamFree(DumpStreamInfo *ptr);

class DumpResourceSafeMap {
public:
    static DumpResourceSafeMap& Instance() {
        static DumpResourceSafeMap instance;
        return instance;
    }

    void insert(const std::string key, std::shared_ptr<DumpStreamInfo> ptr) {
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_[key] = std::move(ptr);
    }

    void remove(const std::string key) {
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_.erase(key);
    }

    std::shared_ptr<DumpStreamInfo> get(const std::string key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = resourceMap_.find(key);
        if (it != resourceMap_.end()) {
            return it->second;
        }
        return nullptr;
    }

    void setIsDump(const std::string key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = resourceMap_.find(key);
        if (it != resourceMap_.end()) {
            it->second->isDump = 1;
            return;
        }
        return;
    }

    int32_t size() {
        std::lock_guard<std::mutex> lock(mtx_);
        return resourceMap_.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_.clear();
    }

    void waitAndClear(uint32_t timeoutMs = 5000) {
        std::unique_lock<std::mutex> lock(mtx_);
        IDE_LOGI("Waiting for all dump operations to complete, count: %zu, timeout: %u ms",
                 resourceMap_.size(), timeoutMs);

        for (auto& pair : resourceMap_) {
            auto& info = pair.second;
            std::unique_lock<std::mutex> infoLock(info->cvMtx);
            auto waitResult = info->cv.wait_for(infoLock,
                std::chrono::milliseconds(timeoutMs),
                [&info]() { return info->completed; });

            if (!waitResult) {
                IDE_LOGW("Timeout waiting for dump operation, key: %s", pair.first.c_str());
            } else {
                IDE_LOGI("Dump operation completed for key: %s", pair.first.c_str());
            }
        }

        resourceMap_.clear();
        IDE_LOGI("All dump operations completed and resources cleared");
    }

private:
    DumpResourceSafeMap() = default;
    ~DumpResourceSafeMap() {
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_.clear();
    }
    DumpResourceSafeMap(const DumpResourceSafeMap &) = delete;
    DumpResourceSafeMap &operator = (const DumpResourceSafeMap &) = delete;

    std::map<const std::string, std::shared_ptr<DumpStreamInfo>> resourceMap_;
    std::mutex mtx_;
};
}
#endif