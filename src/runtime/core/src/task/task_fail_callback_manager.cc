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
#include "runtime.hpp"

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

static void *AllocateTempBuffer(const Device *device, uint32_t memoryCheckSize)
{
    Driver *driver = device->Driver_();
    void *hostTempBuffer = nullptr;
    rtError_t error = driver->HostMemAlloc(&hostTempBuffer, static_cast<uint64_t>(memoryCheckSize), device->Id_());
    if (error != RT_ERROR_NONE || hostTempBuffer == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Failed to allocate host memory for memory check, size=%u, error=%u", memoryCheckSize, error);
        return nullptr;
    }

    return hostTempBuffer;
}

static void FreeTempBuffer(const Device *device, void *hostTempBuffer)
{
    if (hostTempBuffer == nullptr || device == nullptr) {
        return;
    }
    Driver *driver = device->Driver_();
    (void)driver->HostMemFree(hostTempBuffer);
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

    uint32_t memoryCheckSize = static_cast<uint32_t>(binarySize * CRC_CHECK_RATIO_LARGE / 100);
    if (memoryCheckSize > MAX_CHECK_SIZE) {
        memoryCheckSize = MAX_CHECK_SIZE;
    }

    return memoryCheckSize;
}

static uint32_t CalculateDeviceCrc(const Device *device, void *deviceAddr, void *hostTempBuffer, uint32_t memoryCheckSize)
{
    Driver *driver = device->Driver_();
    rtError_t error = driver->MemCopySync(
        hostTempBuffer, static_cast<uint64_t>(memoryCheckSize), deviceAddr, static_cast<uint64_t>(memoryCheckSize),
        RT_MEMCPY_DEVICE_TO_HOST);

    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Failed to copy device memory to host, error=%u", error);
        return 0U;
    }

    uint32_t deviceCrcValue = CalculateCrc32(hostTempBuffer, memoryCheckSize);
    return deviceCrcValue;
}

static uint32_t CalcHostCrc32(Program *program, uint32_t offset, uint32_t memoryCheckSize)
{
    const void *binaryData = program->GetBinary();
    if (binaryData == nullptr) {
        return 0U;
    }
    const uint8_t *hostAddr = static_cast<const uint8_t *>(binaryData) + offset;
    return CalculateCrc32(hostAddr, memoryCheckSize);
}

static uint32_t CalcDeviceCrc32(const Device *device, Program *program, uint32_t deviceId, uint32_t offset, 
    uint32_t memoryCheckSize, uint8_t *firstBytes = nullptr, uint32_t firstBytesSize = 0U)
{
    void *deviceBaseAddr = program->GetBinBaseAddr(deviceId);
    if (deviceBaseAddr == nullptr) {
        return 0U;
    }

    void *hostTempBuffer = AllocateTempBuffer(device, memoryCheckSize);
    if (hostTempBuffer == nullptr) {
        return 0U;
    }

    void *deviceKernelAddr = static_cast<uint8_t *>(deviceBaseAddr) + offset;
    uint32_t deviceCrcValue = CalculateDeviceCrc(device, deviceKernelAddr, hostTempBuffer, memoryCheckSize);
    
    if (firstBytes != nullptr && firstBytesSize > 0U && memoryCheckSize >= firstBytesSize) {
        const uint8_t *buffer = static_cast<const uint8_t *>(hostTempBuffer);
        for (uint32_t i = 0U; i < firstBytesSize; i++) {
            firstBytes[i] = buffer[i];
        }
    }
    
    FreeTempBuffer(device, hostTempBuffer);
    return deviceCrcValue;
}

