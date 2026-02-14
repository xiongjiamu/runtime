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
#include <thread>
#include <queue>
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
} DumpStreamInfo;

int32_t DumpStreamCreate(DumpStreamInfo** ptr);
void DumpStreamFree(DumpStreamInfo* ptr);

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

    int32_t size() {
        std::lock_guard<std::mutex> lock(mtx_);
        return resourceMap_.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_.clear();
    }

    void waitAndClear(uint32_t timeoutMs = 5000)
    {
        StopCleanupThread();
        IDE_LOGI("All dump operations completed and resources cleared");
    }

    void EnqueueCleanup(const std::string& key);
    bool IsCleanupThreadActive();

private:
    void StartCleanupThread();
    void StopCleanupThread();
    void CleanupThreadLoop();

    DumpResourceSafeMap() : cleanupThreadRunning_(false), cleanupThreadShouldExit_(false)
    {}
    ~DumpResourceSafeMap()
    {
        StopCleanupThread();
        std::lock_guard<std::mutex> lock(mtx_);
        resourceMap_.clear();
    }
    DumpResourceSafeMap(const DumpResourceSafeMap &) = delete;
    DumpResourceSafeMap &operator = (const DumpResourceSafeMap &) = delete;

    std::map<const std::string, std::shared_ptr<DumpStreamInfo>> resourceMap_;
    std::mutex mtx_;

    std::thread cleanupThread_;
    std::queue<std::string> cleanupQueue_;
    std::mutex cleanupMtx_;
    std::condition_variable cleanupCv_;
    bool cleanupThreadRunning_;
    bool cleanupThreadShouldExit_;
};
} // namespace Adx
#endif