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
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr int32_t kDeviceId = 0;
constexpr size_t kElemCount = 16;
constexpr size_t kDataSize = kElemCount * sizeof(int32_t);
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

int32_t QueryPointerAttr(const char *caseName, const void *ptr, aclrtPtrAttributes &attr)
{
    const aclError ret = aclrtPointerGetAttributes(ptr, &attr);
    if (CheckAclCall(caseName, "aclrtPointerGetAttributes", ret) != kSuccess) {
        return kFailed;
    }

    CaseLog(caseName, "INFO", "location.type=%s(%d), location.id=%u, pageSize=%u",
        LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type), attr.location.id,
        attr.pageSize);
    return kSuccess;
}

bool IsSameAttr(const aclrtPtrAttributes &lhs, const aclrtPtrAttributes &rhs)
{
    return (lhs.location.type == rhs.location.type) &&
           (lhs.location.id == rhs.location.id) &&
           (lhs.pageSize == rhs.pageSize);
}

int32_t RunRepeatQueryCase(const char *caseName, const void *ptr, aclrtMemLocationType expectType)
{
    aclrtPtrAttributes firstAttr {};
    if (QueryPointerAttr(caseName, ptr, firstAttr) != kSuccess) {
        return kFailed;
    }

    aclrtPtrAttributes secondAttr {};
    if (QueryPointerAttr(caseName, ptr, secondAttr) != kSuccess) {
        return kFailed;
    }

    if (firstAttr.location.type != expectType) {
        CaseLog(caseName, "FAIL", "first query expect location.type=%s(%d), actual=%s(%d)",
            LocationTypeToString(expectType), static_cast<int32_t>(expectType),
            LocationTypeToString(firstAttr.location.type), static_cast<int32_t>(firstAttr.location.type));
        return kFailed;
    }

    if (!IsSameAttr(firstAttr, secondAttr)) {
        CaseLog(caseName, "FAIL",
            "repeat query mismatch: first[type=%s(%d), id=%u, pageSize=%u], second[type=%s(%d), id=%u, pageSize=%u]",
            LocationTypeToString(firstAttr.location.type), static_cast<int32_t>(firstAttr.location.type),
            firstAttr.location.id, firstAttr.pageSize,
            LocationTypeToString(secondAttr.location.type), static_cast<int32_t>(secondAttr.location.type),
            secondAttr.location.id, secondAttr.pageSize);
        return kFailed;
    }

    CaseLog(caseName, "PASS", "repeat query returns consistent attributes");
    return kSuccess;
}

int32_t RunUnregisteredCase(void *hostPtr)
{
    aclrtPtrAttributes attr {};
    if (QueryPointerAttr("CASE_ATTR_BEFORE_REGISTER", hostPtr, attr) != kSuccess) {
        return kFailed;
    }
    if (attr.location.type != ACL_MEM_LOCATION_TYPE_UNREGISTERED) {
        CaseLog("CASE_ATTR_BEFORE_REGISTER", "FAIL", "expect location.type=UNREGISTERED, actual=%s(%d)",
            LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type));
        return kFailed;
    }

    CaseLog("CASE_ATTR_BEFORE_REGISTER", "PASS", "unregistered host memory is identified as UNREGISTERED");

    auto *subPtr = static_cast<uint8_t *>(hostPtr) + sizeof(int32_t);
    aclrtPtrAttributes subAttr {};
    if (QueryPointerAttr("CASE_ATTR_BEFORE_REGISTER_SUBPTR", subPtr, subAttr) != kSuccess) {
        return kFailed;
    }
    if (subAttr.location.type != ACL_MEM_LOCATION_TYPE_UNREGISTERED) {
        CaseLog("CASE_ATTR_BEFORE_REGISTER_SUBPTR", "FAIL", "expect location.type=UNREGISTERED, actual=%s(%d)",
            LocationTypeToString(subAttr.location.type), static_cast<int32_t>(subAttr.location.type));
        return kFailed;
    }

    CaseLog("CASE_ATTR_BEFORE_REGISTER_SUBPTR", "PASS", "unregistered sub pointer is identified as UNREGISTERED");
    return kSuccess;
}

int32_t RunRegisteredCase(void *hostPtr, void *&deviceVisibleHostPtr)
{
    const aclError registerRet = aclrtHostRegister(hostPtr, kDataSize, ACL_HOST_REGISTER_MAPPED, &deviceVisibleHostPtr);
    if (CheckAclCall("CASE_REGISTER", "aclrtHostRegister", registerRet) != kSuccess) {
        return kFailed;
    }
    CaseLog("CASE_REGISTER", "PASS", "hostPtr=%p, deviceVisibleHostPtr=%p", hostPtr, deviceVisibleHostPtr);

    aclrtPtrAttributes attr {};
    if (QueryPointerAttr("CASE_ATTR_AFTER_REGISTER", hostPtr, attr) != kSuccess) {
        return kFailed;
    }
    if (attr.location.type != ACL_MEM_LOCATION_TYPE_HOST) {
        CaseLog("CASE_ATTR_AFTER_REGISTER", "FAIL", "expect location.type=HOST, actual=%s(%d)",
            LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type));
        return kFailed;
    }
    if (attr.location.id != 0U) {
        CaseLog("CASE_ATTR_AFTER_REGISTER", "FAIL", "expect location.id=0 for host memory, actual=%u", attr.location.id);
        return kFailed;
    }
    if (attr.pageSize == 0U) {
        CaseLog("CASE_ATTR_AFTER_REGISTER", "FAIL", "pageSize is zero");
        return kFailed;
    }

    CaseLog("CASE_ATTR_AFTER_REGISTER", "PASS", "registered host memory is identified as HOST with valid id/pageSize");

    auto *subPtr = static_cast<uint8_t *>(hostPtr) + sizeof(int32_t);
    aclrtPtrAttributes subAttr {};
    if (QueryPointerAttr("CASE_ATTR_AFTER_REGISTER_SUBPTR", subPtr, subAttr) != kSuccess) {
        return kFailed;
    }
    if (subAttr.location.type != ACL_MEM_LOCATION_TYPE_HOST) {
        CaseLog("CASE_ATTR_AFTER_REGISTER_SUBPTR", "FAIL", "expect location.type=HOST, actual=%s(%d)",
            LocationTypeToString(subAttr.location.type), static_cast<int32_t>(subAttr.location.type));
        return kFailed;
    }

    CaseLog("CASE_ATTR_AFTER_REGISTER_SUBPTR", "PASS", "registered sub pointer is identified as HOST");
    return kSuccess;
}

int32_t RunMemcpyCase(void *hostPtr)
{
    void *devPtr = nullptr;
    const aclError mallocRet = aclrtMalloc(&devPtr, kDataSize, ACL_MEM_MALLOC_NORMAL_ONLY);
    if (CheckAclCall("CASE_MEMCPY", "aclrtMalloc", mallocRet) != kSuccess) {
        return kFailed;
    }

    auto *hostData = static_cast<int32_t *>(hostPtr);
    for (size_t i = 0; i < kElemCount; ++i) {
        hostData[i] = static_cast<int32_t>(i + 100);
    }

    aclError ret = aclrtMemcpy(devPtr, kDataSize, hostPtr, kDataSize, ACL_MEMCPY_HOST_TO_DEVICE);
    if (CheckAclCall("CASE_MEMCPY", "aclrtMemcpy(H2D)", ret) != kSuccess) {
        (void)aclrtFree(devPtr);
        return kFailed;
    }

    std::memset(hostPtr, 0, kDataSize);
    ret = aclrtMemcpy(hostPtr, kDataSize, devPtr, kDataSize, ACL_MEMCPY_DEVICE_TO_HOST);
    if (CheckAclCall("CASE_MEMCPY", "aclrtMemcpy(D2H)", ret) != kSuccess) {
        (void)aclrtFree(devPtr);
        return kFailed;
    }

    aclrtPtrAttributes devAttr {};
    if (QueryPointerAttr("CASE_ATTR_DEVICE_MEMORY", devPtr, devAttr) != kSuccess) {
        (void)aclrtFree(devPtr);
        return kFailed;
    }
    if (devAttr.location.type != ACL_MEM_LOCATION_TYPE_DEVICE) {
        CaseLog("CASE_ATTR_DEVICE_MEMORY", "FAIL", "expect location.type=DEVICE, actual=%s(%d)",
            LocationTypeToString(devAttr.location.type), static_cast<int32_t>(devAttr.location.type));
        (void)aclrtFree(devPtr);
        return kFailed;
    }
    if (devAttr.pageSize == 0U) {
        CaseLog("CASE_ATTR_DEVICE_MEMORY", "FAIL", "pageSize is zero");
        (void)aclrtFree(devPtr);
        return kFailed;
    }
    CaseLog("CASE_ATTR_DEVICE_MEMORY", "PASS", "device memory is identified as DEVICE");
    if (RunRepeatQueryCase("CASE_REPEAT_QUERY_DEVICE", devPtr, ACL_MEM_LOCATION_TYPE_DEVICE) != kSuccess) {
        (void)aclrtFree(devPtr);
        return kFailed;
    }

    bool match = true;
    for (size_t i = 0; i < kElemCount; ++i) {
        if (hostData[i] != static_cast<int32_t>(i + 100)) {
            match = false;
            CaseLog("CASE_MEMCPY", "FAIL", "hostData[%zu]=%d, expect=%d",
                i, hostData[i], static_cast<int32_t>(i + 100));
            break;
        }
    }

    (void)aclrtFree(devPtr);
    if (!match) {
        return kFailed;
    }

    CaseLog("CASE_MEMCPY", "PASS", "registered host memory round-trip copy success");
    return kSuccess;
}

