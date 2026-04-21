/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdint>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#if !defined(_WIN32)
#include <sys/wait.h>
#include <unistd.h>
#endif
#include "acl/acl.h"

#define INFO_LOG(fmt, ...) \
    do { \
        std::printf("[INFO] " fmt "\n", ##__VA_ARGS__); \
    } while (0)

#define ERROR_LOG(fmt, ...) \
    do { \
        std::printf("[ERROR] " fmt "\n", ##__VA_ARGS__); \
    } while (0)

namespace {
enum class CaseStatus {
    kPassed,
    kFailed,
    kSkipped,
};

struct RuntimeScope {
    bool initialized = false;
    std::vector<int32_t> devices;
};

struct DestroySync {
    std::mutex mutex;
    std::condition_variable cv;
    size_t readyCount = 0;
    size_t readyTarget = 0;
    bool destroyFinished = false;
};

struct IsolationSync {
    std::mutex mutex;
    std::condition_variable cv;
    bool workerReady = false;
    bool firstDestroyFinished = false;
    bool survivorValidated = false;
    bool secondDestroyFinished = false;
};

struct WorkerResult {
    bool passed = true;
};

struct AllDeviceIsolationSync {
    std::mutex mutex;
    std::condition_variable cv;
    size_t readyCount = 0;
    size_t readyTarget = 0;
    bool firstDestroyStart = false;
    size_t survivorValidatedCount = 0;
    size_t survivorValidatedTarget = 0;
    bool secondDestroyStart = false;
    std::vector<uint8_t> secondDestroyDone;
};

struct AllDeviceHammerSync {
    std::mutex mutex;
    std::condition_variable cv;
    size_t readyCount = 0;
    size_t readyTarget = 0;
    bool destroyStart = false;
    std::vector<uint8_t> destroyDone;
};

constexpr uint32_t kStressDeviceLimit = 16U;
constexpr size_t kHammerWorkersPerDevice = 4U;

const char *ToString(const CaseStatus status)
{
    switch (status) {
        case CaseStatus::kPassed:
            return "PASS";
        case CaseStatus::kFailed:
            return "FAIL";
        case CaseStatus::kSkipped:
            return "SKIP";
        default:
            return "UNKNOWN";
    }
}

void PrintCaseSummary(const char * const caseName, const CaseStatus status)
{
    INFO_LOG("========CASE SUMMARY==========");
    INFO_LOG("case: %s", caseName);
    INFO_LOG("result: %s", ToString(status));
    INFO_LOG("========CASE SUMMARY==========");
}

template <size_t N>
void PrintOverallSummary(const std::array<const char *, N> &caseNames, const std::array<CaseStatus, N> &caseResults,
    const size_t passedCount, const size_t skippedCount, const size_t failedCount)
{
    INFO_LOG("========SUMMARY==========");
    for (size_t index = 0; index < N; ++index) {
        INFO_LOG("case[%zu]: %s => %s", index + 1, caseNames[index], ToString(caseResults[index]));
    }
    INFO_LOG("passed=%zu skipped=%zu failed=%zu", passedCount, skippedCount, failedCount);
    INFO_LOG("overall result: %s", failedCount == 0 ? "PASS" : "FAIL");
    INFO_LOG("========SUMMARY==========");
}

CaseStatus RunCaseIsolated(const char * const caseName, CaseStatus (* const func)())
{
#if defined(_WIN32)
    (void)caseName;
    return func();
#else
    std::fflush(nullptr);
    const pid_t pid = fork();
    if (pid < 0) {
        ERROR_LOG("fork failed for case %s, errno=%d", caseName, errno);
        return CaseStatus::kFailed;
    }

    if (pid == 0) {
        const CaseStatus status = func();
        std::fflush(nullptr);
        _exit(static_cast<int>(status));
    }

    int waitStatus = 0;
    if (waitpid(pid, &waitStatus, 0) < 0) {
        ERROR_LOG("waitpid failed for case %s, errno=%d", caseName, errno);
        return CaseStatus::kFailed;
    }

    if (WIFSIGNALED(waitStatus)) {
        ERROR_LOG("case %s terminated by signal %d", caseName, WTERMSIG(waitStatus));
        return CaseStatus::kFailed;
    }

    if (!WIFEXITED(waitStatus)) {
        ERROR_LOG("case %s ended unexpectedly, waitStatus=%d", caseName, waitStatus);
        return CaseStatus::kFailed;
    }

    const int exitCode = WEXITSTATUS(waitStatus);
    if ((exitCode < static_cast<int>(CaseStatus::kPassed)) || (exitCode > static_cast<int>(CaseStatus::kSkipped))) {
        ERROR_LOG("case %s returned unexpected exit code %d", caseName, exitCode);
        return CaseStatus::kFailed;
    }

    return static_cast<CaseStatus>(exitCode);
#endif
}

bool ExpectSuccess(const aclError ret, const char * const step)
{
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("%s failed, ret=%d", step, static_cast<int32_t>(ret));
        return false;
    }
    INFO_LOG("%s success", step);
    return true;
}

bool ExpectFailure(const aclError ret, const char * const step)
{
    if (ret == ACL_SUCCESS) {
        ERROR_LOG("%s unexpectedly succeeded", step);
        return false;
    }
    INFO_LOG("%s failed as expected, ret=%d", step, static_cast<int32_t>(ret));
    return true;
}

bool ExpectCurrentContext(const aclrtContext expectedCtx, const char * const step)
{
    aclrtContext currentCtx = nullptr;
    aclError ret = aclrtGetCurrentContext(&currentCtx);
    if ((ret != ACL_SUCCESS) || (currentCtx != expectedCtx)) {
        ERROR_LOG("%s current context check failed, ret=%d, current=%p, expected=%p",
            step, static_cast<int32_t>(ret), currentCtx, expectedCtx);
        return false;
    }

    INFO_LOG("%s success, current context=%p", step, currentCtx);
    return true;
}

bool ExpectNoCurrentContext(const char * const step)
{
    aclrtContext currentCtx = nullptr;
    aclError ret = aclrtGetCurrentContext(&currentCtx);
    if (!ExpectFailure(ret, step)) {
        return false;
    }

    if (currentCtx != nullptr) {
        ERROR_LOG("%s current context is not cleared, current=%p", step, currentCtx);
        return false;
    }

    INFO_LOG("%s current context cleared", step);
    return true;
}

bool EnsureCurrentContext(const aclrtContext expectedCtx, const char * const owner)
{
    aclrtContext currentCtx = nullptr;
    aclError ret = aclrtGetCurrentContext(&currentCtx);
    if ((ret == ACL_SUCCESS) && (currentCtx == expectedCtx)) {
        INFO_LOG("%s already holds current context=%p", owner, expectedCtx);
        return true;
    }

    ret = aclrtSetCurrentContext(expectedCtx);
    if (!ExpectSuccess(ret, owner)) {
        return false;
    }

    currentCtx = nullptr;
    ret = aclrtGetCurrentContext(&currentCtx);
    if ((ret != ACL_SUCCESS) || (currentCtx != expectedCtx)) {
        ERROR_LOG("%s current context check failed, ret=%d, current=%p, expected=%p",
            owner, static_cast<int32_t>(ret), currentCtx, expectedCtx);
        return false;
    }

    INFO_LOG("%s current context confirmed, context=%p", owner, currentCtx);
    return true;
}

void RememberDevice(RuntimeScope * const runtime, const int32_t deviceId)
{
    if (std::find(runtime->devices.begin(), runtime->devices.end(), deviceId) == runtime->devices.end()) {
        runtime->devices.push_back(deviceId);
    }
}

bool InitRuntime(RuntimeScope * const runtime)
{
    const aclError ret = aclInit(nullptr);
    if (!ExpectSuccess(ret, "aclInit")) {
        return false;
    }

    runtime->initialized = true;
    return true;
}

bool SetDevice(RuntimeScope * const runtime, const int32_t deviceId, const char * const step)
{
    const aclError ret = aclrtSetDevice(deviceId);
    if (!ExpectSuccess(ret, step)) {
        return false;
    }

    RememberDevice(runtime, deviceId);
    return true;
}

bool QueryDeviceCount(uint32_t * const count)
{
    const aclError ret = aclrtGetDeviceCount(count);
    if (!ExpectSuccess(ret, "aclrtGetDeviceCount")) {
        return false;
    }

    INFO_LOG("device count=%u", *count);
    return true;
}

void CleanupContext(aclrtContext * const context, bool * const destroyed, const char * const step, bool * const passed)
{
    if ((context == nullptr) || (*context == nullptr) || ((destroyed != nullptr) && *destroyed)) {
        return;
    }

    const aclError ret = aclrtDestroyContext(*context);
    *passed = ExpectSuccess(ret, step) && *passed;
    if ((destroyed != nullptr) && (ret == ACL_SUCCESS)) {
        *destroyed = true;
    }
}

void CleanupContext(aclrtContext * const context, uint8_t * const destroyed, const char * const step, bool * const passed)
{
    bool destroyedFlag = (destroyed != nullptr) && (*destroyed != 0U);
    CleanupContext(context, &destroyedFlag, step, passed);
    if (destroyed != nullptr) {
        *destroyed = destroyedFlag ? 1U : 0U;
    }
}

void CleanupRuntime(RuntimeScope * const runtime, bool * const passed)
{
    for (auto it = runtime->devices.rbegin(); it != runtime->devices.rend(); ++it) {
        char step[96] = {0};
        std::snprintf(step, sizeof(step), "aclrtResetDeviceForce device %d", *it);
        const aclError ret = aclrtResetDeviceForce(*it);
        *passed = ExpectSuccess(ret, step) && *passed;
    }

    runtime->devices.clear();
    if (!runtime->initialized) {
        return;
    }

    const aclError ret = aclFinalize();
    *passed = ExpectSuccess(ret, "aclFinalize") && *passed;
    runtime->initialized = false;
}

void WaitWorkersReady(DestroySync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->readyCount >= sync->readyTarget; });
}

