/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdint>
#include <condition_variable>
#include <mutex>
#include <thread>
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
    bool deviceNeedsCleanup = false;
    int32_t deviceId = 0;
};

struct IsolationSync {
    std::mutex mutex;
    std::condition_variable cv;
    bool workerReady = false;
    bool firstDestroyFinished = false;
    bool survivorValidated = false;
    bool secondDestroyFinished = false;
};

struct DestroySync {
    std::mutex mutex;
    std::condition_variable cv;
    size_t readyCount = 0;
    size_t readyTarget = 0;
    bool destroyFinished = false;
};

struct SharedDestroySync {
    std::mutex mutex;
    std::condition_variable cv;
    bool workerReady = false;
    bool destroyFinished = false;
    bool workerObservedInvalid = false;
};

struct InvalidationSync {
    std::mutex mutex;
    std::condition_variable cv;
    bool workerReady = false;
    bool actionFinished = false;
    bool workerObservedInvalid = false;
};

struct WorkerResult {
    bool passed = true;
};

constexpr int32_t kSingleDeviceId = 0;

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

bool QueryDeviceCount(uint32_t * const count)
{
    const aclError ret = aclrtGetDeviceCount(count);
    if (!ExpectSuccess(ret, "aclrtGetDeviceCount")) {
        return false;
    }

    INFO_LOG("device count=%u", *count);
    return true;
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

    runtime->deviceId = deviceId;
    runtime->deviceNeedsCleanup = true;
    return true;
}

bool CaptureCurrentContext(aclrtContext * const context, const char * const step)
{
    *context = nullptr;
    const aclError ret = aclrtGetCurrentContext(context);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("%s failed, ret=%d", step, static_cast<int32_t>(ret));
        return false;
    }

    if (*context == nullptr) {
        ERROR_LOG("%s returned null context", step);
        return false;
    }

    INFO_LOG("%s success, current context=%p", step, *context);
    return true;
}

