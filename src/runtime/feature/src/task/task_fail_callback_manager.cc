/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "inc/task_fail_callback_manager.hpp"
#include "drv/driver.hpp"
#include "utils/osal.hpp"
#include "kernel/kernel.hpp"

namespace cce {
namespace runtime {

namespace {
constexpr uint32_t CRC_CHECK_RATIO_LARGE = 25U;
constexpr uint32_t CRC_CHECK_RATIO_MEDIUM = 50U;
constexpr uint32_t MAX_CHECK_SIZE = 1024U * 1024U;
constexpr uint32_t FULL_CHECK_THRESHOLD = 256U * 1024U;
constexpr uint32_t MEDIUM_CHECK_THRESHOLD = 1024U * 1024U;

static uint32_t CalculateCrc32(const void *data, uint32_t size)
{
    if (data == nullptr || size == 0) {
        return 0U;
    }

    const uint8_t *bytes = static_cast<const uint8_t *>(data);
    uint32_t crc = 0xFFFFFFFFU;

    for (uint32_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (uint32_t j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ ((crc & 0x01) ? 0xEDB88320U : 0);
        }
    }

    return ~crc;
}

static void *AllocateTempBuffer(const Device *device, uint32_t checkSize)
{
    Driver *driver = device->Driver_();
    void *tempBuffer = nullptr;
    rtError_t error = driver->HostMemAlloc(&tempBuffer, static_cast<uint64_t>(checkSize), device->Id_());
    if (error != RT_ERROR_NONE || tempBuffer == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Failed to allocate host memory for memory check, size=%u, error=%u", checkSize, error);
        return nullptr;
    }

    return tempBuffer;
}

static void FreeTempBuffer(const Device *device, void *tempBuffer)
{
    if (tempBuffer == nullptr || device == nullptr) {
        return;
    }
    Driver *driver = device->Driver_();
    (void)driver->HostMemFree(tempBuffer);
}

static uint32_t CalculateCheckSize(uint64_t binarySize)
{
    if (binarySize == 0) {
        return 0U;
    }

    if (binarySize <= FULL_CHECK_THRESHOLD) {
        return static_cast<uint32_t>(binarySize);
    }

    if (binarySize <= MEDIUM_CHECK_THRESHOLD) {
        return static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO_MEDIUM / 100);
    }

    uint32_t checkSize = static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO_LARGE / 100);
    if (checkSize > MAX_CHECK_SIZE) {
        checkSize = MAX_CHECK_SIZE;
    }

    return checkSize;
}

static uint32_t CalculateDeviceCrc(const Device *device, void *deviceAddr, void *tempBuffer, uint32_t checkSize)
{
    Driver *driver = device->Driver_();
    rtError_t error = driver->MemCopySync(
        tempBuffer, static_cast<uint64_t>(checkSize), deviceAddr, static_cast<uint64_t>(checkSize),
        RT_MEMCPY_DEVICE_TO_HOST);

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to copy device memory to host, error=%u", error);
        return 0U;
    }

    uint32_t deviceCrc32 = CalculateCrc32(tempBuffer, checkSize);
    return deviceCrc32;
}

static void CheckSingleKernelMemoryCorruption(Program *program, const Kernel *kernel, const Device *device, uint32_t deviceId, const char *kernelName)
{
    if (kernel == nullptr) {
        return;
    }

    uint32_t kernelOffset = kernel->Offset_();
    uint32_t kernelLength = 0U;
    uint32_t kernelLength2 = 0U;
    kernel->GetKernelLength(kernelLength, kernelLength2);

    if (kernelLength == 0) {
        RT_LOG(RT_LOG_INFO, "Kernel length is 0, skip memory corruption check for kernel=%s", kernelName);
        return;
    }

    uint32_t checkSize = CalculateCheckSize(kernelLength);

    const void *binaryData = program->GetBinary();
    if (binaryData == nullptr) {
        RT_LOG(RT_LOG_INFO, "Binary data is nullptr, skip memory corruption check");
        return;
    }

    const uint8_t *hostKernelAddr = static_cast<const uint8_t *>(binaryData) + kernelOffset;
    uint32_t hostCrc32 = CalculateCrc32(hostKernelAddr, checkSize);

    void *deviceBaseAddr = program->GetBinBaseAddr(deviceId);
    if (deviceBaseAddr == nullptr) {
        RT_LOG(RT_LOG_INFO, "Device memory address is nullptr, skip kernel memory corruption check");
        return;
    }

    void *deviceKernelAddr = static_cast<uint8_t *>(deviceBaseAddr) + kernelOffset;

    void *tempBuffer = AllocateTempBuffer(device, checkSize);
    if (tempBuffer == nullptr) {
        return;
    }

    uint32_t deviceCrc32 = CalculateDeviceCrc(device, deviceKernelAddr, tempBuffer, checkSize);
    if (deviceCrc32 != 0U && hostCrc32 != deviceCrc32) {
        RT_LOG(RT_LOG_ERROR, "Kernel memory corruption detected! kernel=%s, device_id=%u, kernelOffset=%u, kernelLength=%u, checkSize=%u(%.2f%%), hostCrc=0x%08x, deviceCrc=0x%08x",
            kernelName, deviceId, kernelOffset, kernelLength, checkSize, (checkSize * 100.0) / kernelLength, hostCrc32, deviceCrc32);
    } else {
        RT_LOG(RT_LOG_INFO, "Kernel memory check passed, kernel=%s, device_id=%u, kernelOffset=%u, kernelLength=%u, checkSize=%u, hostCrc=0x%08x, deviceCrc=0x%08x",
            kernelName, deviceId, kernelOffset, kernelLength, checkSize, hostCrc32, deviceCrc32);
    }

    FreeTempBuffer(device, tempBuffer);
}

