/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "symbol/symbol_table.hpp"
#include "runtime.hpp"
#include "context/context.hpp"
#include "common/error_message_manage.hpp"

namespace cce {
namespace runtime {

SymbolTable *SymbolTable::Instance()
{
    static SymbolTable instance;
    return &instance;
}

rtError_t SymbolTable::Register(void *binHandle, const void *hostVar, const char *deviceVarName,
                                 size_t size, uint32_t flags)
{
    NULL_PTR_RETURN_MSG_OUTER(binHandle, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(deviceVarName, RT_ERROR_INVALID_VALUE);

    Program *prog = static_cast<Program *>(binHandle);
    uint32_t symbolLength = 0U;
    const uint32_t symbolOffset = prog->SymbolOffset(deviceVarName, symbolLength);
    COND_RETURN_AND_MSG_OUTER(symbolOffset == UINT32_MAX, RT_ERROR_INVALID_SYMBOL,
        ErrorCode::EE1011, __func__, deviceVarName, "deviceVarName", "Symbol not found in binary.");

    SymbolEntry entry;
    entry.binHandle = binHandle;
    entry.hostVar = hostVar;
    entry.deviceVarName = deviceVarName;  // 直接存储编译器传入的静态字符串指针
    entry.deviceSymbolOffset = symbolOffset;
    entry.deviceSymbolSize = static_cast<uint32_t>(size);
    entry.flags = flags;

    const std::lock_guard<std::mutex> lock(mutex_);
    // Check if already registered
    auto it = symbolMap_.find(hostVar);
    if (it != symbolMap_.end()) {
        RT_LOG(RT_LOG_WARNING, "Symbol hostVar=%p already registered, will update", hostVar);
        it->second = entry;
    } else {
        symbolMap_.emplace(hostVar, entry);
    }

    RT_LOG(RT_LOG_DEBUG, "Register symbol success, hostVar=%p, deviceVarName=%s, offset=%llu, size=%llu",
        hostVar, deviceVarName, entry.deviceSymbolOffset, entry.deviceSymbolSize);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::Lookup(const void *hostVar, SymbolEntry **entry)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(entry, RT_ERROR_INVALID_VALUE);

    const std::lock_guard<std::mutex> lock(mutex_);
    auto it = symbolMap_.find(hostVar);
    COND_RETURN_AND_MSG_OUTER(it == symbolMap_.end(), RT_ERROR_INVALID_SYMBOL,
        ErrorCode::EE1011, __func__, hostVar, "hostVar", "The corresponding symbol cannot be found through hostVar.");

    *entry = &(it->second);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(devPtr, RT_ERROR_INVALID_VALUE);

    SymbolEntry *entry = nullptr;
    rtError_t error = Lookup(hostVar, &entry);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    Program *prog = static_cast<Program *>(entry->binHandle);
    // 触发 lazy load，确保二进制已加载到设备
    error = prog->CheckLoaded2Device();
    COND_RETURN_MSG_INNER(error != RT_ERROR_NONE, error,
        "Failed to load program to device for symbol lookup, hostVar=%p", hostVar);

    const void *baseAddr = prog->GetBinAlignBaseAddr(deviceId);
    NULL_PTR_RETURN_MSG_OUTER(baseAddr, RT_ERROR_PROGRAM_DATA);

    *devPtr = static_cast<void *>(const_cast<void *>(baseAddr) + entry->deviceSymbolOffset);
    RT_LOG(RT_LOG_DEBUG, "Get symbol device address, hostVar=%p, deviceId=%u, devPtr=%p",
        hostVar, deviceId, *devPtr);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::GetSize(const void *hostVar, size_t *size)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(size, RT_ERROR_INVALID_VALUE);

    SymbolEntry *entry = nullptr;
    rtError_t error = Lookup(hostVar, &entry);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    *size = static_cast<size_t>(entry->deviceSymbolSize);
    return RT_ERROR_NONE;
}

void SymbolTable::RemoveByBinHandle(void *binHandle)
{
    if (binHandle == nullptr) {
        return;
    }

    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = symbolMap_.begin(); it != symbolMap_.end(); ) {
        if (it->second.binHandle == binHandle) {
            RT_LOG(RT_LOG_DEBUG, "Remove symbol, hostVar=%p, deviceVarName=%s",
                it->first, it->second.deviceVarName);
            it = symbolMap_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace runtime
} // namespace cce