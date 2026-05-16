/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software; you can redistribute it and/or modify it under
 * the terms and conditions of the CANN Open Software License Agreement Version 2.0
 */

#include <cstdio>
#include <cstdint>
#include <unistd.h>
#include "acl/acl.h"
#include "runtime/rt_model.h"
#include "kernel_func/kernel_ops.h"

#define INFO_LOG(fmt, ...) printf("[INFO] " fmt "\n", ##__VA_ARGS__)
#define ERROR_LOG(fmt, ...) printf("[ERROR] " fmt "\n", ##__VA_ARGS__)

int main()
{
    const int32_t deviceId = 0;
    const uint32_t blockDim = 1;
    rtModel_t model = nullptr;
    rtStream_t stream = nullptr;
    rtError_t ret = RT_ERROR_NONE;

    INFO_LOG("=== Test: Trigger Monitor Thread ProcessStarsOneElementInRingBuffer ===");
    INFO_LOG("=== Goal: Trigger PrintTaskErrorInfo (line 2106) and func() (line 2111) ===");

    INFO_LOG("Step 1: Initialize ACL");
    ret = aclInit(nullptr);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclInit failed: %d", ret);
        return -1;
    }

    INFO_LOG("Step 2: Set device %d", deviceId);
    ret = aclrtSetDevice(deviceId);
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclrtSetDevice failed: %d", ret);
        aclFinalize();
        return -1;
    }

    INFO_LOG("Step 3: Create Model");
    ret = rtModelCreate(&model, 0);
    if (ret != RT_ERROR_NONE) {
        ERROR_LOG("rtModelCreate failed: %d", ret);
        aclrtResetDeviceForce(deviceId);
        aclFinalize();
        return -1;
    }

    INFO_LOG("Step 4: Set Model executor type to EXECUTOR_AICPU (key step!)");
    ret = rtModelExecutorSet(model, EXECUTOR_AICPU);
    if (ret != RT_ERROR_NONE) {
        ERROR_LOG("rtModelExecutorSet(EXECUTOR_AICPU) failed: %d", ret);
        rtModelDestroy(model);
        aclrtResetDeviceForce(deviceId);
        aclFinalize();
        return -1;
    }
    INFO_LOG("Model executor type set to EXECUTOR_AICPU (0x02)");

    INFO_LOG("Step 5: Create Stream");
    ret = rtStreamCreate(&stream, 0);
    if (ret != RT_ERROR_NONE) {
        ERROR_LOG("rtStreamCreate failed: %d", ret);
        rtModelDestroy(model);
        aclrtResetDeviceForce(deviceId);
        aclFinalize();
        return -1;
    }

    INFO_LOG("Step 6: Bind Stream to Model");
    ret = rtModelBindStream(model, stream, 0);
    if (ret != RT_ERROR_NONE) {
        ERROR_LOG("rtModelBindStream failed: %d", ret);
        rtStreamDestroy(stream);
        rtModelDestroy(model);
        aclrtResetDeviceForce(deviceId);
        aclFinalize();
        return -1;
    }

    INFO_LOG("Step 7: Launch ErrorOP kernel on the bound stream");
    INFO_LOG("This will trigger AI Core exception and write error to RingBuffer");
    ErrorOP(blockDim, stream);

    INFO_LOG("Step 8: Wait for Monitor thread to detect the error");
    INFO_LOG("Monitor thread polls RingBuffer every 1 second");
    INFO_LOG("When it finds error, it will:");
    INFO_LOG("  1. Call ProcessReportRingBuffer");
    INFO_LOG("  2. Check if stream->Model_()->GetModelExecutorType() == MODEL_EXECUTOR_AICPU");
    INFO_LOG("  3. Call ProcTaskErrorWithoutLock(nullptr, true)");
    INFO_LOG("  4. Call ProcessStarsOneElementInRingBuffer(isPrintTaskInfo=true)");
    INFO_LOG("  5. Trigger PrintTaskErrorInfo (line 2106) - Report point 1");
    INFO_LOG("  6. Trigger func() (line 2111) - Report point 2");

    INFO_LOG("Sleeping for 5 seconds to let Monitor thread process...");
    sleep(5);

    INFO_LOG("Step 9: Get recent error message to verify");
    const char *errMsg = aclGetRecentErrMsg();
    if (errMsg != nullptr && errMsg[0] != '\0') {
        INFO_LOG("=== aclGetRecentErrMsg returned ===");
        printf("----------------------------------------\n");
        printf("%s\n", errMsg);
        printf("----------------------------------------\n");
    } else {
        INFO_LOG("aclGetRecentErrMsg returned: %s", errMsg == nullptr ? "nullptr" : "empty");
    }

    INFO_LOG("Step 10: Cleanup resources");
    rtModelUnbindStream(model, stream);
    rtStreamDestroyForce(stream);
    rtModelDestroy(model);
    aclrtResetDeviceForce(deviceId);
    aclFinalize();

    INFO_LOG("=== Test completed ===");
    INFO_LOG("Check device logs for:");
    INFO_LOG("  - PrintTaskErrorInfo output (line 2106)");
    INFO_LOG("  - func() output like PrintCoreInfo (line 2111)");
    INFO_LOG("Log locations: /var/log/npu/slog/ or dmesg");

    return 0;
}