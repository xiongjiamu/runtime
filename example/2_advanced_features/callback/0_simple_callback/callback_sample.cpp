/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <atomic>
#include <chrono>
#include <thread>
#include <iostream>
#include <memory>
#include "utils.h"
#include "acl/acl.h"
#include "kernel_func/kernel_ops.h"
#include "callback_utils.h"
#include "callback_sample.h"

using namespace std;
aclrtContext CallBackSpace::CallBackSample::context_ = nullptr;
aclrtStream CallBackSpace::CallBackSample::stream_ = nullptr;
int32_t CallBackSpace::CallBackSample::deviceId_ = 0;

namespace {
struct CallbackThreadArgs {
    bool *loopFlag;
    std::atomic<uint64_t> *userThreadId;
};

bool CheckAclCall(aclError ret, const char *callName)
{
    if (ret == ACL_SUCCESS) {
        return true;
    }
    ERROR_LOG("Operation failed: %s returned error code %d", callName, static_cast<int32_t>(ret));
    return false;
}

int WaitForThreadRegistration(std::atomic<uint64_t> &userThreadId, const char *threadName, uint64_t &threadId)
{
    const int timeoutMs = 1000;
    const auto pollInterval = std::chrono::milliseconds(1);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        threadId = userThreadId.load(std::memory_order_acquire);
        if (threadId != 0) {
            return 0;
        }
        std::this_thread::sleep_for(pollInterval);
    }
    ERROR_LOG("Timed out while waiting for %s to publish its callback user thread id.", threadName);
    return -1;
}
}

CallBackSpace::CallBackSample::CallBackSample() = default;

CallBackSpace::CallBackSample::~CallBackSample()
{
    (void)Destroy();
}

int CallBackSpace::CallBackSample::Init()
{
    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(deviceId_));
    CHECK_ERROR(aclrtCreateContext(&context_, deviceId_));
    CHECK_ERROR(aclrtCreateStream(&stream_));
    CHECK_ERROR(aclrtSetStreamFailureMode(stream_, ACL_STOP_ON_FAILURE));
    return 0;
}

void CallBackSpace::CallBackSample::ThreadFunc(void *arg)
{
    auto *threadArgs = static_cast<CallbackThreadArgs *>(arg);
    const int waitTime = 100;
    threadArgs->userThreadId->store(CallbackUtils::GetCurrentUserThreadId(), std::memory_order_release);
    aclError ret = aclrtSetCurrentContext(context_);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclrtSetCurrentContext failed in report thread: %d", static_cast<int32_t>(ret));
        return;
    }
    while (CallbackUtils::IsLoopFlag(threadArgs->loopFlag)) {
        (void)aclrtProcessReport(waitTime);
    }
    INFO_LOG("Report callback thread exit");
}

void CallBackSpace::CallBackSample::CallBackBeforeLaunchFunc(void *arg)
{
    thread::id tid = std::this_thread::get_id();
    string tidStr = CallbackUtils::GetThreadId(tid);
    INFO_LOG("Report callback thread id is %s", tidStr.c_str());
    int *data = static_cast<int*>(arg);
    INFO_LOG("This callback before task, result: user data is: %d.", *data);
}

void CallBackSpace::CallBackSample::CallBackFunc(void *arg)
{
    thread::id tid = std::this_thread::get_id();
    string tidStr = CallbackUtils::GetThreadId(tid);
    INFO_LOG("Report callback thread id is %s", tidStr.c_str());
    int *data = static_cast<int*>(arg);
    INFO_LOG("This callback after task and loop five times, result: user data is: %d.", *data);
}

void CallBackSpace::CallBackSample::HostFunc(void *arg)
{
    thread::id tid = std::this_thread::get_id();
    string tidStr = CallbackUtils::GetThreadId(tid);
    INFO_LOG("Hostfunc callback thread id is %s", tidStr.c_str());
    int *data = static_cast<int*>(arg);
    INFO_LOG("Hostfunc executed in runtime-managed callback thread, user data is: %d.", *data);
}