void WaitWorkerReady(IsolationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->workerReady; });
}

void WaitSurvivorValidated(IsolationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->survivorValidated; });
}

void WaitAllDeviceReady(AllDeviceIsolationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->readyCount >= sync->readyTarget; });
}

void WaitAllDeviceSurvivorValidated(AllDeviceIsolationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->survivorValidatedCount >= sync->survivorValidatedTarget; });
}

void WaitAllHammerReady(AllDeviceHammerSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->readyCount >= sync->readyTarget; });
}

void DestroyObserverWorker(aclrtContext context, DestroySync * const sync, WorkerResult * const result,
    const char * const workerName)
{
    char step[128] = {0};
    std::snprintf(step, sizeof(step), "%s aclrtSetCurrentContext before destroy", workerName);
    result->passed = EnsureCurrentContext(context, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->readyCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->destroyFinished; });
    }

    std::snprintf(step, sizeof(step), "%s aclrtGetCurrentContext after destroy", workerName);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "%s aclrtSetCurrentContext after destroy", workerName);
    const aclError ret = aclrtSetCurrentContext(context);
    result->passed = ExpectFailure(ret, step) && result->passed;
}

void IsolationWorker(aclrtContext survivorContext, IsolationSync * const sync, WorkerResult * const result,
    const char * const workerName)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "%s bind survivor context before first destroy", workerName);
    result->passed = EnsureCurrentContext(survivorContext, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerReady = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->firstDestroyFinished; });
    }

    std::snprintf(step, sizeof(step), "%s aclrtGetCurrentContext after other context destroy", workerName);
    result->passed = ExpectCurrentContext(survivorContext, step) && result->passed;

    std::snprintf(step, sizeof(step), "%s aclrtSetCurrentContext after other context destroy", workerName);
    aclError ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;

    std::snprintf(step, sizeof(step), "%s current context survives other context destroy", workerName);
    result->passed = ExpectCurrentContext(survivorContext, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->survivorValidated = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->secondDestroyFinished; });
    }

    std::snprintf(step, sizeof(step), "%s aclrtGetCurrentContext after survivor destroy", workerName);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "%s aclrtSetCurrentContext after survivor destroy", workerName);
    ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectFailure(ret, step) && result->passed;
}