static void CheckKernelMemoryCorruption(Program *program, const Device *device, uint32_t deviceId, rtExceptionArgsInfo_t *kernelInfo)
{
    if (program == nullptr) {
        return;
    }

    const char *kernelName = "unknown";
    const Kernel *kernel = nullptr;

    if (kernelInfo != nullptr && kernelInfo->exceptionKernelInfo.kernelName != nullptr) {
        kernelName = kernelInfo->exceptionKernelInfo.kernelName;
        kernel = program->GetKernelByName(kernelName);
    }

    if (kernel != nullptr) {
        CheckSingleKernelMemoryCorruption(program, kernel, device, deviceId, kernelName);
    } else {
        RT_LOG(RT_LOG_INFO, "Kernel not found by name=%s, skip single kernel memory check", kernelName);
    }
}
}  // namespace

void TaskFailCallBackNotify(rtExceptionInfo_t *const exceptionInfo)
{
    const uint32_t realDeviceId = exceptionInfo->deviceid;
    (void)Runtime::Instance()->GetUserDevIdByDeviceId(realDeviceId, &exceptionInfo->deviceid);
    TaskFailCallBackManager::Instance().Notify(exceptionInfo);
    OpTaskFailCallbackNotify(exceptionInfo);

    Device *dev = Runtime::Instance()->GetDevice(realDeviceId, 0, false);
    COND_RETURN_VOID(dev == nullptr, "dev is nullptr");

    auto& exceptionRegMap = dev->GetExceptionRegMap();
    std::pair<uint32_t, uint32_t> key = {exceptionInfo->streamid, exceptionInfo->taskid};
    std::lock_guard<std::mutex> lock(dev->GetExceptionRegMutex());
    auto it = exceptionRegMap.find(key);
    if (it != exceptionRegMap.end()) {
        (void)exceptionRegMap.erase(it);
    }

    rtBinHandle binHandle = nullptr;
    rtExceptionArgsInfo_t *kernelInfo = nullptr;

    if (exceptionInfo->expandInfo.type == RT_EXCEPTION_AICORE) {
        binHandle = exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin;
        kernelInfo = &(exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs);
    } else if (exceptionInfo->expandInfo.type == RT_EXCEPTION_FUSION &&
        exceptionInfo->expandInfo.u.fusionInfo.type == RT_FUSION_AICORE_AICPU) {
        binHandle = exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin;
        kernelInfo = &(exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs);
    }

    if (binHandle != nullptr) {
        Program *program = RtPtrToPtr<Program *>(binHandle);
        CheckKernelMemoryCorruption(program, dev, realDeviceId, kernelInfo);
    }
}

rtError_t TaskFailCallBackReg(const char_t *regName, void *callback, void *args,
    TaskFailCallbackType type)
{
    return TaskFailCallBackManager::Instance().RegTaskFailCallback(regName, callback, args, type);
}

rtError_t XpuTaskFailCallbackReg(const char_t *regName, void *callback)
{
    return XpuTaskFailCallBackManager::Instance().RegXpuTaskFailCallback(regName, callback);
}

void OpTaskFailCallbackNotify(rtExceptionInfo_t *const exceptionInfo)
{
    rtBinHandle binHandle;

    if (exceptionInfo->expandInfo.type == RT_EXCEPTION_AICORE) {
        binHandle = exceptionInfo->expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin;
    } else if (exceptionInfo->expandInfo.type == RT_EXCEPTION_FUSION &&
        exceptionInfo->expandInfo.u.fusionInfo.type == RT_FUSION_AICORE_AICPU) {
        binHandle = exceptionInfo->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin;
    } else {
        binHandle = nullptr;
    }
    
    if (binHandle == nullptr) {
        return;
    }
    
    Program *program = RtPtrToPtr<Program *>(binHandle);
    auto callback = program->opExceptionCallback_;
    void *userData = program->opExceptionCallbackUserData_;
    if (callback != nullptr) {
        RT_LOG(RT_LOG_ERROR, "excute binary exception callback, binHandle=%p, binHandle_id=%u, stream_id=%u, task_id=%u, retcode=%u",
            program, program->Id_(), exceptionInfo->streamid, exceptionInfo->taskid, exceptionInfo->retcode);
        callback(exceptionInfo, userData);
    }
}

rtError_t OpTaskFailCallbackReg(Program *binHandle, void *callback, void *userData)
{
    if (binHandle->opExceptionCallback_ != nullptr) {
        RT_LOG(RT_LOG_INFO, "the callback in the current binHandle has already been assigned, binHandle=%p, binHandle_id=%u, callback=%p",
            binHandle, binHandle->Id_(), binHandle->opExceptionCallback_);
    }

    binHandle->opExceptionCallback_ = RtPtrToPtr<rtOpExceptionCallback>(callback);
    binHandle->opExceptionCallbackUserData_ = userData;
    
    RT_LOG(RT_LOG_INFO, "reg binary exception callback success, binHandle=%p, binHandle_id=%u, callback=%p, userData=%p",
            binHandle, binHandle->Id_(), callback, userData);
    
    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce
