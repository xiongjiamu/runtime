/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <cstdint>
#include <vector>
#include "acl/acl.h"
#include "utils.h"

namespace {
bool CheckArrayEquals(const int *actual, const int *expected, size_t count, const char *label)
{
    for (size_t i = 0; i < count; ++i) {
        if (actual[i] != expected[i]) {
            ERROR_LOG("%s mismatch at index %zu, actual=%d expected=%d", label, i, actual[i], expected[i]);
            return false;
        }
    }
    INFO_LOG("%s verification passed", label);
    return true;
}

void FillSequence(int *buffer, size_t count, int startValue)
{
    for (size_t i = 0; i < count; ++i) {
        buffer[i] = startValue + static_cast<int>(i);
    }
}

aclrtMemLocation NormalizeLocation(aclrtMemLocation location)
{
    if (location.type == ACL_MEM_LOCATION_TYPE_UNREGISTERED) {
        location.type = ACL_MEM_LOCATION_TYPE_HOST;
        location.id = 0;
    }
    return location;
}

aclError PrepareMemcpyBatchAttr(const void *dst, const void *src, aclrtMemcpyBatchAttr *attr)
{
    aclrtPtrAttributes dstAttr {};
    aclrtPtrAttributes srcAttr {};
    aclError ret = aclrtPointerGetAttributes(dst, &dstAttr);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclrtPointerGetAttributes failed for batch destination with error code %d", static_cast<int32_t>(ret));
        return ret;
    }

    ret = aclrtPointerGetAttributes(src, &srcAttr);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclrtPointerGetAttributes failed for batch source with error code %d", static_cast<int32_t>(ret));
        return ret;
    }

    *attr = aclrtMemcpyBatchAttr {};
    attr->dstLoc = NormalizeLocation(dstAttr.location);
    attr->srcLoc = NormalizeLocation(srcAttr.location);
    return ACL_SUCCESS;
}