bool ExpectCurrentContext(const aclrtContext expectedCtx, const char * const step)
{
    aclrtContext currentCtx = nullptr;
    const aclError ret = aclrtGetCurrentContext(&currentCtx);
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
    const aclError ret = aclrtGetCurrentContext(&currentCtx);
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

bool ExpectSameHandle(const aclrtContext expectedCtx, const aclrtContext actualCtx, const char * const step)
{
    if (expectedCtx != actualCtx) {
        ERROR_LOG("%s handle check failed, expected=%p, actual=%p", step, expectedCtx, actualCtx);
        return false;
    }

    INFO_LOG("%s success, handle=%p", step, actualCtx);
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

bool SmokeStreamLifecycle(const char * const owner)
{
    bool passed = true;
    aclrtStream stream = nullptr;
    char step[128] = {0};

    std::snprintf(step, sizeof(step), "%s aclrtCreateStream", owner);
    aclError ret = aclrtCreateStream(&stream);
    passed = ExpectSuccess(ret, step) && passed;
    if (ret != ACL_SUCCESS) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtSynchronizeStream", owner);
    ret = aclrtSynchronizeStream(stream);
    passed = ExpectSuccess(ret, step) && passed;

    std::snprintf(step, sizeof(step), "%s aclrtDestroyStream", owner);
    ret = aclrtDestroyStream(stream);
    passed = ExpectSuccess(ret, step) && passed;
    return passed;
}

bool ExpectRecordedEventComplete(const aclrtEvent event, const char * const step)
{
    aclrtEventRecordedStatus status = ACL_EVENT_RECORDED_STATUS_NOT_READY;
    const aclError ret = aclrtQueryEventStatus(event, &status);
    if ((ret != ACL_SUCCESS) || (status != ACL_EVENT_RECORDED_STATUS_COMPLETE)) {
        ERROR_LOG("%s event status check failed, ret=%d, status=%d", step, static_cast<int32_t>(ret),
            static_cast<int32_t>(status));
        return false;
    }

    INFO_LOG("%s success, status=%d", step, static_cast<int32_t>(status));
    return true;
}

bool PrepareCompletedEvent(const char * const owner, aclrtStream * const stream, aclrtEvent * const event)
{
    bool passed = true;
    char step[160] = {0};

    *stream = nullptr;
    *event = nullptr;

    std::snprintf(step, sizeof(step), "%s aclrtCreateStream", owner);
    aclError ret = aclrtCreateStream(stream);
    passed = ExpectSuccess(ret, step) && passed;
    if (ret != ACL_SUCCESS) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtCreateEvent", owner);
    ret = aclrtCreateEvent(event);
    passed = ExpectSuccess(ret, step) && passed;
    if (ret != ACL_SUCCESS) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtRecordEvent", owner);
    ret = aclrtRecordEvent(*event, *stream);
    passed = ExpectSuccess(ret, step) && passed;
    if (ret != ACL_SUCCESS) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtSynchronizeEvent", owner);
    ret = aclrtSynchronizeEvent(*event);
    passed = ExpectSuccess(ret, step) && passed;
    if (ret != ACL_SUCCESS) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtQueryEventStatus complete", owner);
    passed = ExpectRecordedEventComplete(*event, step) && passed;
    return passed;
}

bool ExpectEventInvalidAfterContextLoss(const aclrtEvent event, const char * const owner)
{
    bool passed = true;
    char step[160] = {0};
    aclrtEventRecordedStatus status = ACL_EVENT_RECORDED_STATUS_NOT_READY;

    std::snprintf(step, sizeof(step), "%s aclrtQueryEventStatus after context loss", owner);
    aclError ret = aclrtQueryEventStatus(event, &status);
    passed = ExpectFailure(ret, step) && passed;

    std::snprintf(step, sizeof(step), "%s aclrtSynchronizeEvent after context loss", owner);
    ret = aclrtSynchronizeEvent(event);
    passed = ExpectFailure(ret, step) && passed;
    return passed;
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

void CleanupStream(aclrtStream * const stream, bool * const destroyed, const char * const step, bool * const passed)
{
    if ((stream == nullptr) || (*stream == nullptr) || ((destroyed != nullptr) && *destroyed)) {
        return;
    }

    const aclError ret = aclrtDestroyStream(*stream);
    *passed = ExpectSuccess(ret, step) && *passed;
    if ((destroyed != nullptr) && (ret == ACL_SUCCESS)) {
        *destroyed = true;
    }
}

void CleanupEventBestEffort(aclrtEvent * const event, bool * const destroyed, const char * const step)
{
    if ((event == nullptr) || (*event == nullptr) || ((destroyed != nullptr) && *destroyed)) {
        return;
    }

    const aclError ret = aclrtDestroyEvent(*event);
    if (ret == ACL_SUCCESS) {
        INFO_LOG("%s success", step);
        if (destroyed != nullptr) {
            *destroyed = true;
        }
    } else {
        INFO_LOG("%s best effort cleanup skipped, ret=%d", step, static_cast<int32_t>(ret));
    }
}

void CleanupRuntime(RuntimeScope * const runtime, bool * const passed)
{
    if (runtime->deviceNeedsCleanup) {
        char step[96] = {0};
        std::snprintf(step, sizeof(step), "aclrtResetDeviceForce device %d", runtime->deviceId);
        const aclError ret = aclrtResetDeviceForce(runtime->deviceId);
        *passed = ExpectSuccess(ret, step) && *passed;
        runtime->deviceNeedsCleanup = false;
    }

    if (!runtime->initialized) {
        return;
    }

    const aclError ret = aclFinalize();
    *passed = ExpectSuccess(ret, "aclFinalize") && *passed;
    runtime->initialized = false;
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

void WaitSharedWorkerReady(SharedDestroySync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->workerReady; });
}

void WaitWorkerObservedInvalid(SharedDestroySync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->workerObservedInvalid; });
}

void WaitWorkersReady(DestroySync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->readyCount >= sync->readyTarget; });
}

void WaitInvalidationWorkerReady(InvalidationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->workerReady; });
}

void WaitInvalidationWorkerObservedInvalid(InvalidationSync * const sync)
{
    std::unique_lock<std::mutex> lock(sync->mutex);
    sync->cv.wait(lock, [sync]() { return sync->workerObservedInvalid; });
}

