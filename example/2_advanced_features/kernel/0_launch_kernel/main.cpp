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
 * This sample demonstrates multiple kernel launch styles:
 * - simple: launch with args handle and update the output parameter via aclrtKernelArgsParaUpdate
 * - placeholder: launch the placeholder-based kernel variant
 * - v2: launch with a raw args blob through aclrtLaunchKernelV2
 * - host_args: launch with a host-side args blob through aclrtLaunchKernelWithHostArgs
 */

#include <cstdint>
#include <string>
#include "acl/acl.h"
#include "utils.h"
#include "kernel_utils.h"

namespace {
constexpr uint32_t kBlockDim = 8;
constexpr size_t kInputByteSize = 8 * 2048 * sizeof(uint16_t);
constexpr size_t kOutputByteSize = 8 * 2048 * sizeof(uint16_t);
constexpr int32_t kDeviceId = 0;
constexpr int32_t kTotalLength = 8 * 2048;
constexpr int32_t kTileNum = 8;

struct KernelBuffers {
    uint8_t *xHost = nullptr;
    uint8_t *yHost = nullptr;
    uint8_t *zHost = nullptr;
    uint8_t *xDevice = nullptr;
    uint8_t *yDevice = nullptr;
    uint8_t *zDevice = nullptr;
    uint8_t *zDeviceUpdated = nullptr;
    uint8_t *v2ArgsDevice = nullptr;
};

struct KernelLaunchContext {
    aclrtBinHandle binHandle = nullptr;
    aclrtFuncHandle funcHandle = nullptr;
    aclrtArgsHandle argsHandle = nullptr;
    aclrtParamHandle outputParamHandle = nullptr;
};

struct RawKernelArgs {
    uint8_t *xDevice;
    uint8_t *yDevice;
    uint8_t *zDevice;
};

int32_t LaunchWithHostArgsForOutput(const KernelBuffers &buffers, uint8_t *outputDevice, aclrtFuncHandle funcHandle,
    aclrtStream stream);

int32_t InitializeRuntime(aclrtStream *stream)
{
    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(kDeviceId));
    CHECK_ERROR(aclrtCreateStream(stream));
    return 0;
}

