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

bool CreateUsableStream(const char * const owner, aclrtStream * const stream)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "%s aclrtCreateStream", owner);
    aclError ret = aclrtCreateStream(stream);
    if (!ExpectSuccess(ret, step)) {
        return false;
    }

    std::snprintf(step, sizeof(step), "%s aclrtSynchronizeStream", owner);
    ret = aclrtSynchronizeStream(*stream);
    return ExpectSuccess(ret, step);
}

bool ExpectStreamInvalidAfterContextLoss(const aclrtStream stream, const char * const owner)
{
    char step[160] = {0};
    std::snprintf(step, sizeof(step), "%s aclrtSynchronizeStream after context loss", owner);
    const aclError ret = aclrtSynchronizeStream(stream);
    return ExpectFailure(ret, step);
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

void CleanupStreamBestEffort(aclrtStream * const stream, bool * const destroyed, const char * const step)
{
    if ((stream == nullptr) || (*stream == nullptr) || ((destroyed != nullptr) && *destroyed)) {
        return;
    }

    const aclError ret = aclrtDestroyStream(*stream);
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

CaseStatus RunExplicitContextDestroyInvalidatesStreamCase()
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

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip explicit context destroy invalidates stream case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for explicit destroy stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before explicit destroy stream case")
            && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for destroy stream case") && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("explicit context stream before destroy", &stream) && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext while stream handle survives") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after explicit destroy stream case") && passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with destroyed explicit context stream case") && passed;
        passed = ExpectStreamInvalidAfterContextLoss(stream, "stream after explicit destroy") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after explicit destroy stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after explicit destroy stream case")
            && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after explicit destroy stream case") && passed;
        passed = SmokeStreamLifecycle("primary context after explicit destroy stream case") && passed;
    } while (false);

    CleanupStreamBestEffort(&stream, &streamDestroyed, "cleanup aclrtDestroyStream explicit destroy stream");
    CleanupContext(&explicitContext, &explicitDestroyed, "cleanup aclrtDestroyContext explicit destroy stream", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunInactiveExplicitContextDestroyInvalidatesStreamCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext explicitContext = nullptr;
    bool explicitDestroyed = false;
    aclrtStream stream = nullptr;
    bool streamDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip inactive explicit destroy invalidates stream case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId,
            "aclrtSetDevice device 0 for inactive explicit destroy stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore,
            "capture primary context before inactive explicit destroy stream case") && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for inactive destroy stream case") && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("inactive explicit context stream before destroy", &stream) && passed;
        if (!passed) {
            break;
        }

        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectSuccess(ret, "aclrtSetCurrentContext back to primary before inactive explicit destroy") &&
            passed;
        passed = ExpectCurrentContext(primaryBefore, "primary remains current before inactive explicit destroy") &&
            passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext inactive explicit context with surviving stream") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        passed = ExpectCurrentContext(primaryBefore, "primary survives inactive explicit destroy stream case") && passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext after inactive explicit destroy stream case") && passed;
        passed = ExpectStreamInvalidAfterContextLoss(stream, "stream after inactive explicit destroy") && passed;
    } while (false);

    CleanupStreamBestEffort(&stream, &streamDestroyed, "cleanup aclrtDestroyStream inactive explicit destroy stream");
    CleanupContext(&explicitContext, &explicitDestroyed,
        "cleanup aclrtDestroyContext inactive explicit destroy stream", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunExplicitContextForceResetInvalidatesStreamCase()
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

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip explicit force reset invalidates stream case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for explicit force reset stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before explicit force reset stream")
            && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtCreateContext(&explicitContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext explicit context for force reset stream case") && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("explicit context stream before force reset", &stream) && passed;
        if (!passed) {
            break;
        }

        ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while explicit stream handle survives") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after explicit force reset stream case") && passed;
        ret = aclrtSetCurrentContext(explicitContext);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset explicit context stream case") && passed;
        passed = ExpectStreamInvalidAfterContextLoss(stream, "stream after explicit force reset") && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(explicitContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext explicit context after force reset stream case") && passed;
        explicitDestroyed = (ret == ACL_SUCCESS);
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after explicit force reset stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after explicit force reset stream")
            && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after explicit force reset stream case") && passed;
        passed = SmokeStreamLifecycle("primary context after explicit force reset stream case") && passed;
    } while (false);

    CleanupStreamBestEffort(&stream, &streamDestroyed, "cleanup aclrtDestroyStream explicit force reset stream");
    CleanupContext(&explicitContext, &explicitDestroyed,
        "cleanup aclrtDestroyContext explicit force reset stream", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunSiblingExplicitDestroyKeepsSurvivorStreamCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext firstContext = nullptr;
    bool firstDestroyed = false;
    aclrtContext secondContext = nullptr;
    bool secondDestroyed = false;
    aclrtStream firstStream = nullptr;
    bool firstStreamDestroyed = false;
    aclrtStream secondStream = nullptr;
    bool secondStreamDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip sibling explicit destroy keeps survivor stream case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for sibling stream case")) {
            passed = false;
            break;
        }

        aclError ret = aclrtCreateContext(&firstContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext first explicit context for sibling stream case") && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("first explicit context stream before sibling destroy", &firstStream) && passed;
        if (!passed) {
            break;
        }

        ret = aclrtCreateContext(&secondContext, kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtCreateContext second explicit context for sibling stream case") && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("second explicit context stream before sibling destroy", &secondStream) && passed;
        if (!passed) {
            break;
        }

        ret = aclrtDestroyContext(firstContext);
        passed = ExpectSuccess(ret, "aclrtDestroyContext first explicit context while sibling stream survives") &&
            passed;
        firstDestroyed = (ret == ACL_SUCCESS);
        passed = ExpectStreamInvalidAfterContextLoss(firstStream, "first stream after sibling explicit destroy") &&
            passed;
        ret = aclrtSynchronizeStream(secondStream);
        passed = ExpectSuccess(ret, "aclrtSynchronizeStream second stream after sibling destroy") && passed;
    } while (false);

    CleanupStreamBestEffort(&secondStream, &secondStreamDestroyed, "cleanup aclrtDestroyStream second sibling stream");
    CleanupContext(&secondContext, &secondDestroyed, "cleanup aclrtDestroyContext second sibling context", &passed);
    CleanupStreamBestEffort(&firstStream, &firstStreamDestroyed, "cleanup aclrtDestroyStream first sibling stream");
    CleanupContext(&firstContext, &firstDestroyed, "cleanup aclrtDestroyContext first sibling context", &passed);
    CleanupRuntime(&runtime, &passed);
    return passed ? CaseStatus::kPassed : CaseStatus::kFailed;
}

CaseStatus RunPrimaryForceResetInvalidatesPrimaryStreamCase()
{
    bool passed = true;
    RuntimeScope runtime;
    uint32_t deviceCount = 0;
    aclrtContext primaryBefore = nullptr;
    aclrtContext primaryAfter = nullptr;
    aclrtStream stream = nullptr;
    bool streamDestroyed = false;

    if (!InitRuntime(&runtime)) {
        return CaseStatus::kFailed;
    }

    do {
        if (!QueryDeviceCount(&deviceCount)) {
            passed = false;
            break;
        }

        if (deviceCount == 0U) {
            INFO_LOG("skip primary force reset invalidates primary stream case because available device count=0");
            CleanupRuntime(&runtime, &passed);
            return passed ? CaseStatus::kSkipped : CaseStatus::kFailed;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 for primary force reset stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryBefore, "capture primary context before primary force reset stream")
            && passed;
        if (!passed) {
            break;
        }

        passed = CreateUsableStream("primary context stream before force reset", &stream) && passed;
        if (!passed) {
            break;
        }

        aclError ret = aclrtResetDeviceForce(kSingleDeviceId);
        passed = ExpectSuccess(ret, "aclrtResetDeviceForce while primary stream handle survives") && passed;
        if (ret == ACL_SUCCESS) {
            runtime.deviceNeedsCleanup = false;
        }
        if (!passed) {
            break;
        }

        passed = ExpectNoCurrentContext("aclrtGetCurrentContext after primary force reset stream case") && passed;
        ret = aclrtSetCurrentContext(primaryBefore);
        passed = ExpectFailure(ret, "aclrtSetCurrentContext with reset primary stream case") && passed;
        passed = ExpectStreamInvalidAfterContextLoss(stream, "stream after primary force reset") && passed;
        if (!passed) {
            break;
        }

        if (!SetDevice(&runtime, kSingleDeviceId, "aclrtSetDevice device 0 after primary force reset stream case")) {
            passed = false;
            break;
        }

        passed = CaptureCurrentContext(&primaryAfter, "capture primary context after primary force reset stream")
            && passed;
        passed = ExpectSameHandle(primaryBefore, primaryAfter,
            "primary context handle after primary force reset stream case") && passed;
        passed = SmokeStreamLifecycle("primary context after primary force reset stream case") && passed;
    } while (false);

    CleanupStreamBestEffort(&stream, &streamDestroyed, "cleanup aclrtDestroyStream primary force reset stream");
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

    const std::array<CaseEntry, 5> cases = {{
        {"explicit context destroy invalidates surviving stream handle",
            RunExplicitContextDestroyInvalidatesStreamCase},
        {"inactive explicit destroy invalidates stream and keeps primary current",
            RunInactiveExplicitContextDestroyInvalidatesStreamCase},
        {"explicit context force reset invalidates surviving stream handle",
            RunExplicitContextForceResetInvalidatesStreamCase},
        {"sibling explicit destroy invalidates only destroyed-context stream",
            RunSiblingExplicitDestroyKeepsSurvivorStreamCase},
        {"primary force reset invalidates primary stream handle",
            RunPrimaryForceResetInvalidatesPrimaryStreamCase},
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
