/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * This sample demonstrates how to register pageable host memory, get its mapped device pointer, and access the
 * same host memory from an AscendC kernel through aclrtHostGetDevicePointer.
 */

#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include "acl/acl.h"
#include "kernel_func/kernel_ops.h"
#include "utils.h"

namespace {
constexpr int32_t kDeviceId = 0;
constexpr size_t kHostMemSize = 1024UL * 1024UL;
constexpr uint32_t kBlockDim = 1;
constexpr int32_t kInitialValue = 123;
constexpr int32_t kDeviceWriteValue = 456;

bool CheckAclError(aclError ret, const char *expr)
{
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("Operation failed: %s returned error code %d", expr, static_cast<int32_t>(ret));
        return false;
    }
    return true;
}

#define CHECK_ACL_RET(expr) \
    do { \
        if (!CheckAclError((expr), #expr)) { \
            goto cleanup; \
        } \
    } while (0)

int RunHostGetDevicePointerSample()
{
    aclrtStream stream = nullptr;
    void *hostPtr = nullptr;
    void *devicePtr = nullptr;
    bool aclInitialized = false;
    bool deviceSet = false;
    bool hostRegistered = false;
    int32_t hostReadValue = 0;
    int retCode = -1;

    CHECK_ACL_RET(aclInit(nullptr));
    aclInitialized = true;

    CHECK_ACL_RET(aclrtSetDevice(kDeviceId));
    deviceSet = true;

    CHECK_ACL_RET(aclrtCreateStream(&stream));

    hostPtr = std::malloc(kHostMemSize);
    if (hostPtr == nullptr) {
        ERROR_LOG("Malloc host memory failed, size=%zu", kHostMemSize);
        goto cleanup;
    }
    std::memset(hostPtr, 0, kHostMemSize);
    INFO_LOG("Malloc pageable host memory %p successfully, size=%zu", hostPtr, kHostMemSize);

    CHECK_ACL_RET(aclrtHostRegisterV2(hostPtr, kHostMemSize, ACL_HOST_REG_PINNED | ACL_HOST_REG_MAPPED));
    hostRegistered = true;
    INFO_LOG("Register host memory with ACL_HOST_REG_PINNED | ACL_HOST_REG_MAPPED successfully");

    CHECK_ACL_RET(aclrtHostGetDevicePointer(hostPtr, &devicePtr, 0));
    if (devicePtr == nullptr) {
        ERROR_LOG("aclrtHostGetDevicePointer returned nullptr device pointer");
        goto cleanup;
    }
    INFO_LOG("Host pointer %p is mapped to device pointer %p", hostPtr, devicePtr);

    *static_cast<int32_t *>(hostPtr) = kInitialValue;
    INFO_LOG("Host write source data: %d", kInitialValue);
    ReadDo(kBlockDim, stream, static_cast<int32_t *>(devicePtr));
    CHECK_ACL_RET(aclrtSynchronizeStream(stream));

    WriteDo(kBlockDim, stream, static_cast<int32_t *>(devicePtr), kDeviceWriteValue);
    CHECK_ACL_RET(aclrtSynchronizeStream(stream));
    INFO_LOG("Device write data through mapped device pointer: %d", kDeviceWriteValue);

    hostReadValue = *static_cast<int32_t *>(hostPtr);
    INFO_LOG("Host read destination data: %d", hostReadValue);
    if (hostReadValue != kDeviceWriteValue) {
        ERROR_LOG("Host/device mapped memory check failed, expect=%d, actual=%d", kDeviceWriteValue, hostReadValue);
        goto cleanup;
    }
    INFO_LOG("aclrtHostGetDevicePointer sample run successfully");
    retCode = 0;

cleanup:
    if (hostRegistered) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtHostUnregister(hostPtr));
    }
    if (hostPtr != nullptr) {
        std::free(hostPtr);
        hostPtr = nullptr;
    }
    if (stream != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(stream));
    }
    if (deviceSet) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtResetDeviceForce(kDeviceId));
    }
    if (aclInitialized) {
        CHECK_ERROR_WITHOUT_RETURN(aclFinalize());
    }
    return retCode;
}
} // namespace

int32_t main()
{
    return RunHostGetDevicePointerSample();
}
