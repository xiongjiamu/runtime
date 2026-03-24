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
#include "acl/acl_rt_memory_soma.h"
#include "utils.h"

int main()
{
    const int32_t deviceId = 0; aclrtContext context = nullptr; aclrtStream stream = nullptr; aclrtMemPool memPool = nullptr; void *devPtr = nullptr;
    CHECK_ERROR(aclInit(nullptr)); CHECK_ERROR(aclrtSetDevice(deviceId)); CHECK_ERROR(aclrtCreateContext(&context, deviceId)); CHECK_ERROR(aclrtCreateStream(&stream));
    aclrtMemPoolProps poolProps = {}; poolProps.allocType = ACL_MEM_ALLOCATION_TYPE_PINNED; poolProps.handleType = ACL_MEM_HANDLE_TYPE_NONE; poolProps.location.id = static_cast<uint32_t>(deviceId); poolProps.location.type = ACL_MEM_LOCATION_TYPE_DEVICE; poolProps.maxSize = 1 << 20;
    CHECK_ERROR(aclrtMemPoolCreate(&memPool, &poolProps));
    uint64_t releaseThreshold = 512 * 1024; CHECK_ERROR(aclrtMemPoolSetAttr(memPool, ACL_RT_MEM_POOL_ATTR_RELEASE_THRESHOLD, &releaseThreshold));
    uint64_t queriedThreshold = 0; CHECK_ERROR(aclrtMemPoolGetAttr(memPool, ACL_RT_MEM_POOL_ATTR_RELEASE_THRESHOLD, &queriedThreshold)); INFO_LOG("MemPool releaseThreshold=%llu", static_cast<unsigned long long>(queriedThreshold));
    CHECK_ERROR(aclrtMemPoolMallocAsync(&devPtr, 1024, memPool, stream)); CHECK_ERROR(aclrtSynchronizeStream(stream));
    uint64_t reservedCurrent = 0; uint64_t usedCurrent = 0; CHECK_ERROR(aclrtMemPoolGetAttr(memPool, ACL_RT_MEM_POOL_ATTR_RESERVED_MEM_CURRENT, &reservedCurrent)); CHECK_ERROR(aclrtMemPoolGetAttr(memPool, ACL_RT_MEM_POOL_ATTR_USED_MEM_CURRENT, &usedCurrent)); INFO_LOG("MemPool reservedCurrent=%llu usedCurrent=%llu", static_cast<unsigned long long>(reservedCurrent), static_cast<unsigned long long>(usedCurrent));
    CHECK_ERROR(aclrtMemPoolFreeAsync(devPtr, stream)); CHECK_ERROR(aclrtSynchronizeStream(stream)); CHECK_ERROR(aclrtMemPoolDestroy(memPool)); CHECK_ERROR(aclrtDestroyStream(stream)); CHECK_ERROR(aclrtDestroyContext(context)); CHECK_ERROR(aclrtResetDeviceForce(deviceId)); CHECK_ERROR(aclFinalize()); return 0;
}