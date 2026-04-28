/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_SYMBOL_TABLE_HPP__
#define CCE_RUNTIME_SYMBOL_TABLE_HPP__

#include <map>
#include <string>
#include <mutex>
#include "base.hpp"
#include "kernel/program.hpp"

namespace cce {
namespace runtime {

// Symbol flags definition
constexpr uint32_t RT_VAR_FLAG_EXT = 0x01U;    // external symbol
constexpr uint32_t RT_VAR_FLAG_GLOBAL = 0x02U; // global symbol

// Symbol entry structure
struct SymbolEntry {
    void *binHandle;              // Program pointer
    const void *hostVar;          // Host symbol pointer (key)
    std::string deviceVarName;    // Device symbol name
    uint64_t deviceSymbolOffset;  // Device symbol offset (from Program::SymbolOffset)
    uint64_t deviceSymbolSize;    // Symbol size
    uint32_t flags;               // Symbol attribute flags
};

// Symbol table manager (singleton)
class SymbolTable : public NoCopy {
public:
    static SymbolTable *Instance();

    // Register symbol
    rtError_t Register(void *binHandle, const void *hostVar, const char *deviceVarName,
                       size_t size, uint32_t flags);

    // Lookup symbol by host variable pointer
    rtError_t Lookup(const void *hostVar, SymbolEntry **entry);

    // Get symbol device address
    rtError_t GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr);

    // Get symbol size
    rtError_t GetSize(const void *hostVar, size_t *size);

    // Remove symbols by binHandle (called when Program is destroyed)
    void RemoveByBinHandle(void *binHandle);

private:
    SymbolTable() = default;
    ~SymbolTable() = default;

    std::map<const void *, SymbolEntry> symbolMap_;  // hostVar -> SymbolEntry
    std::mutex mutex_;
};

} // namespace runtime
} // namespace cce

#endif // CCE_RUNTIME_SYMBOL_TABLE_HPP__