void AllDeviceIsolationWorker(const size_t deviceIndex, const int32_t deviceId, aclrtContext survivorContext,
    AllDeviceIsolationSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "worker device %d bind survivor context before first destroy", deviceId);
    result->passed = EnsureCurrentContext(survivorContext, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->readyCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->firstDestroyStart; });
    }

    std::snprintf(step, sizeof(step), "worker device %d aclrtGetCurrentContext after other context destroy", deviceId);
    result->passed = ExpectCurrentContext(survivorContext, step) && result->passed;

    std::snprintf(step, sizeof(step), "worker device %d aclrtSetCurrentContext after other context destroy", deviceId);
    aclError ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;

    std::snprintf(step, sizeof(step), "worker device %d current context survives other context destroy", deviceId);
    result->passed = ExpectCurrentContext(survivorContext, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->survivorValidatedCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync, deviceIndex]() { return sync->secondDestroyDone[deviceIndex] != 0U; });
    }

    std::snprintf(step, sizeof(step), "worker device %d aclrtGetCurrentContext after survivor destroy", deviceId);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "worker device %d aclrtSetCurrentContext after survivor destroy", deviceId);
    ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectFailure(ret, step) && result->passed;
}

void AllDeviceIsolationController(const size_t deviceIndex, const int32_t deviceId, aclrtContext firstContext,
    aclrtContext secondContext, uint8_t * const firstDestroyed, uint8_t * const secondDestroyed,
    AllDeviceIsolationSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "controller device %d bind first context before destroy", deviceId);
    result->passed = EnsureCurrentContext(firstContext, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->readyCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->firstDestroyStart; });
    }

    std::snprintf(step, sizeof(step), "controller device %d destroy first context while sibling survives", deviceId);
    aclError ret = aclrtDestroyContext(firstContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;
    if ((firstDestroyed != nullptr) && (ret == ACL_SUCCESS)) {
        *firstDestroyed = 1U;
    }

    std::snprintf(step, sizeof(step), "controller device %d aclrtGetCurrentContext after first destroy", deviceId);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "controller device %d aclrtSetCurrentContext after first destroy", deviceId);
    ret = aclrtSetCurrentContext(firstContext);
    result->passed = ExpectFailure(ret, step) && result->passed;

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->secondDestroyStart; });
    }

    std::snprintf(step, sizeof(step), "controller device %d bind survivor context before second destroy", deviceId);
    result->passed = EnsureCurrentContext(secondContext, step) && result->passed;

    std::snprintf(step, sizeof(step), "controller device %d destroy survivor context", deviceId);
    ret = aclrtDestroyContext(secondContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;
    if ((secondDestroyed != nullptr) && (ret == ACL_SUCCESS)) {
        *secondDestroyed = 1U;
    }

    std::snprintf(step, sizeof(step), "controller device %d aclrtGetCurrentContext after second destroy", deviceId);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "controller device %d aclrtSetCurrentContext after second destroy", deviceId);
    ret = aclrtSetCurrentContext(secondContext);
    result->passed = ExpectFailure(ret, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->secondDestroyDone[deviceIndex] = 1U;
    }
    sync->cv.notify_all();
}