void SameDeviceIsolationWorker(aclrtContext survivorContext, IsolationSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    result->passed = EnsureCurrentContext(survivorContext, "worker bind survivor context before first destroy");

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerReady = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->firstDestroyFinished; });
    }

    std::snprintf(step, sizeof(step), "worker aclrtGetCurrentContext after sibling destroy");
    result->passed = ExpectCurrentContext(survivorContext, step) && result->passed;

    std::snprintf(step, sizeof(step), "worker aclrtSetCurrentContext after sibling destroy");
    aclError ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectSuccess(ret, step) && result->passed;

    result->passed = SmokeStreamLifecycle("worker survivor context after sibling destroy") && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->survivorValidated = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->secondDestroyFinished; });
    }

    std::snprintf(step, sizeof(step), "worker aclrtGetCurrentContext after survivor destroy");
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "worker aclrtSetCurrentContext after survivor destroy");
    ret = aclrtSetCurrentContext(survivorContext);
    result->passed = ExpectFailure(ret, step) && result->passed;
}

void SharedContextDestroyWorker(aclrtContext sharedContext, SharedDestroySync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    result->passed = EnsureCurrentContext(sharedContext, "worker bind shared explicit context before destroy");
    result->passed = SmokeStreamLifecycle("worker shared explicit context before destroy") && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerReady = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->destroyFinished; });
    }

    std::snprintf(step, sizeof(step), "worker aclrtGetCurrentContext after shared context destroy");
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "worker aclrtSetCurrentContext after shared context destroy");
    aclError ret = aclrtSetCurrentContext(sharedContext);
    result->passed = ExpectFailure(ret, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerObservedInvalid = true;
    }
    sync->cv.notify_all();
}

void SharedContextForceResetWorker(aclrtContext sharedContext, InvalidationSync * const sync, WorkerResult * const result)
{
    char step[160] = {0};
    result->passed = EnsureCurrentContext(sharedContext, "worker bind shared explicit context before force reset");
    result->passed = SmokeStreamLifecycle("worker shared explicit context before force reset") && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerReady = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->actionFinished; });
    }

    std::snprintf(step, sizeof(step), "worker aclrtGetCurrentContext after shared explicit force reset");
    result->passed = ExpectNoCurrentContext(step) && result->passed;

    std::snprintf(step, sizeof(step), "worker aclrtSetCurrentContext after shared explicit force reset");
    aclError ret = aclrtSetCurrentContext(sharedContext);
    result->passed = ExpectFailure(ret, step) && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerObservedInvalid = true;
    }
    sync->cv.notify_all();
}

void PrimaryContextForceResetWorker(aclrtContext expectedPrimary, InvalidationSync * const sync, WorkerResult * const result)
{
    result->passed = ExpectSuccess(aclrtSetDevice(kSingleDeviceId), "worker aclrtSetDevice device 0 for primary reset");
    aclrtContext workerPrimary = nullptr;
    result->passed = CaptureCurrentContext(&workerPrimary, "worker capture primary context before force reset") &&
        result->passed;
    result->passed = ExpectSameHandle(expectedPrimary, workerPrimary, "worker primary context handle before force reset")
        && result->passed;
    result->passed = SmokeStreamLifecycle("worker primary context before force reset") && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerReady = true;
    }
    sync->cv.notify_all();

    {
        std::unique_lock<std::mutex> lock(sync->mutex);
        sync->cv.wait(lock, [sync]() { return sync->actionFinished; });
    }

    result->passed = ExpectNoCurrentContext("worker aclrtGetCurrentContext after primary force reset") && result->passed;
    const aclError ret = aclrtSetCurrentContext(expectedPrimary);
    result->passed = ExpectFailure(ret, "worker aclrtSetCurrentContext with reset primary handle") && result->passed;

    {
        std::lock_guard<std::mutex> lock(sync->mutex);
        sync->workerObservedInvalid = true;
    }
    sync->cv.notify_all();
}

void DestroyObserverWorker(aclrtContext context, DestroySync * const sync, WorkerResult * const result,
    const char * const workerName)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "%s aclrtSetCurrentContext before destroy", workerName);
    result->passed = EnsureCurrentContext(context, step);
    result->passed = SmokeStreamLifecycle(workerName) && result->passed;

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

