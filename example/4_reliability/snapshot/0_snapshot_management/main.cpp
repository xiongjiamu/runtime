/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <cstdint>
#include "acl/acl.h"
#include "utils.h"

namespace {
uint32_t SnapshotCallback(int32_t deviceId, void *args)
{
    const char *stageName = static_cast<const char *>(args);
    INFO_LOG("Snapshot callback on device %d, stage=%s", deviceId, stageName == nullptr ? "<null>" : stageName);
    return 0;
}

int32_t HandleOptionalSnapshotRet(const char *apiName, aclError ret, const char *reason)
{
    if (ret == ACL_SUCCESS) {
        return 0;
    }
    if (ret == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
        WARN_LOG(
            "%s is unavailable in the current environment (ret=%d): %s",
            apiName,
            static_cast<int32_t>(ret),
            reason);
        return 1;
    }
    ERROR_LOG("Operation failed: %s returned error code %d", apiName, static_cast<int32_t>(ret));
    return -1;
}
} // namespace

int main()
{
    const int32_t deviceId = 0;
    bool aclInitialized = false;
    bool deviceSet = false;
    bool unlockNeeded = false;
    bool snapshotFlowCompleted = false;
    bool callbacksRegistered[6] = {false, false, false, false, false, false};
    aclrtSnapShotStage stages[6] = {
        ACL_RT_SNAPSHOT_LOCK_PRE,
        ACL_RT_SNAPSHOT_BACKUP_PRE,
        ACL_RT_SNAPSHOT_BACKUP_POST,
        ACL_RT_SNAPSHOT_RESTORE_PRE,
        ACL_RT_SNAPSHOT_RESTORE_POST,
        ACL_RT_SNAPSHOT_UNLOCK_POST,
    };
    const char *stageNames[6] = {
        "LOCK_PRE",
        "BACKUP_PRE",
        "BACKUP_POST",
        "RESTORE_PRE",
        "RESTORE_POST",
        "UNLOCK_POST",
    };

    const int32_t result = [&]() -> int32_t {
        CHECK_ERROR(aclInit(nullptr));
        aclInitialized = true;
        CHECK_ERROR(aclrtSetDevice(deviceId));
        deviceSet = true;

        for (int32_t i = 0; i < 6; ++i) {
            const int32_t registerStatus = HandleOptionalSnapshotRet(
                "aclrtSnapShotCallbackRegister(stage, SnapshotCallback, stageName)",
                aclrtSnapShotCallbackRegister(stages[i], SnapshotCallback, const_cast<char *>(stageNames[i])),
                "snapshot callback registration is not enabled in the current runtime");
            if (registerStatus < 0) {
                return -1;
            }
            if (registerStatus > 0) {
                WARN_LOG("Snapshot management is unavailable in the current environment, sample finished after probing.");
                return 0;
            }
            callbacksRegistered[i] = true;
        }

        {
            const int32_t lockStatus = HandleOptionalSnapshotRet(
                "aclrtSnapShotProcessLock()",
                aclrtSnapShotProcessLock(),
                "snapshot process lock is not enabled in the current runtime");
            if (lockStatus < 0) {
                return -1;
            }
            if (lockStatus > 0) {
                WARN_LOG("Snapshot management is unavailable in the current environment, sample finished after probing.");
                return 0;
            }
            unlockNeeded = true;
        }

        {
            const int32_t backupStatus = HandleOptionalSnapshotRet(
                "aclrtSnapShotProcessBackup()",
                aclrtSnapShotProcessBackup(),
                "snapshot backup requires runtime support and a device state that allows backup");
            if (backupStatus < 0) {
                return -1;
            }
            if (backupStatus > 0) {
                WARN_LOG("Snapshot backup is unavailable in the current environment, sample finished after probing.");
                return 0;
            }
        }

        {
            const int32_t restoreStatus = HandleOptionalSnapshotRet(
                "aclrtSnapShotProcessRestore()",
                aclrtSnapShotProcessRestore(),
                "snapshot restore requires a valid backup point while the process remains in the BACKED_UP state");
            if (restoreStatus < 0) {
                return -1;
            }
            if (restoreStatus > 0) {
                WARN_LOG("Snapshot restore is unavailable in the current environment, sample finished after probing.");
                return 0;
            }
        }

        CHECK_ERROR(aclrtSnapShotProcessUnlock());
        unlockNeeded = false;
        snapshotFlowCompleted = true;
        return 0;
    }();

    for (int32_t i = 5; i >= 0; --i) {
        if (callbacksRegistered[i]) {
            CHECK_ERROR_WITHOUT_RETURN(aclrtSnapShotCallbackUnregister(stages[i], SnapshotCallback));
        }
    }
    if (unlockNeeded) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtSnapShotProcessUnlock());
    }

    int32_t finalResult = result;
    if (deviceSet) {
        const aclError resetRet = aclrtResetDeviceForce(deviceId);
        if (resetRet != ACL_SUCCESS) {
            ERROR_LOG(
                "Operation failed: aclrtResetDeviceForce(deviceId) returned error code %d",
                static_cast<int32_t>(resetRet));
            finalResult = -1;
        }
    }
    if (aclInitialized) {
        const aclError finalizeRet = aclFinalize();
        if (finalizeRet != ACL_SUCCESS) {
            ERROR_LOG("Operation failed: aclFinalize() returned error code %d", static_cast<int32_t>(finalizeRet));
            finalResult = -1;
        }
    }
    if (finalResult == 0 && snapshotFlowCompleted) {
        INFO_LOG("Run the snapshot_management sample successfully.");
    }
    return finalResult;
}