static bool CheckMemorySegment(Program *program, const Device *device, 
    uint32_t deviceId, uint32_t offset, uint32_t length)
{
    uint32_t memoryCheckSize = CalculateCheckSize(length);
    
    const void *binaryData = program->GetBinary();
    uint32_t binarySize = program->GetBinarySize();
    void *deviceBaseAddr = program->GetBinBaseAddr(deviceId);
    
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] ========== Memory Layout Analysis ==========");
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] Program Info: program=%p, programId=%u, binaryData=%p, binarySize=%u",
        program, program->Id_(), binaryData, binarySize);
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] Device Memory: deviceId=%u, deviceBaseAddr=%p",
        deviceId, deviceBaseAddr);
    
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] All Device BaseAddrs: dev0=%p, dev1=%p, dev2=%p, dev3=%p, dev4=%p, dev5=%p, dev6=%p, dev7=%p",
        program->GetBinBaseAddr(0), program->GetBinBaseAddr(1), 
        program->GetBinBaseAddr(2), program->GetBinBaseAddr(3),
        program->GetBinBaseAddr(4), program->GetBinBaseAddr(5),
        program->GetBinBaseAddr(6), program->GetBinBaseAddr(7));
    
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] Kernel Segment: offset=%u, length=%u, checkSize=%u",
        offset, length, memoryCheckSize);
    
    if (binaryData == nullptr) {
        RT_LOG(RT_LOG_ERROR, "[CRC Debug] binaryData is nullptr, skip check");
        return true;
    }
    if (deviceBaseAddr == nullptr) {
        RT_LOG(RT_LOG_ERROR, "[CRC Debug] deviceBaseAddr is nullptr, skip check");
        return true;
    }
    if (offset >= binarySize) {
        RT_LOG(RT_LOG_ERROR, 
            "[CRC Debug] Invalid offset! offset=%u >= binarySize=%u, skip check",
            offset, binarySize);
        return true;
    }
    
    const uint8_t *hostAddr = static_cast<const uint8_t *>(binaryData) + offset;
    void *deviceKernelAddr = static_cast<uint8_t *>(deviceBaseAddr) + offset;
    
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] Address Mapping:");
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug]   Host:   binary_=%p + offset=%u = hostAddr=%p",
        binaryData, offset, hostAddr);
    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug]   Device: baseAddr_=%p + offset=%u = deviceKernelAddr=%p",
        deviceBaseAddr, offset, deviceKernelAddr);
    
    if (memoryCheckSize >= 4U) {
        RT_LOG(RT_LOG_INFO, 
            "[CRC Debug] Host first 4 bytes: 0x%02x 0x%02x 0x%02x 0x%02x",
            hostAddr[0], hostAddr[1], hostAddr[2], hostAddr[3]);
    }
    
    uint32_t hostCrcValue = CalculateCrc32(hostAddr, memoryCheckSize);
    
    uint8_t deviceFirstBytes[4] = {0U, 0U, 0U, 0U};
    uint32_t deviceCrcValue = CalcDeviceCrc32(device, program, deviceId, offset, memoryCheckSize,
        deviceFirstBytes, 4U);

    if (memoryCheckSize >= 4U) {
        RT_LOG(RT_LOG_INFO, 
            "[CRC Debug] Device first 4 bytes: 0x%02x 0x%02x 0x%02x 0x%02x",
            deviceFirstBytes[0], deviceFirstBytes[1], deviceFirstBytes[2], deviceFirstBytes[3]);
    }

    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] CRC Result: hostCrc=0x%x, deviceCrc=0x%x, match=%s",
        hostCrcValue, deviceCrcValue, (hostCrcValue == deviceCrcValue) ? "yes" : "no");

    if (deviceCrcValue != 0U && hostCrcValue != deviceCrcValue) {
        RT_LOG(RT_LOG_ERROR, "Memory corruption! offset=%u, len=%u, hostCrc=0x%x, devCrc=0x%x",
            offset, length, hostCrcValue, deviceCrcValue);
        return false;
    }
    return true;
}

static void CheckSingleKernelMemoryCorruption(Program *program, const Kernel *kernel, const Device *device, 
    uint32_t deviceId, const char *kernelName)
{
    if (kernel == nullptr) {
        return;
    }

    uint32_t aicSegmentLength = 0U;
    uint32_t aivSegmentLength = 0U;
    kernel->GetKernelLength(aicSegmentLength, aivSegmentLength);

    RT_LOG(RT_LOG_INFO, 
        "[CRC Debug] CheckSingleKernelMemoryCorruption: kernel=%s, offset1=%u, offset2=%u, "
        "aicLen=%u, aivLen=%u, program=%p, deviceId=%u",
        kernelName, kernel->Offset_(), kernel->Offset2_(), 
        aicSegmentLength, aivSegmentLength, program, deviceId);

    if (aicSegmentLength == 0 && aivSegmentLength == 0) {
        RT_LOG(RT_LOG_INFO, "Skip check for kernel=%s", kernelName);
        return;
    }

    if (aicSegmentLength > 0) {
        bool aicResult = CheckMemorySegment(program, device, deviceId, kernel->Offset_(), aicSegmentLength);
        if (!aicResult) {
            RT_LOG(RT_LOG_ERROR, "Kernel AIC segment memory corruption! kernel=%s", kernelName);
        }
    }

    if (aivSegmentLength > 0) {
        bool aivResult = CheckMemorySegment(program, device, deviceId, kernel->Offset2_(), aivSegmentLength);
        if (!aivResult) {
            RT_LOG(RT_LOG_ERROR, "Kernel AIV segment memory corruption! kernel=%s", kernelName);
        }
    }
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
        
        if (kernel == nullptr) {
            Runtime *runtime = Runtime::Instance();
            if (runtime != nullptr) {
                const void *stubFunc = runtime->StubFuncLookup(kernelName);
                if (stubFunc != nullptr) {
                    kernel = runtime->KernelLookup(stubFunc);
                }
            }
            
            if (kernel != nullptr) {
                RT_LOG(RT_LOG_INFO, 
                    "Kernel found in global kernelTable by name=%s (legacy rtFunctionRegister API)", 
                    kernelName);
            } else {
                RT_LOG(RT_LOG_INFO, 
                    "Kernel not found by name=%s in both program kernelNameMap_ and global kernelTable_", 
                    kernelName);
            }
        }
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
