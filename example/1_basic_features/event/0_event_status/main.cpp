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
#include "utils.h"
#include "acl/acl.h"
#include "kernel_func/kernel_ops.h"

int main()
{
    const int32_t deviceId = 0;
    const uint32_t blockDim = 1;
    uint32_t num = 0;
    uint32_t *numDevice = nullptr;
    const size_t size = sizeof(uint32_t);
    aclrtContext context = nullptr;
    aclrtStream stream = nullptr;
    aclrtEvent event = nullptr;
    aclrtEventRecordedStatus eventStatus = ACL_EVENT_RECORDED_STATUS_NOT_READY;

    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(deviceId));
    CHECK_ERROR(aclrtCreateContext(&context, deviceId));
    CHECK_ERROR(aclrtCreateStream(&stream));
    CHECK_ERROR(aclrtSetStreamFailureMode(stream, ACL_STOP_ON_FAILURE));
    CHECK_ERROR(aclrtCreateEvent(&event));

    CHECK_ERROR(aclrtQueryEventStatus(event, &eventStatus));
    INFO_LOG("After create event, current event status is %d.", eventStatus);

    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&numDevice), size, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMemcpy(numDevice, size, &num, size, ACL_MEMCPY_HOST_TO_DEVICE));
    INFO_LOG("Applied resource successfully, begin assigning task.");
    INFO_LOG("Begin a long task.");
    LongOP(blockDim, stream, numDevice);
    CHECK_ERROR(aclrtRecordEvent(event, stream));

    CHECK_ERROR(aclrtQueryEventStatus(event, &eventStatus));
    INFO_LOG("0 is incompleted, 1 is completed.");
    INFO_LOG("After record but before synchronize, current event status is %d.", eventStatus);

    CHECK_ERROR(aclrtSynchronizeEvent(event));
    CHECK_ERROR(aclrtQueryEventStatus(event, &eventStatus));
    INFO_LOG("After synchronize, current event status is %d.", eventStatus);

    CHECK_ERROR(aclrtMemcpy(&num, size, numDevice, size, ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("The answer is %d.", num);

    CHECK_ERROR(aclrtFree(numDevice));
    CHECK_ERROR(aclrtDestroyEvent(event));
    CHECK_ERROR(aclrtDestroyStreamForce(stream));
    CHECK_ERROR(aclrtDestroyContext(context));
    CHECK_ERROR(aclrtResetDeviceForce(deviceId));
    aclFinalize();
    INFO_LOG("Resource cleanup completed.");
    INFO_LOG("Run the event_status sample successfully.");
    return 0;
}