CaseStatus RunPrimaryContextForceResetReinitCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip primary context force reset case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for primary reset case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before force reset") && passed;
        passed = SmokeStreamLifecycle("primary context before force reset") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce on primary context") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after primary force reset") && passed;

        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset primary handle") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after primary force reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after reinit") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter, "primary context handle after reinit") && passed;
        passed = SmokeStreamLifecycle("primary context after force reset and reinit") && passed;
    } while (false);

    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunExplicitContextForceResetRequiresDestroyCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip explicit context force reset case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for explicit reset case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before explicit reset") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context on device 0") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(explicitContext, "explicit context becomes current after create") && passed;
        passed = SmokeStreamLifecycle("explicit context before force reset") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while explicit context is current") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after explicit force reset") && passed;

        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset explicit context") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext after explicit context force reset") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after explicit reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after explicit reset") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter, "primary context handle after explicit reset") && passed;
        passed = SmokeStreamLifecycle("primary context after explicit reset") && passed;
    } while (false);

    CleanupContext(&explicitContext, &explicitDestroyed, "cleanup aclrtDestroyContext explicit context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunSameDeviceSiblingContextIsolationCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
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
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip same-device sibling isolation case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for sibling isolation case")) {
            passed = false;
            break;
        }

        aclError ret = aclrtCreateContext(&firstContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext first explicit context on device 0") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtCreateContext(&secondContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext second explicit context on device 0") && passed;
        if (!passed) {
            break;
        }

        passed = EnsureCurrentContext(firstContext, "main bind first explicit context before sibling destroy") && passed;
        passed = SmokeStreamLifecycle("main first explicit context before sibling destroy") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(SameDeviceIsolationWorker, secondContext, &sync, &workerResult);
        workerStarted = true;
        WaitWorkerReady(&sync);

        ret = aclrtDestroyContext(firstContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext first explicit context while sibling survives") && passed;
        firstContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.firstDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after first sibling destroy") && passed;
        ret = aclrtSetCurrentContext(firstContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after first sibling destroy") && passed;
        if (!passed) {
            break;
        }

        WaitSurvivorValidated(&sync);
        passed = EnsureCurrentContext(secondContext, "main bind second explicit context before destroy") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(secondContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext second explicit context after survivor validation") && passed;
        secondContextDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.secondDestroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after second sibling destroy") && passed;
        ret = aclrtSetCurrentContext(secondContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after second sibling destroy") && passed;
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

CaseStatus RunSharedExplicitContextCrossThreadDestroyCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext sharedContext = nullptr;
    bool sharedDestroyed = false;
    SharedDestroySync sync;
    WorkerResult workerResult;
    std::thread worker;
    bool workerStarted = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip shared explicit context cross-thread destroy case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for shared explicit destroy case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before shared explicit destroy") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&sharedContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext shared explicit context on device 0") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(sharedContext, "shared explicit context becomes current after create") && passed;
        passed = SmokeStreamLifecycle("main shared explicit context before cross-thread destroy") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(SharedContextDestroyWorker, sharedContext, &sync, &workerResult);
        workerStarted = true;
        WaitSharedWorkerReady(&sync);

        ret = aclrtDestroyContext(sharedContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext shared explicit context while worker still binds it") && passed;
        sharedDestroyed = (ret == ACL_SUCCESS);

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.destroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after shared explicit destroy") && passed;
        ret = aclrtSetCurrentContext(sharedContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after shared explicit destroy") && passed;
        if (!passed) {
            break;
        }

        WaitWorkerObservedInvalid(&sync);

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after shared explicit destroy")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after shared explicit destroy") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter, "primary context handle after shared explicit destroy") && passed;
        passed = SmokeStreamLifecycle("primary context after shared explicit destroy") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.destroyFinished = true;
    }
    sync.cv.notify_all();

    if (workerStarted && worker.joinable()) {
        worker.join();
        passed = workerResult.passed && passed;
    }

    CleanupContext(&sharedContext, &sharedDestroyed, "cleanup aclrtDestroyContext shared explicit context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunSharedExplicitContextDestroyWithTwoWorkersCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext sharedContext = nullptr;
    bool sharedDestroyed = false;
    DestroySync sync;
    sync.readyTarget = 2U;
    std::array<WorkerResult, 2> workerResults = {};
    std::array<std::thread, 2> workers = {};
    std::array<bool, 2> workerStarted = {false, false};
    const std::array<const char *, 2> workerNames = {"worker0 shared context", "worker1 shared context"};

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip shared explicit context two-worker destroy case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for shared explicit two-worker destroy")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore,
            "capture primary context before shared explicit two-worker destroy") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&sharedContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext shared explicit context for two-worker destroy") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(sharedContext, "shared explicit context becomes current before two-worker destroy")
            && passed;
        passed = SmokeStreamLifecycle("main shared explicit context before two-worker destroy") && passed;
        if (!passed) {
            break;
        }

        for (size_t index = 0; index < workers.size(); ++index) {
            workers[index] = std::thread(DestroyObserverWorker, sharedContext, &sync, &workerResults[index],
                workerNames[index]);
            workerStarted[index] = true;
        }
        WaitWorkersReady(&sync);

        ret = aclrtDestroyContext(sharedContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext shared explicit context while two workers still bind it") &&
            passed;
        sharedDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.destroyFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after shared explicit two-worker destroy") &&
            passed;
        ret = aclrtSetCurrentContext(sharedContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after shared explicit two-worker destroy") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after shared explicit two-worker destroy")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter,
            "capture primary context after shared explicit two-worker destroy") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after shared explicit two-worker destroy") && passed;
        passed = SmokeStreamLifecycle("primary context after shared explicit two-worker destroy") && passed;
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

    CleanupContext(&sharedContext, &sharedDestroyed, "cleanup aclrtDestroyContext shared explicit two-worker destroy",
        &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunSharedExplicitContextCrossThreadForceResetCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext sharedContext = nullptr;
    bool sharedDestroyed = false;
    InvalidationSync sync;
    WorkerResult workerResult;
    std::thread worker;
    bool workerStarted = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip shared explicit context cross-thread force reset case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for shared explicit force reset case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before shared explicit force reset")
            && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&sharedContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext shared explicit context for cross-thread force reset") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(sharedContext, "shared explicit context becomes current before force reset") &&
            passed;
        passed = SmokeStreamLifecycle("main shared explicit context before cross-thread force reset") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(SharedContextForceResetWorker, sharedContext, &sync, &workerResult);
        workerStarted = true;
        WaitInvalidationWorkerReady(&sync);

        ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while shared explicit context is bound across threads") &&
            passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.actionFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after shared explicit force reset") && passed;
        ret = aclrtSetCurrentContext(sharedContext);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext after shared explicit force reset") && passed;
        if (!passed) {
            break;
        }

        WaitInvalidationWorkerObservedInvalid(&sync);

        ret = aclrtDestroyContext(sharedContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext shared explicit context after cross-thread force reset") &&
            passed;
        sharedDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after shared explicit force reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after shared explicit force reset") &&
            passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after shared explicit force reset") && passed;
        passed = SmokeStreamLifecycle("primary context after shared explicit force reset") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.actionFinished = true;
    }
    sync.cv.notify_all();

    if (workerStarted && worker.joinable()) {
        worker.join();
        passed = workerResult.passed && passed;
    }

    CleanupContext(&sharedContext, &sharedDestroyed,
        "cleanup aclrtDestroyContext shared explicit context after force reset", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunExplicitContextDestroyInvalidatesEventCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;
    aclrtStream stream = nullptr;
    bool streamDestroyed = false;
    aclrtEvent event = nullptr;
    bool eventDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip explicit context destroy invalidates event case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for explicit destroy invalidates event")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before explicit destroy invalidates event")
            && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for event destroy case") && passed;
        if (!passed) {
            break;
        }

        passed = PrepareCompletedEvent("explicit context event before destroy", &stream, &event) && passed;
        if (!passed) {
            break;
        }

        CleanupStream(&stream, &streamDestroyed, "aclrtDestroyStream before explicit context destroy", &passed);
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext while event handle survives") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after explicit context destroy with event survivor") &&
            passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with destroyed explicit context handle") && passed;
        passed = ExpectEventInvalidAfterContextLoss(event, "event after explicit context destroy") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after explicit destroy invalidates event")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after explicit destroy invalidates event")
            && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after explicit destroy invalidates event") && passed;
        passed = SmokeStreamLifecycle("primary context after explicit destroy invalidates event") && passed;
    } while (false);

    CleanupEventBestEffort(&event, &eventDestroyed, "cleanup aclrtDestroyEvent after explicit context destroy");
    CleanupStream(&stream, &streamDestroyed, "cleanup aclrtDestroyStream explicit destroy invalidates event", &passed);
    CleanupContext(&explicitContext, &explicitDestroyed,
        "cleanup aclrtDestroyContext explicit destroy invalidates event", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunInactiveExplicitContextDestroyKeepsPrimaryUsableCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip inactive explicit context destroy case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for inactive explicit destroy case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before inactive explicit destroy") &&
            passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for inactive destroy case") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(explicitContext, "explicit context becomes current before inactive destroy") &&
            passed;
        passed = SmokeStreamLifecycle("explicit context before inactive destroy") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectSuccess(ret, "aclrtSetCurrentContext switch back to primary before inactive destroy") && passed;
        passed = ExpectCurrentContext(primaryBefore, "primary context restored before inactive destroy") && passed;
        passed = SmokeStreamLifecycle("primary context before inactive explicit destroy") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext inactive explicit context while primary remains current") &&
            passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        passed = ExpectCurrentContext(primaryBefore, "primary context survives inactive explicit destroy") && passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext after inactive explicit destroy") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after inactive explicit destroy")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after inactive explicit destroy") &&
            passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after inactive explicit destroy") && passed;
        passed = SmokeStreamLifecycle("primary context after inactive explicit destroy") && passed;
    } while (false);

    CleanupContext(&explicitContext, &explicitDestroyed, "cleanup aclrtDestroyContext inactive explicit context",
        &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunExplicitContextForceResetInvalidatesEventCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;
    aclrtStream stream = nullptr;
    bool streamDestroyed = false;
    aclrtEvent event = nullptr;
    bool eventDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip explicit context force reset invalidates event case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId,
            "aclrtSetDevice device 0 for explicit force reset invalidates event")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore,
            "capture primary context before explicit force reset invalidates event") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for event force reset case") && passed;
        if (!passed) {
            break;
        }

        passed = PrepareCompletedEvent("explicit context event before force reset", &stream, &event) && passed;
        if (!passed) {
            break;
        }

        CleanupStream(&stream, &streamDestroyed, "aclrtDestroyStream before explicit context force reset", &passed);
        if (!passed) {
            break;
        }

        ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while event handle survives explicit context") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after explicit context force reset with event survivor")
            && passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset explicit context handle in event case") && passed;
        passed = ExpectEventInvalidAfterContextLoss(event, "event after explicit context force reset") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext explicit context after event force reset") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId,
            "aclrtSetDevice device 0 after explicit force reset invalidates event")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter,
            "capture primary context after explicit force reset invalidates event") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after explicit force reset invalidates event") && passed;
        passed = SmokeStreamLifecycle("primary context after explicit force reset invalidates event") && passed;
    } while (false);

    CleanupEventBestEffort(&event, &eventDestroyed, "cleanup aclrtDestroyEvent after explicit force reset");
    CleanupStream(&stream, &streamDestroyed, "cleanup aclrtDestroyStream explicit force reset invalidates event",
        &passed);
    CleanupContext(&explicitContext, &explicitDestroyed,
        "cleanup aclrtDestroyContext explicit force reset invalidates event", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunInactiveExplicitContextForceResetRequiresDestroyCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip inactive explicit context force reset case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId,
            "aclrtSetDevice device 0 for inactive explicit force reset case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore,
            "capture primary context before inactive explicit force reset") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for inactive force reset case") && passed;
        if (!passed) {
            break;
        }

        passed = ExpectCurrentContext(explicitContext, "explicit context becomes current before inactive force reset")
            && passed;
        passed = SmokeStreamLifecycle("explicit context before inactive force reset") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectSuccess(ret, "aclrtSetCurrentContext switch back to primary before inactive force reset") &&
            passed;
        passed = ExpectCurrentContext(primaryBefore, "primary context restored before inactive force reset") && passed;
        passed = SmokeStreamLifecycle("primary context before inactive explicit force reset") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while explicit context is inactive") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after inactive explicit force reset") && passed;
        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset primary handle after inactive force reset") &&
            passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset explicit handle after inactive force reset") &&
            passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext inactive explicit context after force reset") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after inactive explicit force reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter,
            "capture primary context after inactive explicit force reset") && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after inactive explicit force reset") && passed;
        passed = SmokeStreamLifecycle("primary context after inactive explicit force reset") && passed;
    } while (false);

    CleanupContext(&explicitContext, &explicitDestroyed,
        "cleanup aclrtDestroyContext inactive explicit force reset", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunPrimaryContextCrossThreadForceResetCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    InvalidationSync sync;
    WorkerResult workerResult;
    std::thread worker;
    bool workerStarted = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip primary context cross-thread force reset case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for primary cross-thread force reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before cross-thread force reset")
            && passed;
        passed = SmokeStreamLifecycle("main primary context before cross-thread force reset") && passed;
        if (!passed) {
            break;
        }

        worker = std::thread(PrimaryContextForceResetWorker, primaryBefore, &sync, &workerResult);
        workerStarted = true;
        WaitInvalidationWorkerReady(&sync);

        aclError ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce on primary context while worker also binds it") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        {
            std::lock_guard<std::mutex> lock(sync.mutex);
            sync.actionFinished = true;
        }
        sync.cv.notify_all();

        passed = ExpectNoCurrentContext("main aclrtGetCurrentContext after cross-thread primary force reset") && passed;
        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectFailure(ret, "main aclrtSetCurrentContext with reset primary handle after cross-thread reset")
            && passed;
        if (!passed) {
            break;
        }

        WaitInvalidationWorkerObservedInvalid(&sync);

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after cross-thread primary force reset")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after cross-thread force reset") &&
            passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after cross-thread force reset") && passed;
        passed = SmokeStreamLifecycle("primary context after cross-thread force reset") && passed;
    } while (false);

    {
        std::lock_guard<std::mutex> lock(sync.mutex);
        sync.actionFinished = true;
    }
    sync.cv.notify_all();

    if (workerStarted && worker.joinable()) {
        worker.join();
        passed = workerResult.passed && passed;
    }

    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}
}  // namespace

