/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * This sample demonstrates Inter-Process Communication (IPC) notify for 
 * task synchronization across multiple devices and processes.
 * This sample does not enable whitelist verification.
 */

#include <cstdio>
#include <cstring>
#include "acl/acl.h"
#include "ipc_notify_withoutpid_utils.h"
#include "kernel_func/kernel_ops.h"
#include "utils.h"
#include "mem_utils.h"

int32_t main()
{
    (void)setvbuf(stdout, nullptr, _IOLBF, 0);
    const char *processName = "Process A";
    const int32_t deviceId = notify_sample::kProcessADeviceId;
    const int32_t peerDeviceId = notify_sample::kProcessBDeviceId;
    aclrtStream stream = nullptr;
    int32_t exitCode = 0;
    bool runtimeInitialized = false;
    bool deviceSet = false;
    bool peerAccessEnabled = false;
    bool memKeyExported = false;
    bool notifyCreated = false;
    int *devPtr = nullptr;
    aclrtNotify notify = nullptr;
    char memName[256] = "name";
    char notifyName[256] = "name";

    if (!notify_sample::CheckAclCall(aclInit(nullptr), "aclInit(nullptr)")) {
        return -1;
    }
    runtimeInitialized = true;

    int status = notify_sample::EnsureVisibleDevices(processName, deviceId, peerDeviceId);
    if (status != notify_sample::kStatusReady) {
        exitCode = (status == notify_sample::kStatusError) ? -1 : 0;
        goto cleanup;
    }

    if (!notify_sample::CheckAclCall(aclrtSetDevice(deviceId), "aclrtSetDevice(deviceId)")) {
        exitCode = -1;
        goto cleanup;
    }
    deviceSet = true;

    if (!notify_sample::CheckAclCall(aclrtCreateStream(&stream), "aclrtCreateStream(&stream)")) {
        exitCode = -1;
        goto cleanup;
    }

    status = notify_sample::EnsurePeerAccess(processName, deviceId, peerDeviceId, &peerAccessEnabled);
    if (status != notify_sample::kStatusReady) {
        exitCode = (status == notify_sample::kStatusError) ? -1 : 0;
        goto cleanup;
    }

    {
        const uint64_t size = 1 * 1024 * 1024;
        const size_t lenName = 65;
        const uint64_t flag = 2;
        if (!notify_sample::CheckAclCall(aclrtMalloc((void**)&devPtr, size, ACL_MEM_MALLOC_HUGE_FIRST),
            "aclrtMalloc((void**)&devPtr, size, ACL_MEM_MALLOC_HUGE_FIRST)")) {
            exitCode = -1;
            goto cleanup;
        }

        if (!notify_sample::CheckAclCall(aclrtIpcMemGetExportKey(devPtr, size, memName, lenName, 1),
            "aclrtIpcMemGetExportKey(devPtr, size, memName, lenName, 1)")) {
            exitCode = -1;
            goto cleanup;
        }
        memKeyExported = true;
        INFO_LOG("%s: get a shareable identifier for IPC memory sharing successfully, shareable identifier = %s",
            processName,
            memName);

        memory::WriteFile("file/memName.bin", "file/memName.bin.done", memName, strlen(memName));

        if (!notify_sample::CheckAclCall(aclrtCreateNotify(&notify, 0), "aclrtCreateNotify(&notify, 0)")) {
            exitCode = -1;
            goto cleanup;
        }
        notifyCreated = true;

        if (!notify_sample::CheckAclCall(aclrtNotifyGetExportKey(notify, notifyName, lenName, flag),
            "aclrtNotifyGetExportKey(notify, notifyName, lenName, flag)")) {
            exitCode = -1;
            goto cleanup;
        }
        INFO_LOG("%s: get a shareable identifier for IPC notify sharing successfully, shareable identifier = %s",
            processName,
            notifyName);

        memory::WriteFile("file/notifyName.bin", "file/notifyName.bin.done", notifyName, strlen(notifyName));

        if (!notify_sample::CheckAclCall(aclrtWaitAndResetNotify(notify, stream, 0),
            "aclrtWaitAndResetNotify(notify, stream, 0)")) {
            exitCode = -1;
            goto cleanup;
        }

        constexpr uint32_t blockDim = 1;
        ReadDo(blockDim, stream, devPtr);

        if (!notify_sample::CheckAclCall(aclrtSynchronizeStream(stream), "aclrtSynchronizeStream(stream)")) {
            exitCode = -1;
            goto cleanup;
        }
    }

cleanup:
    if (memKeyExported) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtIpcMemClose(memName));
    }
    if (notifyCreated) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyNotify(notify));
    }
    if (devPtr != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(devPtr));
    }
    if (peerAccessEnabled) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDeviceDisablePeerAccess(peerDeviceId));
    }
    if (stream != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(stream));
    }
    if (deviceSet) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtResetDeviceForce(deviceId));
    }
    if (runtimeInitialized) {
        CHECK_ERROR_WITHOUT_RETURN(aclFinalize());
    }
    return exitCode;
}
