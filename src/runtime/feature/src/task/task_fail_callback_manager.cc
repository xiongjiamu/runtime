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

namespace cce {
namespace runtime {

namespace {
constexpr uint32_t CRC_CHECK_RATIO = 25U;
constexpr uint32_t MAX_CHECK_SIZE = 1024U * 1024U;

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

static void *AllocateTempBuffer(uint32_t checkSize)
{
    void *tempBuffer = malloc(checkSize);
    if (tempBuffer == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Failed to allocate temp buffer for memory check, size=%u", checkSize);
        return nullptr;
    }

    return tempBuffer;
}

static void CalculateHostCrc(
    Program *program, uint32_t *hostCrc32, uint64_t *binarySize)
{
    const void *binaryData = program->GetBinary();
    *binarySize = program->GetBinarySize();

    if (binaryData == nullptr || *binarySize == 0) {
        return;
    }

    *hostCrc32 = CalculateCrc32(binaryData, static_cast<uint32_t>(*binarySize));
    RT_LOG(RT_LOG_INFO, "Calculate host binary CRC, size=%llu, crc=0x%08x", *binarySize, *hostCrc32);
}

static void *GetDeviceAddr(Program *program, uint32_t deviceId)
{
    void *deviceAddr = program->GetBinBaseAddr(deviceId);
    if (deviceAddr == nullptr) {
        RT_LOG(RT_LOG_INFO, "Device memory address is nullptr, skip kernel memory corruption check");
        return nullptr;
    }

    return deviceAddr;
}

static uint32_t CalculateCheckSize(uint64_t binarySize)
{
    uint32_t checkSize = static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO / 100);
    if (checkSize > MAX_CHECK_SIZE) {
        checkSize = MAX_CHECK_SIZE;
    }
    if (checkSize == 0) {
        checkSize = 256U;
    }

    return checkSize;
}

static void LogMemoryCorruption(
    const char *kernelName, uint32_t deviceId, uint64_t binarySize,
    uint32_t hostCrc32, void *deviceAddr, uint32_t checkSize, uint32_t deviceCrc32)
{
    RT_LOG(RT_LOG_ERROR, "==================== Kernel Memory Diagnostic Info ====================");
    RT_LOG(RT_LOG_ERROR, "Kernel Name: %s", kernelName);
    RT_LOG(RT_LOG_ERROR, "Device ID: %u", deviceId);
    RT_LOG(RT_LOG_ERROR, "Binary Size: %llu bytes", binarySize);
    RT_LOG(RT_LOG_ERROR, "Device Address: 0x%p", deviceAddr);
    RT_LOG(RT_LOG_ERROR, "Host CRC32: 0x%08x", hostCrc32);
    RT_LOG(RT_LOG_ERROR, "Device CRC32: 0x%08x", deviceCrc32);
    RT_LOG(RT_LOG_ERROR, "Check Size: %u bytes (%.2f%% of total)", checkSize, (checkSize * 100.0) / binarySize);
    RT_LOG(RT_LOG_ERROR, "CRC Check Result: FAILED - Memory corruption detected!");
    RT_LOG(RT_LOG_ERROR, "====================================================================");
}

static void CheckKernelMemoryCorruption(
    Program *program, const Device *device, uint32_t deviceId, rtExceptionArgsInfo_t *kernelInfo)
{
    if (program == nullptr) {
        return;
    }

    uint64_t binarySize = 0ULL;
    uint32_t hostCrc32 = 0U;
    CalculateHostCrc(program, &hostCrc32, &binarySize);

    void *deviceAddr = GetDeviceAddr(program, deviceId);
    if (deviceAddr == nullptr) {
        return;
    }

    uint32_t checkSize = CalculateCheckSize(binarySize);

    void *tempBuffer = AllocateTempBuffer(checkSize);
    if (tempBuffer == nullptr) {
        return;
    }

    Driver *driver = device->Driver_();
    rtError_t error = driver->MemCopySync(
        tempBuffer, static_cast<uint64_t>(checkSize), deviceAddr, static_cast<uint64_t>(checkSize),
        RT_MEMCPY_DEVICE_TO_HOST);

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to copy device memory to host, error=%u", error);
        free(tempBuffer);
        return;
    }

    uint32_t deviceCrc32 = CalculateCrc32(tempBuffer, checkSize);
    RT_LOG(RT_LOG_INFO, "Calculate device binary CRC, size=%u, crc=0x%08x", checkSize, deviceCrc32);

    if (hostCrc32 != deviceCrc32) {
        const char *kernelName = "unknown";
        if (kernelInfo != nullptr && kernelInfo->exceptionKernelInfo.kernelName != nullptr) {
            kernelName = kernelInfo->exceptionKernelInfo.kernelName;
        }

        LogMemoryCorruption(kernelName, deviceId, binarySize, hostCrc32, deviceAddr, checkSize, deviceCrc32);
    }

    free(tempBuffer);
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