int32_t AllocateKernelBuffers(KernelBuffers *buffers)
{
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&buffers->xHost), kInputByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&buffers->yHost), kInputByteSize));
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void **>(&buffers->zHost), kOutputByteSize));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&buffers->xDevice), kInputByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&buffers->yDevice), kInputByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(aclrtMalloc(reinterpret_cast<void **>(&buffers->zDevice), kOutputByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(
        aclrtMalloc(reinterpret_cast<void **>(&buffers->zDeviceUpdated), kOutputByteSize, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ERROR(
        aclrtMalloc(reinterpret_cast<void **>(&buffers->v2ArgsDevice), sizeof(RawKernelArgs), ACL_MEM_MALLOC_HUGE_FIRST));
    return 0;
}

int32_t PrepareInputData(const KernelBuffers &buffers)
{
    size_t inputXSize = 0;
    size_t inputYSize = 0;
    if (!kernel::ReadFile("./input/input_x.bin", inputXSize, buffers.xHost, kInputByteSize) ||
        !kernel::ReadFile("./input/input_y.bin", inputYSize, buffers.yHost, kInputByteSize)) {
        return -1;
    }
    INFO_LOG("Prepared input data: xSize=%zu ySize=%zu", inputXSize, inputYSize);

    CHECK_ERROR(aclrtMemcpy(buffers.xDevice, kInputByteSize, buffers.xHost, kInputByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtMemcpy(buffers.yDevice, kInputByteSize, buffers.yHost, kInputByteSize, ACL_MEMCPY_HOST_TO_DEVICE));
    return 0;
}

const char *GetKernelBinaryPath(const std::string &mode)
{
    if (mode == "placeholder") {
        return "./out/fatbin/ascendc_kernels_placeholder/ascendc_kernels_placeholder.o";
    }
    return "./out/fatbin/ascendc_kernels_simple/ascendc_kernels_simple.o";
}

int32_t LoadKernel(const std::string &mode, KernelLaunchContext *launchContext)
{
    CHECK_ERROR(aclrtBinaryLoadFromFile(GetKernelBinaryPath(mode), nullptr, &launchContext->binHandle));
    CHECK_ERROR(aclrtBinaryGetFunction(launchContext->binHandle, "add_custom", &launchContext->funcHandle));
    return 0;
}

void PrintFunctionAttributes(aclrtFuncHandle funcHandle)
{
    int64_t kernelType = 0;
    CHECK_ERROR_WITHOUT_RETURN(aclrtGetFunctionAttribute(funcHandle, ACL_FUNC_ATTR_KERNEL_TYPE, &kernelType));
    INFO_LOG("Kernel attribute: type=%ld", kernelType);
}

int32_t BuildSimpleArgsHandle(const KernelBuffers &buffers, KernelLaunchContext *launchContext)
{
    uint8_t *xDevice = buffers.xDevice;
    uint8_t *yDevice = buffers.yDevice;
    uint8_t *zDevice = buffers.zDevice;
    aclrtParamHandle xParamHandle = nullptr;
    aclrtParamHandle yParamHandle = nullptr;

    CHECK_ERROR(aclrtKernelArgsInit(launchContext->funcHandle, &launchContext->argsHandle));
    CHECK_ERROR(aclrtKernelArgsAppend(
        launchContext->argsHandle, reinterpret_cast<void **>(&xDevice), sizeof(uintptr_t), &xParamHandle));
    CHECK_ERROR(aclrtKernelArgsAppend(
        launchContext->argsHandle, reinterpret_cast<void **>(&yDevice), sizeof(uintptr_t), &yParamHandle));
    CHECK_ERROR(
        aclrtKernelArgsAppend(
            launchContext->argsHandle,
            reinterpret_cast<void **>(&zDevice),
            sizeof(uintptr_t),
            &launchContext->outputParamHandle));
    CHECK_ERROR(aclrtKernelArgsFinalize(launchContext->argsHandle));
    return 0;
}

int32_t BuildPlaceholderArgsHandle(const KernelBuffers &buffers, KernelLaunchContext *launchContext)
{
    uint8_t *xDevice = buffers.xDevice;
    uint8_t *yDevice = buffers.yDevice;
    uint8_t *zDevice = buffers.zDevice;
    aclrtParamHandle xParamHandle = nullptr;
    aclrtParamHandle yParamHandle = nullptr;
    aclrtParamHandle zParamHandle = nullptr;
    aclrtParamHandle tilingLengthHandle = nullptr;
    aclrtParamHandle tilingNumHandle = nullptr;
    int32_t *tilingLengthHost = nullptr;
    int32_t *tilingNumHost = nullptr;

    CHECK_ERROR(aclrtKernelArgsInit(launchContext->funcHandle, &launchContext->argsHandle));
    CHECK_ERROR(aclrtKernelArgsAppend(
        launchContext->argsHandle, reinterpret_cast<void **>(&xDevice), sizeof(uintptr_t), &xParamHandle));
    CHECK_ERROR(aclrtKernelArgsAppend(
        launchContext->argsHandle, reinterpret_cast<void **>(&yDevice), sizeof(uintptr_t), &yParamHandle));
    CHECK_ERROR(aclrtKernelArgsAppend(
        launchContext->argsHandle, reinterpret_cast<void **>(&zDevice), sizeof(uintptr_t), &zParamHandle));
    CHECK_ERROR(aclrtKernelArgsAppendPlaceHolder(launchContext->argsHandle, &tilingLengthHandle));
    CHECK_ERROR(aclrtKernelArgsAppendPlaceHolder(launchContext->argsHandle, &tilingNumHandle));
    CHECK_ERROR(aclrtKernelArgsGetPlaceHolderBuffer(
        launchContext->argsHandle, tilingLengthHandle, sizeof(int32_t), reinterpret_cast<void **>(&tilingLengthHost)));
    CHECK_ERROR(aclrtKernelArgsGetPlaceHolderBuffer(
        launchContext->argsHandle, tilingNumHandle, sizeof(int32_t), reinterpret_cast<void **>(&tilingNumHost)));
    *tilingLengthHost = kTotalLength;
    *tilingNumHost = kTileNum;
    CHECK_ERROR(aclrtKernelArgsFinalize(launchContext->argsHandle));
    return 0;
}

aclError LaunchWithArgsHandleRaw(const KernelLaunchContext &launchContext, aclrtStream stream)
{
    aclrtLaunchKernelAttrValue attrValue = {};
    attrValue.schemMode = 1U;

    aclrtLaunchKernelAttr attrs[1] = {};
    attrs[0].id = ACL_RT_LAUNCH_KERNEL_ATTR_SCHEM_MODE;
    attrs[0].value = attrValue;

    aclrtLaunchKernelCfg cfg = {};
    cfg.attrs = attrs;
    cfg.numAttrs = 1U;

    return aclrtLaunchKernelWithConfig(
        launchContext.funcHandle,
        kBlockDim,
        stream,
        &cfg,
        launchContext.argsHandle,
        nullptr);
}

int32_t LaunchWithArgsHandle(const KernelLaunchContext &launchContext, aclrtStream stream)
{
    aclError launchRet = LaunchWithArgsHandleRaw(launchContext, stream);
    if (launchRet != ACL_SUCCESS) {
        ERROR_LOG(
            "Operation failed: aclrtLaunchKernelWithConfig(launchContext.funcHandle, kBlockDim, stream, &cfg, "
            "launchContext.argsHandle, nullptr) returned error code %d",
            static_cast<int32_t>(launchRet));
        return -1;
    }
    return 0;
}

int32_t LaunchWithUpdatedArgs(const KernelBuffers &buffers, KernelLaunchContext *launchContext, aclrtStream stream)
{
    uint8_t *zDeviceUpdated = buffers.zDeviceUpdated;
    CHECK_ERROR(aclrtKernelArgsParaUpdate(
        launchContext->argsHandle,
        launchContext->outputParamHandle,
        &zDeviceUpdated,
        sizeof(zDeviceUpdated)));

    aclError launchRet = LaunchWithArgsHandleRaw(*launchContext, stream);
    if (launchRet == ACL_SUCCESS) {
        return 0;
    }
    if (launchRet == ACL_ERROR_RT_PARAM_INVALID) {
        WARN_LOG(
            "aclrtLaunchKernelWithConfig is rejected by the current runtime for argsHandle launches; "
            "falling back to aclrtLaunchKernelWithHostArgs for compatibility");
        return LaunchWithHostArgsForOutput(buffers, buffers.zDeviceUpdated, launchContext->funcHandle, stream);
    }

    ERROR_LOG(
        "Operation failed: aclrtLaunchKernelWithConfig(launchContext.funcHandle, kBlockDim, stream, &cfg, "
        "launchContext.argsHandle, nullptr) returned error code %d",
        static_cast<int32_t>(launchRet));
    return -1;
}

int32_t LaunchWithV2(const KernelBuffers &buffers, aclrtFuncHandle funcHandle, aclrtStream stream)
{
    RawKernelArgs rawArgs = {buffers.xDevice, buffers.yDevice, buffers.zDeviceUpdated};
    // aclrtLaunchKernelV2 expects the packed args blob to reside in device memory.
    CHECK_ERROR(
        aclrtMemcpy(buffers.v2ArgsDevice, sizeof(rawArgs), &rawArgs, sizeof(rawArgs), ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ERROR(aclrtLaunchKernelV2(funcHandle, kBlockDim, buffers.v2ArgsDevice, sizeof(rawArgs), nullptr, stream));
    return 0;
}

int32_t LaunchWithHostArgs(const KernelBuffers &buffers, aclrtFuncHandle funcHandle, aclrtStream stream)
{
    RawKernelArgs rawArgs = {buffers.xDevice, buffers.yDevice, buffers.zDeviceUpdated};
    CHECK_ERROR(aclrtLaunchKernelWithHostArgs(funcHandle, kBlockDim, stream, nullptr, &rawArgs, sizeof(rawArgs), nullptr, 0));
    return 0;
}

int32_t LaunchWithHostArgsForOutput(const KernelBuffers &buffers, uint8_t *outputDevice, aclrtFuncHandle funcHandle,
    aclrtStream stream)
{
    RawKernelArgs rawArgs = {buffers.xDevice, buffers.yDevice, outputDevice};
    CHECK_ERROR(aclrtLaunchKernelWithHostArgs(funcHandle, kBlockDim, stream, nullptr, &rawArgs, sizeof(rawArgs), nullptr, 0));
    return 0;
}

uint8_t *SelectOutputDeviceBuffer(const std::string &mode, const KernelBuffers &buffers)
{
    if (mode == "simple" || mode == "v2" || mode == "host_args") {
        return buffers.zDeviceUpdated;
    }
    return buffers.zDevice;
}

int32_t CopyOutputToHost(const std::string &mode, const KernelBuffers &buffers, aclrtStream stream)
{
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    CHECK_ERROR(aclrtMemcpy(
        buffers.zHost,
        kOutputByteSize,
        SelectOutputDeviceBuffer(mode, buffers),
        kOutputByteSize,
        ACL_MEMCPY_DEVICE_TO_HOST));
    kernel::WriteFile("./output/output_z.bin", buffers.zHost, kOutputByteSize);
    return 0;
}

void Cleanup(const KernelBuffers &buffers, const KernelLaunchContext &launchContext, aclrtStream stream)
{
    if (launchContext.binHandle != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtBinaryUnLoad(launchContext.binHandle));
    }
    if (buffers.xDevice != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(buffers.xDevice));
    }
    if (buffers.yDevice != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(buffers.yDevice));
    }
    if (buffers.zDevice != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(buffers.zDevice));
    }
    if (buffers.zDeviceUpdated != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(buffers.zDeviceUpdated));
    }
    if (buffers.v2ArgsDevice != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFree(buffers.v2ArgsDevice));
    }
    if (buffers.xHost != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFreeHost(buffers.xHost));
    }
    if (buffers.yHost != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFreeHost(buffers.yHost));
    }
    if (buffers.zHost != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtFreeHost(buffers.zHost));
    }
    if (stream != nullptr) {
        CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(stream));
    }
    CHECK_ERROR_WITHOUT_RETURN(aclrtResetDeviceForce(kDeviceId));
    CHECK_ERROR_WITHOUT_RETURN(aclFinalize());
}