void AllDeviceHammerWorker(const size_t deviceIndex, const int32_t deviceId, const size_t workerIndex,
    aclrtContext sharedContext, AllDeviceHammerSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "hammer worker[%zu] device %d bind shared context before destroy",
        workerIndex, deviceId);
    result->passed = EnsureCurrentContext(sharedContext, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->readyCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->destroyStart; });
        sync->cv.wait(lock, [sync, deviceIndex]() { return sync->destroyDone[deviceIndex] != 0U; });
    }

    std::snprintf(step, sizeof(step), "hammer worker[%zu] device %d aclrtGetCurrentContext after destroy",
        workerIndex, deviceId);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "hammer worker[%zu] device %d aclrtSetCurrentContext after destroy",
        workerIndex, deviceId);
    const aclError ret = aclrtSetCurrentContext(sharedContext);
    result->passed = ExpectFailure(ret, step) && result->passed;
}

void AllDeviceHammerController(const size_t deviceIndex, const int32_t deviceId, aclrtContext sharedContext,
    uint8_t * const contextDestroyed, AllDeviceHammerSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "hammer controller device %d bind shared context before destroy", deviceId);
    result->passed = EnsureCurrentContext(sharedContext, step);

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        ++sync->readyCount;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->destroyStart; });
    }

    std::snprintf(step, sizeof(step), "hammer controller device %d destroy shared context", deviceId);
    aclError ret = aclrtDestroyContext(sharedContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;
    if ((contextDestroyed != nullptr) && (ret == ACL_SUCCESS)) {
        *contextDestroyed = 1U;
    }

    std::snprintf(step, sizeof(step), "hammer controller device %d aclrtGetCurrentContext after destroy", deviceId);
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "hammer controller device %d aclrtSetCurrentContext after destroy", deviceId);
    ret = aclrtSetCurrentContext(sharedContext);
    result->passed = ExpectFailure(ret, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->destroyDone[deviceIndex] = 1U;
    }
    sync->cv.notify_all();
}