int CallBackSpace::CallBackSample::Callback()
{
    uint32_t reportNum = 0;
    uint32_t hostFuncNum = 0;
    const int blockDim = 1;
    bool isReportLoop = true;
    const size_t size = sizeof(uint32_t);
    uint32_t *reportNumDevice = nullptr;
    uint32_t *hostFuncNumDevice = nullptr;
    aclrtStream hostFuncStream = nullptr;
    const int count = 5;
    CHECK_ERROR(aclrtMalloc((void **)&reportNumDevice, size, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMemcpy(reportNumDevice, size, &reportNum, size, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtMalloc((void **)&hostFuncNumDevice, size, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMemcpy(hostFuncNumDevice, size, &hostFuncNum, size, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtCreateStream(&hostFuncStream));
    CHECK_ERROR(aclrtSetStreamFailureMode(hostFuncStream, ACL_STOP_ON_FAILURE));

    std::atomic<uint64_t> reportUserThreadId(0);
    CallbackThreadArgs reportThreadArgs = {&isReportLoop, &reportUserThreadId};
    thread reportThread(ThreadFunc, &reportThreadArgs);
    uint64_t reportTidInt = 0;
    bool reportSubscribed = false;

    auto cleanup = [&]() {
        isReportLoop = false;
        if (reportThread.joinable()) {
            reportThread.join();
        }
        if (reportSubscribed) {
            CHECK_ERROR_WITHOUT_RETURN(aclrtUnSubscribeReport(reportTidInt, stream_));
        }
        if (hostFuncStream != nullptr) {
            CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(hostFuncStream));
            hostFuncStream = nullptr;
        }
        if (hostFuncNumDevice != nullptr) {
            CHECK_ERROR_WITHOUT_RETURN(aclrtFree(hostFuncNumDevice));
            hostFuncNumDevice = nullptr;
        }
        if (reportNumDevice != nullptr) {
            CHECK_ERROR_WITHOUT_RETURN(aclrtFree(reportNumDevice));
            reportNumDevice = nullptr;
        }
    };

    if (WaitForThreadRegistration(reportUserThreadId, "report callback thread", reportTidInt) != 0) {
        cleanup();
        return -1;
    }

    string mainThreadId = CallbackUtils::GetThreadId(std::this_thread::get_id());
    string reportThreadId = CallbackUtils::GetThreadId(reportThread.get_id());
    INFO_LOG("The main thread id is %s", mainThreadId.c_str());
    INFO_LOG("The created report thread id is %s", reportThreadId.c_str());
    INFO_LOG("The subscribed report callback user thread id is %llu",
        static_cast<unsigned long long>(reportTidInt));

    std::unique_ptr<int> userData = std::make_unique<int>(520);
    if (!CheckAclCall(aclrtSubscribeReport(reportTidInt, stream_), "aclrtSubscribeReport(reportTidInt, stream_)")) {
        cleanup();
        return -1;
    }
    reportSubscribed = true;

    if (!CheckAclCall(aclrtLaunchCallback(CallBackBeforeLaunchFunc, userData.get(), ACL_CALLBACK_BLOCK, stream_),
        "aclrtLaunchCallback(CallBackBeforeLaunchFunc, userData.get(), ACL_CALLBACK_BLOCK, stream_)")) {
        cleanup();
        return -1;
    }
    LongOP(blockDim, stream_, reportNumDevice);
    EasyOP(blockDim, hostFuncStream, hostFuncNumDevice);
    if (!CheckAclCall(aclrtLaunchHostFunc(hostFuncStream, HostFunc, userData.get()),
        "aclrtLaunchHostFunc(hostFuncStream, HostFunc, userData.get())")) {
        cleanup();
        return -1;
    }
    INFO_LOG("After begin tasks, launch one hostfunc on the dedicated hostfunc stream and five callbacks on the report stream.");
    for (int i = 0; i < count; i++) {
        if (!CheckAclCall(aclrtLaunchCallback(CallBackFunc, userData.get(), ACL_CALLBACK_BLOCK, stream_),
            "aclrtLaunchCallback(CallBackFunc, userData.get(), ACL_CALLBACK_BLOCK, stream_)")) {
            cleanup();
            return -1;
        }
    }

    if (!CheckAclCall(aclrtSynchronizeStream(hostFuncStream), "aclrtSynchronizeStream(hostFuncStream)")) {
        cleanup();
        return -1;
    }
    if (!CheckAclCall(aclrtSynchronizeStream(stream_), "aclrtSynchronizeStream(stream_)")) {
        cleanup();
        return -1;
    }
    if (!CheckAclCall(aclrtMemcpy(&hostFuncNum, size, hostFuncNumDevice, size, ACL_MEMCPY_DEVICE_TO_HOST),
        "aclrtMemcpy(&hostFuncNum, size, hostFuncNumDevice, size, ACL_MEMCPY_DEVICE_TO_HOST)")) {
        cleanup();
        return -1;
    }
    if (!CheckAclCall(aclrtMemcpy(&reportNum, size, reportNumDevice, size, ACL_MEMCPY_DEVICE_TO_HOST),
        "aclrtMemcpy(&reportNum, size, reportNumDevice, size, ACL_MEMCPY_DEVICE_TO_HOST)")) {
        cleanup();
        return -1;
    }
    INFO_LOG("After assigning the hostfunc stream task, the current int is: %d.", hostFuncNum);
    INFO_LOG("After assigning the report stream task, the current int is: %d.", reportNum);

    cleanup();
    return 0;
}

int CallBackSpace::CallBackSample::Destroy()
{
    CHECK_ERROR(aclrtDestroyStreamForce(stream_));
    CHECK_ERROR(aclrtDestroyContext(context_));
    CHECK_ERROR(aclrtResetDeviceForce(deviceId_));
    CHECK_ERROR(aclFinalize());
    return 0;
}
