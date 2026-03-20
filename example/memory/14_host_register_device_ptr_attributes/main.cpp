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
 * This sample demonstrates how to pass the device-visible pointer returned by
 * aclrtHostRegister into aclrtPointerGetAttributes and observe the runtime behavior.
 */

#include "acl/acl.h"
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr int32_t kDeviceId = 0;
constexpr size_t kDataSize = 4096;
constexpr size_t kAlignment = 4096;
constexpr int32_t kSuccess = 0;
constexpr int32_t kFailed = -1;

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

void CaseLog(const char *caseName, const char *status, const char *fmt, ...)
{
    std::printf("%s|%s|", caseName, status);
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}

int32_t CheckAclCall(const char *caseName, const char *callName, aclError ret)
{
    if (ret != ACL_SUCCESS) {
        CaseLog(caseName, "FAIL", "%s ret=%d", callName, static_cast<int32_t>(ret));
        return kFailed;
    }
    return kSuccess;
}

void ObservePointerAttr(const char *caseName, const void *ptr)
{
    aclrtPtrAttributes attr {};
    const aclError ret = aclrtPointerGetAttributes(ptr, &attr);
    if (ret != ACL_SUCCESS) {
        CaseLog(caseName, "RET", "aclrtPointerGetAttributes ret=%d, ptr=%p", static_cast<int32_t>(ret), ptr);
        return;
    }

    CaseLog(caseName, "RET", "aclrtPointerGetAttributes ret=%d, ptr=%p", static_cast<int32_t>(ret), ptr);
    CaseLog(caseName, "ATTR", "location.type=%s(%d), location.id=%u, pageSize=%u",
        LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type), attr.location.id,
        attr.pageSize);
}
}

int32_t main()
{
    if (CheckAclCall("CASE_INIT", "aclInit", aclInit(nullptr)) != kSuccess) {
        return kFailed;
    }
    if (CheckAclCall("CASE_INIT", "aclrtSetDevice", aclrtSetDevice(kDeviceId)) != kSuccess) {
        (void)aclFinalize();
        return kFailed;
    }
    CaseLog("CASE_INIT", "PASS", "deviceId=%d", kDeviceId);

    void *hostPtr = nullptr;
    if (posix_memalign(&hostPtr, kAlignment, kDataSize) != 0) {
        CaseLog("CASE_ALLOC", "FAIL", "posix_memalign failed");
        (void)aclrtResetDeviceForce(kDeviceId);
        (void)aclFinalize();
        return kFailed;
    }
    std::memset(hostPtr, 0, kDataSize);
    CaseLog("CASE_ALLOC", "PASS", "hostPtr=%p, size=%zu, alignment=%zu", hostPtr, kDataSize, kAlignment);

    void *deviceVisibleHostPtr = nullptr;
    if (CheckAclCall("CASE_REGISTER", "aclrtHostRegister",
        aclrtHostRegister(hostPtr, kDataSize, ACL_HOST_REGISTER_MAPPED, &deviceVisibleHostPtr)) != kSuccess) {
        std::free(hostPtr);
        (void)aclrtResetDeviceForce(kDeviceId);
        (void)aclFinalize();
        return kFailed;
    }
    CaseLog("CASE_REGISTER", "PASS", "hostPtr=%p, deviceVisibleHostPtr=%p", hostPtr, deviceVisibleHostPtr);

    ObservePointerAttr("CASE_QUERY_HOST_PTR", hostPtr);
    ObservePointerAttr("CASE_QUERY_DEVICE_VISIBLE_PTR", deviceVisibleHostPtr);

    if (CheckAclCall("CASE_UNREGISTER", "aclrtHostUnregister", aclrtHostUnregister(hostPtr)) != kSuccess) {
        std::free(hostPtr);
        (void)aclrtResetDeviceForce(kDeviceId);
        (void)aclFinalize();
        return kFailed;
    }
    CaseLog("CASE_UNREGISTER", "PASS", "host memory unregister success");

    ObservePointerAttr("CASE_QUERY_HOST_PTR_AFTER_UNREGISTER", hostPtr);
    ObservePointerAttr("CASE_QUERY_DEVICE_VISIBLE_PTR_AFTER_UNREGISTER", deviceVisibleHostPtr);

    std::free(hostPtr);
    (void)aclrtResetDeviceForce(kDeviceId);
    (void)aclFinalize();
    CaseLog("CASE_SUMMARY", "PASS", "observation finished");
    return kSuccess;
}