CaseStatus RunDestroyWhileTwoWorkersHoldSameContextCase()
{
    const int32_t deviceId = 0;
    bool passed = true;
    RuntimeScope runtime;
    aclrtContext context = nullptr;
    bool contextDestroyed = false;
    DestroySync sync;
    sync.readyTarget = 2;
    std::array<WorkerResult, 2> workerResults;
    std::array<std::thread, 2> workers;
    std::array<bool, 2> workerStarted = {false, false};
    const std::array<const char *, 2> workerNames = {"worker0", "worker1"};

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!SetDevice(&runtime, deviceId, "aclrtSetDevice device 0")) {
            passed = false;
            break;
        }

        const aclError createRet = aclrtCreateContext(&context, deviceId);
        passed = ExpectSuccess(createRet, "aclrtCreateContext device 0 context") && passed;
        if (!passed) {
            break;
        }

        passed = EnsureCurrentContext(context, "main bind shared context before worker destroy case") && passed;
        if (!passed) {
            break;
        }

        for (size_t index = 0; index < workers.size(); ++index) {
            workers[index] = std::thread(DestroyObserverWorker, context, &sync, &workerResults[index], workerNames[index]);
            workerStarted[index] = true;
        }
        WaitWorkersReady(&sync);

        const aclError destroyRet = aclrtDestroyContext(context);
        passed = ExpectSuccess(destroyRet, "aclrtDestroyContext while two workers hold current context") && passed;
        contextDestroyed = (destroyRet == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.destroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after shared context destroy") && passed;
        const aclError setRet = aclrtSetCurrentContext(context);
        passed = ExpectFailure(setRet, "main aclrtSetCurrentContext after shared context destroy") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.destroyFinished = true;
    }
    sync.cv.notify_all();

    for (size_t index = 0; index < workers.size(); ++index) {
        if (workerStarted[index] && workers[index].joinable()) {
            workers[index].join();
            passed = workerResults[index].passed && passed;
        }
    }

    CleanupContext(&context, &contextDestroyed, "cleanup aclrtDestroyContext shared context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunSameDeviceSiblingContextIsolationCase()
{
    const int32_t deviceId = 0;
    bool passed = true;
    RuntimeScope runtime;
    aclrtContext firstContext = nullptr;
    aclrtContext secondContext = nullptr;
    bool firstContextDestroyed = false;
    bool secondContextDestroyed = false;
    IsolationSync sync;
    WorkerResult workerResult;
    std::thread worker;
    bool workerStarted = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!SetDevice(&runtime, deviceId, "aclrtSetDevice device 0 for sibling context case")) {
            passed = false;
            break;
        }

        aclError ret = aclrtCreateContext(&firstContext, deviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext first context on device 0") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtCreateContext(&secondContext, deviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext second context on device 0") && passed;
        if (!passed) {
            break;
        }

        passed = EnsureCurrentContext(firstContext, "main switch to first context before sibling destroy") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(IsolationWorker, secondContext, &sync, &workerResult, "worker device0");
        workerStarted = true;
        WaitWorkerReady(&sync);

        ret = aclrtDestroyContext(firstContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext first context while sibling context is alive") && passed;
        firstContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.firstDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after first context destroy") && passed;
        ret = aclrtSetCurrentContext(firstContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after first context destroy") && passed;

        WaitSurvivorValidated(&sync);
        passed = EnsureCurrentContext(secondContext, "main switch to second context before sibling destroy") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(secondContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext second context while worker still holds it") && passed;
        secondContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.secondDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after second context destroy") && passed;
        ret = aclrtSetCurrentContext(secondContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after second context destroy") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.firstDestroyFinished = true;
        sync.secondDestroyFinished = true;
    }
    sync.cv.notify_all();

    if (workerStarted && worker.joinable()) {
        worker.join();
        passed = workerResult.passed && passed;
    }

    CleanupContext(&secondContext, &secondContextDestroyed, "cleanup aclrtDestroyContext second sibling context", &passed);
    CleanupContext(&firstContext, &firstContextDestroyed, "cleanup aclrtDestroyContext first sibling context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunMultiDeviceIsolationCase()
{
    const int32_t firstDeviceId = 0;
    const int32_t secondDeviceId = 1;
    bool passed = true;
    RuntimeScope runtime;
    aclrtContext firstContext = nullptr;
    aclrtContext secondContext = nullptr;
    bool firstContextDestroyed = false;
    bool secondContextDestroyed = false;
    IsolationSync sync;
    WorkerResult workerResult;
    std::thread worker;
    bool workerStarted = false;
    uint32_t deviceCount = 0;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount < 2) {
            INFO_LOG("skip multi-device case because available device count=%u", deviceCount);
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, firstDeviceId, "aclrtSetDevice device 0 for multi-device case")) {
            passed = false;
            break;
        }

        aclError ret = aclrtCreateContext(&firstContext, firstDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext context on device 0") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, secondDeviceId, "aclrtSetDevice device 1 for multi-device case")) {
            passed = false;
            break;
        }

        ret = aclrtCreateContext(&secondContext, secondDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext context on device 1") && passed;
        if (!passed) {
            break;
        }

        passed = EnsureCurrentContext(firstContext, "main switch to device 0 context before destroy") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(IsolationWorker, secondContext, &sync, &workerResult, "worker device1");
        workerStarted = true;
        WaitWorkerReady(&sync);

        ret = aclrtDestroyContext(firstContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext device 0 context while device 1 context is alive") && passed;
        firstContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.firstDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after device 0 context destroy") && passed;
        ret = aclrtSetCurrentContext(firstContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after device 0 context destroy") && passed;

        WaitSurvivorValidated(&sync);
        passed = EnsureCurrentContext(secondContext, "main switch to device 1 context before destroy") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(secondContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext device 1 context while worker still holds it") && passed;
        secondContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.secondDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after device 1 context destroy") && passed;
        ret = aclrtSetCurrentContext(secondContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after device 1 context destroy") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.firstDestroyFinished = true;
        sync.secondDestroyFinished = true;
    }
    sync.cv.notify_all();

    if (workerStarted && worker.joinable()) {
        worker.join();
        passed = workerResult.passed && passed;
    }

    CleanupContext(&secondContext, &secondContextDestroyed, "cleanup aclrtDestroyContext device 1 context", &passed);
    CleanupContext(&firstContext, &firstContextDestroyed, "cleanup aclrtDestroyContext device 0 context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunAllDevicesSiblingContextIsolationStressCase()
{
    bool passed = true;
    bool needAbortSync = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    size_t stressDeviceCount = 0;
    std::vector<int32_t> deviceIds;
    std::vector<aclrtContext> firstContexts;
    std::vector<aclrtContext> secondContexts;
    std::vector<uint8_t> firstDestroyed;
    std::vector<uint8_t> secondDestroyed;
    std::vector<std::thread> workers;
    std::vector<std::thread> controllers;
    std::vector<WorkerResult> workerResults;
    std::vector<WorkerResult> controllerResults;
    AllDeviceIsolationSync sync;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        stressDeviceCount = std::min<size_t>(static_cast<size_t>(deviceCount), static_cast<size_t>(kStressDeviceLimit));
        if (stressDeviceCount == 0U) {
            INFO_LOG("skip all-device sibling stress because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        INFO_LOG("all-device sibling stress uses %zu devices", stressDeviceCount);
        deviceIds.resize(stressDeviceCount);
        firstContexts.assign(stressDeviceCount, nullptr);
        secondContexts.assign(stressDeviceCount, nullptr);
        firstDestroyed.assign(stressDeviceCount, 0U);
        secondDestroyed.assign(stressDeviceCount, 0U);
        sync.readyTarget = stressDeviceCount * 2U;
        sync.survivorValidatedTarget = stressDeviceCount;
        sync.secondDestroyDone.assign(stressDeviceCount, 0U);
        workerResults.resize(stressDeviceCount);
        controllerResults.resize(stressDeviceCount);

        for (size_t index = 0; index < stressDeviceCount; ++index) {
            deviceIds[index] = static_cast<int32_t>(index);
            char step[128] = {0};
            std::snprintf(step, sizeof(step), "aclrtSetDevice device %d for all-device sibling stress", deviceIds[index]);
            if (!SetDevice(&runtime, deviceIds[index], step)) {
                passed = false;
                break;
            }

            std::snprintf(step, sizeof(step), "aclrtCreateContext first context on device %d for all-device sibling stress",
                deviceIds[index]);
            aclError ret = aclrtCreateContext(&firstContexts[index], deviceIds[index]);
            passed = ExpectSuccess(ret, step) && passed;
            if (!passed) {
                break;
            }

            std::snprintf(step, sizeof(step), "aclrtCreateContext second context on device %d for all-device sibling stress",
                deviceIds[index]);
            ret = aclrtCreateContext(&secondContexts[index], deviceIds[index]);
            passed = ExpectSuccess(ret, step) && passed;
            if (!passed) {
                break;
            }
        }

        if (!passed) {
            break;
        }

        workers.reserve(stressDeviceCount);
        controllers.reserve(stressDeviceCount);
        for (size_t index = 0; index < stressDeviceCount; ++index) {
            workers.emplace_back(AllDeviceIsolationWorker, index, deviceIds[index], secondContexts[index], &sync,
                &workerResults[index]);
            controllers.emplace_back(AllDeviceIsolationController, index, deviceIds[index], firstContexts[index],
                secondContexts[index], &firstDestroyed[index], &secondDestroyed[index], &sync, &controllerResults[index]);
        }

        WaitAllDeviceReady(&sync);
        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.firstDestroyStart = true;
        }
        sync.cv.notify_all();

        WaitAllDeviceSurvivorValidated(&sync);
        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.secondDestroyStart = true;
        }
        sync.cv.notify_all();
        needAbortSync = false;
    } while (false);

    if (needAbortSync) {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.firstDestroyStart = true;
        sync.secondDestroyStart = true;
        for (size_t index = 0; index < sync.secondDestroyDone.size(); ++index) {
            sync.secondDestroyDone[index] = 1U;
        }
        sync.cv.notify_all();
    }

    for (auto &controller : controllers) {
        if (controller.joinable()) {
            controller.join();
        }
    }
    for (auto &worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    for (size_t index = 0; index < controllerResults.size(); ++index) {
        passed = controllerResults[index].passed && passed;
    }
    for (size_t index = 0; index < workerResults.size(); ++index) {
        passed = workerResults[index].passed && passed;
    }

    for (size_t index = 0; index < deviceIds.size(); ++index) {
        char step[128] = {0};
        if (index < secondContexts.size()) {
            std::snprintf(step, sizeof(step), "cleanup aclrtDestroyContext second stress context on device %d",
                deviceIds[index]);
            CleanupContext(&secondContexts[index], &secondDestroyed[index], step, &passed);
        }
        if (index < firstContexts.size()) {
            std::snprintf(step, sizeof(step), "cleanup aclrtDestroyContext first stress context on device %d",
                deviceIds[index]);
            CleanupContext(&firstContexts[index], &firstDestroyed[index], step, &passed);
        }
    }

    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunAllDevicesSharedContextHammerCase()
{
    bool passed = true;
    bool needAbortSync = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    size_t stressDeviceCount = 0;
    std::vector<int32_t> deviceIds;
    std::vector<aclrtContext> contexts;
    std::vector<uint8_t> contextDestroyed;
    std::vector<std::thread> workers;
    std::vector<std::thread> controllers;
    std::vector<WorkerResult> workerResults;
    std::vector<WorkerResult> controllerResults;
    AllDeviceHammerSync sync;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        stressDeviceCount = std::min<size_t>(static_cast<size_t>(deviceCount), static_cast<size_t>(kStressDeviceLimit));
        if (stressDeviceCount == 0U) {
            INFO_LOG("skip all-device hammer stress because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        INFO_LOG("all-device hammer stress uses %zu devices x %zu workers", stressDeviceCount, kHammerWorkersPerDevice);
        deviceIds.resize(stressDeviceCount);
        contexts.assign(stressDeviceCount, nullptr);
        contextDestroyed.assign(stressDeviceCount, 0U);
        sync.readyTarget = stressDeviceCount * (kHammerWorkersPerDevice + 1U);
        sync.destroyDone.assign(stressDeviceCount, 0U);
        workerResults.resize(stressDeviceCount * kHammerWorkersPerDevice);
        controllerResults.resize(stressDeviceCount);

        for (size_t index = 0; index < stressDeviceCount; ++index) {
            deviceIds[index] = static_cast<int32_t>(index);
            char step[128] = {0};
            std::snprintf(step, sizeof(step), "aclrtSetDevice device %d for all-device hammer stress", deviceIds[index]);
            if (!SetDevice(&runtime, deviceIds[index], step)) {
                passed = false;
                break;
            }

            std::snprintf(step, sizeof(step), "aclrtCreateContext shared context on device %d for all-device hammer stress",
                deviceIds[index]);
            const aclError ret = aclrtCreateContext(&contexts[index], deviceIds[index]);
            passed = ExpectSuccess(ret, step) && passed;
            if (!passed) {
                break;
            }
        }

        if (!passed) {
            break;
        }

        controllers.reserve(stressDeviceCount);
        workers.reserve(stressDeviceCount * kHammerWorkersPerDevice);
        for (size_t index = 0; index < stressDeviceCount; ++index) {
            controllers.emplace_back(AllDeviceHammerController, index, deviceIds[index], contexts[index],
                &contextDestroyed[index], &sync, &controllerResults[index]);
            for (size_t workerIndex = 0; workerIndex < kHammerWorkersPerDevice; ++workerIndex) {
                const size_t resultIndex = (index * kHammerWorkersPerDevice) + workerIndex;
                workers.emplace_back(AllDeviceHammerWorker, index, deviceIds[index], workerIndex, contexts[index], &sync,
                    &workerResults[resultIndex]);
            }
        }

        WaitAllHammerReady(&sync);
        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.destroyStart = true;
        }
        sync.cv.notify_all();
        needAbortSync = false;
    } while (false);

    if (needAbortSync) {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.destroyStart = true;
        for (size_t index = 0; index < sync.destroyDone.size(); ++index) {
            sync.destroyDone[index] = 1U;
        }
        sync.cv.notify_all();
    }

    for (auto &controller : controllers) {
        if (controller.joinable()) {
            controller.join();
        }
    }
    for (auto &worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    for (size_t index = 0; index < controllerResults.size(); ++index) {
        passed = controllerResults[index].passed && passed;
    }
    for (size_t index = 0; index < workerResults.size(); ++index) {
        passed = workerResults[index].passed && passed;
    }

    for (size_t index = 0; index < contexts.size(); ++index) {
        char step[128] = {0};
        std::snprintf(step, sizeof(step), "cleanup aclrtDestroyContext hammer context on device %d", deviceIds[index]);
        CleanupContext(&contexts[index], &contextDestroyed[index], step, &passed);
    }

    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}
}

int main()
{
    struct CaseEntry {
        const char *name;
        CaseStatus (*func)();
    };

    const std::array<CaseEntry, 5> cases = {{
        {"destroy shared context while two workers hold it", RunDestroyWhileTwoWorkersHoldSameContextCase},
        {"destroy one sibling context while another stays alive on same device", RunSameDeviceSiblingContextIsolationCase},
        {"destroy one device context while another device context stays alive", RunMultiDeviceIsolationCase},
        {"stress all devices sibling context isolation", RunAllDevicesSiblingContextIsolationStressCase},
        {"stress all devices shared context hammer", RunAllDevicesSharedContextHammerCase},
    }};

    size_t passedCount = 0;
    size_t failedCount = 0;
    size_t skippedCount = 0;
    std::array<const char *, cases.size()> caseNames = {};
    std::array<CaseStatus, cases.size()> caseResults = {};
    for (size_t index = 0; index < cases.size(); ++index) {
        const auto &testCase = cases[index];
        caseNames[index] = testCase.name;

        INFO_LOG("========== CASE START: %s ==========", testCase.name);
        const CaseStatus status = RunCaseIsolated(testCase.name, testCase.func);
        caseResults[index] = status;
        INFO_LOG("========== CASE END: %s => %s ==========", testCase.name, ToString(status));
        PrintCaseSummary(testCase.name, status);

        if (status == CaseStatus::kPassed) {
            ++passedCount;
        } else if (status == CaseStatus::kSkipped) {
            ++skippedCount;
        } else {
            ++failedCount;
        }
    }

    PrintOverallSummary(caseNames, caseResults, passedCount, skippedCount, failedCount);
    return failedCount == 0 ? 0 : 1;
}
