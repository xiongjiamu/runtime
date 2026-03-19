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
 * This sample demonstrates how to register a host memory range with aclrtHostRegister,
 * query its attributes with aclrtPointerGetAttributes, and use the host pointer for
 * synchronous host-to-device / device-to-host memory copy.
 */

#include "acl/acl.h"
#include "utils.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr int32_t kDeviceId = 0;
constexpr size_t kElemCount = 16;
constexpr size_t kDataSize = kElemCount * sizeof(int32_t);
constexpr size_t kAlignment = 4096;

const char *LocationTypeToString(aclrtMemLocationType type)
{
    switch (type) {
        case ACL_MEM_LOCATION_TYPE_HOST:
            return "HOST";
        case ACL_MEM_LOCATION_TYPE_DEVICE:
            return "DEVICE";
        case ACL_MEM_LOCATION_TYPE_UNREGISTERED:
            return "UNREGISTERED";
        case ACL_MEM_LOCATION_TYPE_HOST_NUMA:
            return "HOST_NUMA";
        default:
            return "UNKNOWN";
    }
}
}

int32_t main()
{
    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(kDeviceId));

    void *hostPtr = nullptr;
    if (posix_memalign(&hostPtr, kAlignment, kDataSize) != 0) {
        ERROR_LOG("posix_memalign failed");
        (void)aclrtResetDeviceForce(kDeviceId);
        (void)aclFinalize();
        return -1;
    }
    INFO_LOG("Allocate 4K aligned host memory %p successfully", hostPtr);

    auto *hostData = static_cast<int32_t *>(hostPtr);
    for (size_t i = 0; i < kElemCount; ++i) {
        hostData[i] = static_cast<int32_t>(i);
    }

    void *deviceVisibleHostPtr = nullptr;
    CHECK_ERROR(aclrtHostRegister(hostPtr, kDataSize, ACL_HOST_REGISTER_MAPPED, &deviceVisibleHostPtr));
    INFO_LOG("Register host memory %p successfully, device visible pointer is %p", hostPtr, deviceVisibleHostPtr);

    aclrtPtrAttributes attr {};
    CHECK_ERROR(aclrtPointerGetAttributes(hostPtr, &attr));
    INFO_LOG("Pointer attributes of host memory %p:", hostPtr);
    INFO_LOG("  location.type = %s(%d)", LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type));
    INFO_LOG("  location.id   = %u", attr.location.id);
    INFO_LOG("  pageSize      = %u", attr.pageSize);

    void *devPtr = nullptr;
    CHECK_ERROR(aclrtMalloc(&devPtr, kDataSize, ACL_MEM_MALLOC_NORMAL_ONLY));
    INFO_LOG("Allocate device memory %p successfully", devPtr);

    CHECK_ERROR(aclrtMemcpy(devPtr, kDataSize, hostPtr, kDataSize, ACL_MEMCPY_HOST_TO_DEVICE));
    INFO_LOG("Copy memory from host %p to device %p successfully", hostPtr, devPtr);

    std::memset(hostPtr, 0, kDataSize);
    CHECK_ERROR(aclrtMemcpy(hostPtr, kDataSize, devPtr, kDataSize, ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("Copy memory from device %p back to host %p successfully", devPtr, hostPtr);

    INFO_LOG("Source and destination data after copy back:");
    for (size_t i = 0; i < kElemCount; ++i) {
        INFO_LOG("  hostData[%zu] = %d", i, hostData[i]);
    }

    CHECK_ERROR_WITHOUT_RETURN(aclrtFree(devPtr));
    CHECK_ERROR_WITHOUT_RETURN(aclrtHostUnregister(hostPtr));
    std::free(hostPtr);
    CHECK_ERROR_WITHOUT_RETURN(aclrtResetDeviceForce(kDeviceId));
    CHECK_ERROR_WITHOUT_RETURN(aclFinalize());
    return 0;
}
