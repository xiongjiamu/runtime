/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "dump_resource_safe_map.h"
namespace Adx {

void DumpResourceSafeMap::CleanupThreadLoop()
{
    IDE_LOGI("Cleanup thread started");
    while (true) {
        std::string key;
        {
            std::unique_lock<std::mutex> lock(cleanupMtx_);
            cleanupCv_.wait(lock, [this]() { return !cleanupQueue_.empty() || cleanupThreadShouldExit_; });

            if (cleanupQueue_.empty() && cleanupThreadShouldExit_) {
                IDE_LOGI("Cleanup thread exiting");
                cleanupThreadRunning_ = false;
                return;
            }

            if (!cleanupQueue_.empty()) {
                key = cleanupQueue_.front();
                cleanupQueue_.pop();
            }
        }

        if (!key.empty()) {
            IDE_LOGI("Cleanup thread removing key: %s", key.c_str());
            remove(key);
        }
    }
}

void DumpResourceSafeMap::StartCleanupThread()
{
    {
        std::lock_guard<std::mutex> lock(cleanupMtx_);
        if (cleanupThreadRunning_) {
            return;
        }
        cleanupThreadShouldExit_ = false;
        cleanupThreadRunning_ = true;
    }
    cleanupThread_ = std::thread(&DumpResourceSafeMap::CleanupThreadLoop, this);
    IDE_LOGI("Cleanup thread started");
}

void DumpResourceSafeMap::StopCleanupThread()
{
    {
        std::lock_guard<std::mutex> lock(cleanupMtx_);
        if (!cleanupThreadRunning_) {
            return;
        }
        cleanupThreadShouldExit_ = true;
    }
    cleanupCv_.notify_one();

    if (cleanupThread_.joinable()) {
        cleanupThread_.join();
    }
    IDE_LOGI("Cleanup thread stopped");
}

void DumpResourceSafeMap::EnqueueCleanup(const std::string& key)
{
    StartCleanupThread();
    {
        std::lock_guard<std::mutex> lock(cleanupMtx_);
        cleanupQueue_.push(key);
    }
    cleanupCv_.notify_one();
    IDE_LOGI("Enqueued key for cleanup: %s", key.c_str());
}

bool DumpResourceSafeMap::IsCleanupThreadActive()
{
    std::lock_guard<std::mutex> lock(cleanupMtx_);
    return cleanupThreadRunning_;
}

int32_t DumpStreamCreate(DumpStreamInfo** ptr)
{
    if (ptr == nullptr) {
        IDE_LOGE("Dump stream create failed, ptr is null");
        return ADUMP_FAILED;
    }
    DumpStreamInfo* dumpPtr = new DumpStreamInfo();
    if (!dumpPtr) {
        IDE_LOGE("Dump stream malloc failed");
        *ptr = nullptr;
        return ADUMP_FAILED;
    }
    *ptr = dumpPtr;
    aclError ret = aclrtCreateEventExWithFlag(&(dumpPtr->mainStmEvt), ACL_EVENT_SYNC);
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create main stream event failed");
        return ret;
    }
    IDE_LOGI("create dump stream event");
    ret = aclrtCreateEventExWithFlag(&(dumpPtr->dumpStmEvt), ACL_EVENT_SYNC);
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create dump stream event failed");
        return ret;
    }
    IDE_LOGI("create main stream");
    ret = aclrtCreateStream(&(dumpPtr->stm));
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create dump stream failed");
        return ret;
    }
    return ADUMP_SUCCESS;
}

void DumpStreamFree(DumpStreamInfo* ptr)
{
    if (!ptr) {
        return;
    }
    if (ptr->mainStmEvt) {
        aclrtDestroyEvent(ptr->mainStmEvt);
    }
    if (ptr->dumpStmEvt) {
        aclrtDestroyEvent(ptr->dumpStmEvt);
    }
    if (ptr->stm) {
        aclrtDestroyStream(ptr->stm);
    }
    ptr->inputTensors.clear();
    ptr->outputTensors.clear();
    if (ptr) {
        delete ptr;
    }
}

} // namespace Adx