int32_t RunKernelLaunchSample(const std::string &mode)
{
    aclrtStream stream = nullptr;
    KernelBuffers buffers;
    KernelLaunchContext launchContext;

    if (InitializeRuntime(&stream) != 0) {
        return -1;
    }
    if (AllocateKernelBuffers(&buffers) != 0) {
        Cleanup(buffers, launchContext, stream);
        return -1;
    }
    if (PrepareInputData(buffers) != 0) {
        Cleanup(buffers, launchContext, stream);
        return -1;
    }
    if (LoadKernel(mode, &launchContext) != 0) {
        Cleanup(buffers, launchContext, stream);
        return -1;
    }

    PrintFunctionAttributes(launchContext.funcHandle);

    int32_t launchRet = 0;
    if (mode == "simple") {
        launchRet = BuildSimpleArgsHandle(buffers, &launchContext);
        if (launchRet == 0) {
            launchRet = LaunchWithUpdatedArgs(buffers, &launchContext, stream);
        }
    } else if (mode == "placeholder") {
        launchRet = BuildPlaceholderArgsHandle(buffers, &launchContext);
        if (launchRet == 0) {
            launchRet = LaunchWithArgsHandle(launchContext, stream);
        }
    } else if (mode == "v2") {
        launchRet = LaunchWithV2(buffers, launchContext.funcHandle, stream);
    } else if (mode == "host_args") {
        launchRet = LaunchWithHostArgs(buffers, launchContext.funcHandle, stream);
    } else {
        ERROR_LOG("Unsupported run mode: %s", mode.c_str());
        Cleanup(buffers, launchContext, stream);
        return -1;
    }

    if (launchRet != 0 || CopyOutputToHost(mode, buffers, stream) != 0) {
        Cleanup(buffers, launchContext, stream);
        return -1;
    }

    INFO_LOG("Kernel launch mode %s completed successfully", mode.c_str());
    Cleanup(buffers, launchContext, stream);
    return 0;
}
} // namespace

int32_t main(int32_t argc, char *argv[])
{
    std::string mode = "simple";
    if (argc > 1 && argv[1] != nullptr) {
        mode = argv[1];
    }
    return RunKernelLaunchSample(mode);
}