int main()
{
    struct CaseEntry {
        const char *name;
        CaseStatus (*func)();
    };

    const std::array<CaseEntry, 11> cases = {{
        {"primary context force reset and reinit keeps handle", RunPrimaryContextForceResetReinitCase},
        {"explicit context force reset requires destroy and primary stays usable",
            RunExplicitContextForceResetRequiresDestroyCase},
        {"same-device sibling explicit contexts stay isolated during destroy", RunSameDeviceSiblingContextIsolationCase},
        {"shared explicit context destroy invalidates stale cross-thread binding",
            RunSharedExplicitContextCrossThreadDestroyCase},
        {"shared explicit context destroy waits for two worker bindings",
            RunSharedExplicitContextDestroyWithTwoWorkersCase},
        {"shared explicit context force reset invalidates stale cross-thread binding",
            RunSharedExplicitContextCrossThreadForceResetCase},
        {"explicit context destroy invalidates surviving event handle",
            RunExplicitContextDestroyInvalidatesEventCase},
        {"inactive explicit context destroy keeps primary usable",
            RunInactiveExplicitContextDestroyKeepsPrimaryUsableCase},
        {"explicit context force reset invalidates surviving event handle",
            RunExplicitContextForceResetInvalidatesEventCase},
        {"inactive explicit context force reset still requires explicit destroy",
            RunInactiveExplicitContextForceResetRequiresDestroyCase},
        {"primary context cross-thread force reset invalidates stale binding",
            RunPrimaryContextCrossThreadForceResetCase},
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
