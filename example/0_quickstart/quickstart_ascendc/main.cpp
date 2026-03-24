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
 * Quick Start: Custom Kernel (Add)
 *
 * This sample demonstrates the custom kernel path for CANN Runtime programming.
 * It loads a precompiled AscendC Add kernel binary, launches it on the device,
 * and verifies the result. This is the simplest end-to-end example of the
 * "write kernel -> load binary -> launch kernel" workflow.
 *
 * Kernel: add_custom (z = x + y, element-wise, half precision)
 * Data: 8 * 2048 = 16384 half elements per input
 */

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "acl/acl.h"
#include "utils.h"

int32_t main()
{
    constexpr uint32_t blockDim = 8;
    constexpr size_t totalElements = 8 * 2048;
    constexpr size_t dataByteSize = totalElements * sizeof(uint16_t); // half = uint16_t

    // ===================== 1. 初始化 ACL 和设备 =====================
    CHECK_ERROR(aclInit(nullptr));
    printf("ACL init successfully\n");

    int32_t deviceId = 0;
    CHECK_ERROR(aclrtSetDevice(deviceId));
    printf("Set device %d successfully\n", deviceId);

    aclrtStream stream = nullptr;
    CHECK_ERROR(aclrtCreateStream(&stream));
    printf("Create stream successfully\n");

    // ===================== 2. 准备输入数据（Host 侧） =====================
    // 使用 uint16_t 模拟 half 类型：这里填充简单的整数模式
    // half 格式: 0x3C00 = 1.0, 0x4000 = 2.0, 0x3800 = 0.5
    // 为简化验证，x 和 y 均填充为 half(1.0)，预期输出 z = half(2.0)
    constexpr uint16_t halfOne = 0x3C00; // half(1.0)
    constexpr uint16_t halfTwo = 0x4000; // half(2.0)

    uint8_t *xHost = nullptr;
    uint8_t *yHost = nullptr;
    uint8_t *zHost = nullptr;

    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&xHost), dataByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&yHost), dataByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&zHost), dataByteSize));

    // 填充输入: x[i] = 1.0h, y[i] = 1.0h
    auto *xData = reinterpret_cast<uint16_t *>(xHost);
    auto *yData = reinterpret_cast<uint16_t *>(yHost);
    for (size_t i = 0; i < totalElements; i++) {
        xData[i] = halfOne;
        yData[i] = halfOne;
    }
    printf("Input data prepared: x[i] = 1.0, y[i] = 1.0 (%zu elements)\n", totalElements);

    // ===================== 3. 分配设备内存并拷贝数据 =====================
    uint8_t *xDevice = nullptr;
    uint8_t *yDevice = nullptr;
    uint8_t *zDevice = nullptr;

    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&xDevice), dataByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&yDevice), dataByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&zDevice), dataByteSize, ACL_MEM_MALLOC_HUGE_FIRST));

    CHECK_ERROR(aclrtMemcpy(xDevice, dataByteSize, xHost, dataByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtMemcpy(yDevice, dataByteSize, yHost, dataByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    printf("Data copied to device\n");

    // ===================== 4. 加载核函数二进制 =====================
    const char *kernelBinPath = "./add_custom.o";
    aclrtBinHandle binHandle = nullptr;
    CHECK_ERROR(aclrtBinaryLoadFromFile(kernelBinPath, nullptr, &binHandle));
    printf("Kernel binary loaded from %s\n", kernelBinPath);

    // ===================== 5. 获取核函数句柄 =====================
    aclrtFuncHandle funcHandle = nullptr;
    CHECK_ERROR(aclrtBinaryGetFunction(binHandle, "add_custom", &funcHandle));
    printf("Kernel function handle obtained\n");

    // ===================== 6. 组装核函数参数 =====================
    aclrtArgsHandle argsHandle = nullptr;
    CHECK_ERROR(aclrtKernelArgsInit(funcHandle, &argsHandle));

    aclrtParamHandle paramX = nullptr;
    aclrtParamHandle paramY = nullptr;
    aclrtParamHandle paramZ = nullptr;
    CHECK_ERROR(aclrtKernelArgsAppend(argsHandle, reinterpret_cast<void **>(&xDevice), sizeof(uintptr_t), &paramX));
    CHECK_ERROR(aclrtKernelArgsAppend(argsHandle, reinterpret_cast<void **>(&yDevice), sizeof(uintptr_t), &paramY));
    CHECK_ERROR(aclrtKernelArgsAppend(argsHandle, reinterpret_cast<void **>(&zDevice), sizeof(uintptr_t), &paramZ));

    CHECK_ERROR(aclrtKernelArgsFinalize(argsHandle));
    printf("Kernel arguments assembled\n");

    // ===================== 7. 下发核函数计算任务 =====================
    CHECK_ERROR(aclrtLaunchKernelWithConfig(funcHandle, blockDim, stream, nullptr, argsHandle, nullptr));
    printf("Kernel launched (blockDim=%u)\n", blockDim);

    // ===================== 8. 同步等待完成 =====================
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    printf("Stream synchronized\n");

    // ===================== 9. 拷贝结果回 Host 并验证 =====================
    CHECK_ERROR(aclrtMemcpy(zHost, dataByteSize, zDevice, dataByteSize, ACL_MEMCPY_DEVICE_TO_HOST));

    auto *zData = reinterpret_cast<uint16_t *>(zHost);
    int errorCount = 0;
    for (size_t i = 0; i < totalElements; i++) {
        if (zData[i] != halfTwo) {
            if (errorCount < 10) {
                printf("  MISMATCH at index %zu: got 0x%04X, expected 0x%04X (2.0)\n", i, zData[i], halfTwo);
            }
            errorCount++;
        }
    }

    if (errorCount == 0) {
        printf("\nVerification PASSED: all %zu elements equal 2.0 (x + y = 1.0 + 1.0)\n", totalElements);
    } else {
        printf("\nVerification FAILED: %d / %zu elements mismatch\n", errorCount, totalElements);
    }

    // ===================== 10. 释放资源 =====================
    CHECK_ERROR(aclrtBinaryUnLoad(binHandle));
    CHECK_ERROR(aclrtFree(xDevice));
    CHECK_ERROR(aclrtFree(yDevice));
    CHECK_ERROR(aclrtFree(zDevice));
    aclrtFreeHost(xHost);
    aclrtFreeHost(yHost);
    aclrtFreeHost(zHost);
    CHECK_ERROR(aclrtDestroyStreamForce(stream));
    CHECK_ERROR(aclrtResetDeviceForce(deviceId));
    CHECK_ERROR(aclFinalize());

    printf("\nSample run successfully!\n");
    return 0;
}