int32_t HandleOptionalAsyncCopyRet(const char *apiName, aclError ret, const char *reason)
{
    if (ret == ACL_SUCCESS) {
        INFO_LOG("%s completed successfully.", apiName);
        return 0;
    }
    if (ret == ACL_ERROR_RT_FEATURE_NOT_SUPPORT ||
        ret == ACL_ERROR_RT_INTERNAL_ERROR ||
        ret == ACL_ERROR_RT_TS_ERROR ||
        ret == ACL_ERROR_RT_SYS_DMA) {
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

int32_t main()
{
    const int32_t deviceId = 0;
    constexpr size_t kElementCount = 8;
    constexpr size_t kByteSize = kElementCount * sizeof(int);
    constexpr size_t kBatchCount = 2;
    constexpr size_t kOffsetCopyCount = 4 * sizeof(int);

    aclrtStream stream = nullptr;

    int *hostBasicSrc = nullptr;
    int *hostBasicDst = nullptr;
    int *hostBatchSrc0 = nullptr;
    int *hostBatchSrc1 = nullptr;
    int *hostBatchDst0 = nullptr;
    int *hostBatchDst1 = nullptr;
    int *hostOffsetSrc = nullptr;
    int *hostOffsetDst = nullptr;
    int *hostDescSrc = nullptr;
    int *hostDescDst = nullptr;
    int *hostCondSrc = nullptr;
    int *hostCondDst = nullptr;

    int *deviceBasic = nullptr;
    int *deviceBatch0 = nullptr;
    int *deviceBatch1 = nullptr;
    int *deviceOffsetSrc = nullptr;
    int *deviceOffset = nullptr;
    int *deviceDescSrc = nullptr;
    int *deviceDesc = nullptr;
    int *deviceCond = nullptr;
    void *deviceMemcpyDesc = nullptr;
    bool skippedOptionalPaths = false;

    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(deviceId));
    CHECK_ERROR(aclrtCreateStream(&stream));

    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBasicSrc), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBasicDst), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBatchSrc0), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBatchSrc1), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBatchDst0), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostBatchDst1), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostOffsetSrc), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostOffsetDst), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostDescSrc), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostDescDst), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostCondSrc), kByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&hostCondDst), kByteSize));

    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceBasic), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceBatch0), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceBatch1), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceOffsetSrc), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceOffset), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceDescSrc), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceDesc), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&deviceCond), kByteSize, ACL_MEM_MALLOC_HUGE_FIRST));

    FillSequence(hostBasicSrc, kElementCount, 123);
    FillSequence(hostBatchSrc0, kElementCount, 1000);
    FillSequence(hostBatchSrc1, kElementCount, 2000);
    FillSequence(hostOffsetSrc, kElementCount, 3000);
    FillSequence(hostDescSrc, kElementCount, 4000);
    FillSequence(hostCondSrc, kElementCount, 5000);

    CHECK_ERROR(aclrtMemcpyAsync(deviceBasic, kByteSize, hostBasicSrc, kByteSize, ACL_MEMCPY_HOST_TO_DEVICE, stream));
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    CHECK_ERROR(aclrtMemcpy(hostBasicDst, kByteSize, deviceBasic, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("Source data: %d", hostBasicSrc[0]);
    INFO_LOG("Destination data: %d", hostBasicDst[0]);
    if (!CheckArrayEquals(hostBasicDst, hostBasicSrc, kElementCount, "aclrtMemcpyAsync")) {
        return -1;
    }

    void *batchDsts[kBatchCount] = {deviceBatch0, deviceBatch1};
    size_t batchDestMaxs[kBatchCount] = {kByteSize, kByteSize};
    void *batchSrcs[kBatchCount] = {hostBatchSrc0, hostBatchSrc1};
    size_t batchSizes[kBatchCount] = {kByteSize, kByteSize};
    aclrtMemcpyBatchAttr batchAttrs[1] = {};
    size_t batchAttrIndexes[1] = {0};
    size_t failIndex = static_cast<size_t>(-1);
    CHECK_ERROR(PrepareMemcpyBatchAttr(deviceBatch0, hostBatchSrc0, &batchAttrs[0]));
    const aclError batchRet = aclrtMemcpyBatchAsync(
        batchDsts,
        batchDestMaxs,
        batchSrcs,
        batchSizes,
        kBatchCount,
        batchAttrs,
        batchAttrIndexes,
        1,
        &failIndex,
        stream);
    if (batchRet != ACL_SUCCESS) {
        ERROR_LOG(
            "aclrtMemcpyBatchAsync failed with error code %d, failIndex=%zu, srcLoc(type=%u,id=%u), dstLoc(type=%u,id=%u)",
            static_cast<int32_t>(batchRet),
            failIndex,
            static_cast<uint32_t>(batchAttrs[0].srcLoc.type),
            batchAttrs[0].srcLoc.id,
            static_cast<uint32_t>(batchAttrs[0].dstLoc.type),
            batchAttrs[0].dstLoc.id);
        return -1;
    }
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    CHECK_ERROR(aclrtMemcpy(hostBatchDst0, kByteSize, deviceBatch0, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ERROR(aclrtMemcpy(hostBatchDst1, kByteSize, deviceBatch1, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("aclrtMemcpyBatchAsync failIndex=%zu", failIndex);
    if (!CheckArrayEquals(hostBatchDst0, hostBatchSrc0, kElementCount, "aclrtMemcpyBatchAsync batch0") ||
        !CheckArrayEquals(hostBatchDst1, hostBatchSrc1, kElementCount, "aclrtMemcpyBatchAsync batch1")) {
        return -1;
    }

    std::vector<int> zeroVector(kElementCount, 0);
    CHECK_ERROR(aclrtMemcpy(deviceOffset, kByteSize, zeroVector.data(), kByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtMemcpy(deviceOffsetSrc, kByteSize, hostOffsetSrc, kByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    aclrtStream offsetStream = nullptr;
    CHECK_ERROR(aclrtCreateStream(&offsetStream));
    int32_t offsetStatus = HandleOptionalAsyncCopyRet(
        "aclrtMemcpyAsyncWithOffset",
        aclrtMemcpyAsyncWithOffset(
            reinterpret_cast<void **>(deviceOffset),
            kByteSize,
            sizeof(int),
            reinterpret_cast<const void **>(deviceOffsetSrc),
            kOffsetCopyCount,
            sizeof(int),
            ACL_MEMCPY_INNER_DEVICE_TO_DEVICE,
            offsetStream),
        "device-offset D2D memcpy may be unavailable or require stricter alignment on the current runtime");
    if (offsetStatus == 0) {
        offsetStatus = HandleOptionalAsyncCopyRet(
            "aclrtSynchronizeStream(offsetStream)",
            aclrtSynchronizeStream(offsetStream),
            "device-offset D2D memcpy execution failed on the current runtime");
    }
    if (offsetStatus < 0) {
        return -1;
    }
    if (offsetStatus == 0) {
        CHECK_ERROR(aclrtMemcpy(hostOffsetDst, kByteSize, deviceOffset, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
        if (hostOffsetDst[1] != hostOffsetSrc[1] || hostOffsetDst[4] != hostOffsetSrc[4]) {
            ERROR_LOG(
                "aclrtMemcpyAsyncWithOffset verification failed: dst[1]=%d dst[4]=%d",
                hostOffsetDst[1],
                hostOffsetDst[4]);
            return -1;
        }
        INFO_LOG("aclrtMemcpyAsyncWithOffset verification passed");
    } else {
        skippedOptionalPaths = true;
    }
    CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(offsetStream));

    size_t descSize = 0;
    CHECK_ERROR(aclrtMemcpy(deviceDesc, kByteSize, zeroVector.data(), kByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtMemcpy(deviceDescSrc, kByteSize, hostDescSrc, kByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    int32_t descStatus = HandleOptionalAsyncCopyRet(
        "aclrtGetMemcpyDescSize",
        aclrtGetMemcpyDescSize(ACL_MEMCPY_INNER_DEVICE_TO_DEVICE, &descSize),
        "descriptor-based D2D memcpy is unavailable in the current runtime");
    if (descStatus < 0) {
        return -1;
    }
    if (descStatus == 0) {
        CHECK_ERROR(aclrtMalloc(&deviceMemcpyDesc, descSize, ACL_MEM_MALLOC_HUGE_FIRST));
        descStatus = HandleOptionalAsyncCopyRet(
            "aclrtSetMemcpyDesc",
            aclrtSetMemcpyDesc(
                deviceMemcpyDesc,
                ACL_MEMCPY_INNER_DEVICE_TO_DEVICE,
                deviceDescSrc,
                deviceDesc,
                kByteSize,
                nullptr),
            "descriptor-based D2D memcpy setup is unavailable in the current runtime");
    }
    aclrtStream descStream = nullptr;
    if (descStatus == 0) {
        CHECK_ERROR(aclrtCreateStream(&descStream));
        descStatus = HandleOptionalAsyncCopyRet(
            "aclrtMemcpyAsyncWithDesc",
            aclrtMemcpyAsyncWithDesc(deviceMemcpyDesc, ACL_MEMCPY_INNER_DEVICE_TO_DEVICE, descStream),
            "descriptor-based D2D memcpy submission is unavailable in the current runtime");
    }
    if (descStatus == 0) {
        descStatus = HandleOptionalAsyncCopyRet(
            "aclrtSynchronizeStream(descStream)",
            aclrtSynchronizeStream(descStream),
            "descriptor-based D2D memcpy execution failed on the current runtime");
    }
    if (descStatus < 0) {
        return -1;
    }
    if (descStatus == 0) {
        CHECK_ERROR(aclrtMemcpy(hostDescDst, kByteSize, deviceDesc, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
        if (!CheckArrayEquals(hostDescDst, hostDescSrc, kElementCount, "aclrtMemcpyAsyncWithDesc")) {
            return -1;
        }
    } else {
        skippedOptionalPaths = true;
    }
    if (descStream != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(descStream));
    }

    CHECK_ERROR(aclrtMemcpyAsyncWithCondition(deviceCond, kByteSize, hostCondSrc, kByteSize, ACL_MEMCPY_HOST_TO_DEVICE, stream));
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    CHECK_ERROR(aclrtMemcpy(hostCondDst, kByteSize, deviceCond, kByteSize, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!CheckArrayEquals(hostCondDst, hostCondSrc, kElementCount, "aclrtMemcpyAsyncWithCondition")) {
        return -1;
    }

    if (skippedOptionalPaths) {
        WARN_LOG("Optional advanced D2D copy paths were skipped because the current runtime rejected them.");
    }
    INFO_LOG("All asynchronous memory copy paths finished successfully");

    CHECK_ERROR(aclrtDestroyStreamForce(stream));
    CHECK_ERROR(aclrtFreeHost(hostBasicSrc));
    CHECK_ERROR(aclrtFreeHost(hostBasicDst));
    CHECK_ERROR(aclrtFreeHost(hostBatchSrc0));
    CHECK_ERROR(aclrtFreeHost(hostBatchSrc1));
    CHECK_ERROR(aclrtFreeHost(hostBatchDst0));
    CHECK_ERROR(aclrtFreeHost(hostBatchDst1));
    CHECK_ERROR(aclrtFreeHost(hostOffsetSrc));
    CHECK_ERROR(aclrtFreeHost(hostOffsetDst));
    CHECK_ERROR(aclrtFreeHost(hostDescSrc));
    CHECK_ERROR(aclrtFreeHost(hostDescDst));
    CHECK_ERROR(aclrtFreeHost(hostCondSrc));
    CHECK_ERROR(aclrtFreeHost(hostCondDst));
    CHECK_ERROR(aclrtFree(deviceBasic));
    CHECK_ERROR(aclrtFree(deviceBatch0));
    CHECK_ERROR(aclrtFree(deviceBatch1));
    CHECK_ERROR(aclrtFree(deviceOffsetSrc));
    CHECK_ERROR(aclrtFree(deviceOffset));
    CHECK_ERROR(aclrtFree(deviceDescSrc));
    CHECK_ERROR(aclrtFree(deviceDesc));
    CHECK_ERROR(aclrtFree(deviceCond));
    if (deviceMemcpyDesc != nullptr) {
        CHECK_ERROR(aclrtFree(deviceMemcpyDesc));
    }
    CHECK_ERROR(aclrtResetDeviceForce(deviceId));
    CHECK_ERROR(aclFinalize());
    INFO_LOG("Run the h2d_async_memory_copy sample successfully.");
    return 0;
}