int32_t RunRegisteredRepeatQueryCase(void *hostPtr)
{
    return RunRepeatQueryCase("CASE_REPEAT_QUERY_REGISTERED_HOST", hostPtr, ACL_MEM_LOCATION_TYPE_HOST);
}

int32_t RunUnregisterCase(void *hostPtr)
{
    const aclError unregisterRet = aclrtHostUnregister(hostPtr);
    if (CheckAclCall("CASE_UNREGISTER", "aclrtHostUnregister", unregisterRet) != kSuccess) {
        return kFailed;
    }
    CaseLog("CASE_UNREGISTER", "PASS", "host memory unregister success");

    aclrtPtrAttributes attr {};
    if (QueryPointerAttr("CASE_ATTR_AFTER_UNREGISTER", hostPtr, attr) != kSuccess) {
        return kFailed;
    }
    if (attr.location.type != ACL_MEM_LOCATION_TYPE_UNREGISTERED) {
        CaseLog("CASE_ATTR_AFTER_UNREGISTER", "FAIL", "expect location.type=UNREGISTERED, actual=%s(%d)",
            LocationTypeToString(attr.location.type), static_cast<int32_t>(attr.location.type));
        return kFailed;
    }
    if (attr.location.id != 0U) {
        CaseLog("CASE_ATTR_AFTER_UNREGISTER", "FAIL", "expect location.id=0 after unregister, actual=%u", attr.location.id);
        return kFailed;
    }

    CaseLog("CASE_ATTR_AFTER_UNREGISTER", "PASS", "host memory returns to UNREGISTERED after unregister");

    auto *subPtr = static_cast<uint8_t *>(hostPtr) + sizeof(int32_t);
    aclrtPtrAttributes subAttr {};
    if (QueryPointerAttr("CASE_ATTR_AFTER_UNREGISTER_SUBPTR", subPtr, subAttr) != kSuccess) {
        return kFailed;
    }
    if (subAttr.location.type != ACL_MEM_LOCATION_TYPE_UNREGISTERED) {
        CaseLog("CASE_ATTR_AFTER_UNREGISTER_SUBPTR", "FAIL", "expect location.type=UNREGISTERED, actual=%s(%d)",
            LocationTypeToString(subAttr.location.type), static_cast<int32_t>(subAttr.location.type));
        return kFailed;
    }

    CaseLog("CASE_ATTR_AFTER_UNREGISTER_SUBPTR", "PASS", "sub pointer returns to UNREGISTERED after unregister");
    if (RunRepeatQueryCase("CASE_REPEAT_QUERY_UNREGISTERED_HOST", hostPtr, ACL_MEM_LOCATION_TYPE_UNREGISTERED) != kSuccess) {
        return kFailed;
    }
    return kSuccess;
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

    bool success = true;
    success = (RunUnregisteredCase(hostPtr) == kSuccess) && success;
    success = (RunRegisteredCase(hostPtr, deviceVisibleHostPtr) == kSuccess) && success;
    success = (RunRegisteredRepeatQueryCase(hostPtr) == kSuccess) && success;
    success = (RunMemcpyCase(hostPtr) == kSuccess) && success;
    success = (RunUnregisterCase(hostPtr) == kSuccess) && success;

    if (success) {
        CaseLog("CASE_SUMMARY", "PASS", "all cases finished successfully");
    } else {
        CaseLog("CASE_SUMMARY", "FAIL", "one or more cases failed");
    }

    std::free(hostPtr);
    (void)aclrtResetDeviceForce(kDeviceId);
    (void)aclFinalize();
    return success ? kSuccess : kFailed;
}
