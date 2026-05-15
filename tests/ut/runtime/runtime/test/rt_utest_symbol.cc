/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "runtime/rt.h"
#include "runtime/kernel.h"
#include "runtime/inner_kernel.h"
#include "kernel/symbol_table.hpp"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "raw_device.hpp"
#include "data/elf.h"

using namespace testing;
using namespace cce::runtime;

class SymbolTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "symbol test start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "symbol test end" << std::endl;
    }

    virtual void SetUp()
    {
        rtSetDevice(0);
    }

    virtual void TearDown()
    {
        rtDeviceReset(0);
        GlobalMockObject::verify();
    }

    rtError_t RegisterBinary()
    {
        rtDevBinary_t devBin;
        devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
        devBin.version = 2;
        devBin.data = (void *)elf_o;
        devBin.length = elf_o_len;
        binHandle_ = nullptr;
        rtError_t error = rtDevBinaryRegister(&devBin, &binHandle_);
        EXPECT_EQ(error, RT_ERROR_NONE);
        return error;
    }

    void UnregisterBinary()
    {
        if (binHandle_ != nullptr) {
            SymbolTable::Instance()->RemoveByBinHandle(binHandle_);
            rtDevBinaryUnRegister(binHandle_);
            binHandle_ = nullptr;
        }
    }

    void *binHandle_;
};

TEST_F(SymbolTest, rtRegisterVariable_Success)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtRegisterVariable(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(entry, nullptr);

    UnregisterBinary();
}

TEST_F(SymbolTest, rtRegisterVariable_NullHostVar)
{
    RegisterBinary();

    const char *deviceVarName = "test_symbol";

    rtRegisterVariable(binHandle_, nullptr, deviceVarName, sizeof(int), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(nullptr, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    UnregisterBinary();
}

TEST_F(SymbolTest, rtRegisterVariable_NullDeviceVarName)
{
    RegisterBinary();

    int hostVar = 0;

    rtRegisterVariable(binHandle_, &hostVar, nullptr, sizeof(hostVar), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    UnregisterBinary();
}

TEST_F(SymbolTest, rtSymbolLookup_NullHostVar)
{
    void *devPtr = nullptr;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(nullptr, &devPtr, &size);
    EXPECT_EQ(error, RT_ERROR_INVALID_PARAM);
}

TEST_F(SymbolTest, rtSymbolLookup_NullDevPtr)
{
    int hostVar = 0;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(&hostVar, nullptr, &size);
    EXPECT_EQ(error, RT_ERROR_INVALID_PARAM);
}

TEST_F(SymbolTest, rtSymbolLookup_NullSize)
{
    int hostVar = 0;
    void *devPtr = nullptr;

    rtError_t error = rtSymbolLookup(&hostVar, &devPtr, nullptr);
    EXPECT_EQ(error, RT_ERROR_INVALID_PARAM);
}

TEST_F(SymbolTest, rtSymbolLookup_SymbolNotFound)
{
    int hostVar = 0;
    void *devPtr = nullptr;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(&hostVar, &devPtr, &size);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);
}

TEST_F(SymbolTest, SymbolTable_Register_Success)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    UnregisterBinary();
}

TEST_F(SymbolTest, SymbolTable_Register_Duplicate)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    UnregisterBinary();
}

TEST_F(SymbolTest, SymbolTable_Lookup_Success)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(entry, nullptr);

    UnregisterBinary();
}

TEST_F(SymbolTest, SymbolTable_Lookup_NotFound)
{
    int hostVar = 0;
    SymbolEntry *entry = nullptr;

    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);
}

TEST_F(SymbolTest, SymbolTable_GetSize_Success)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";
    size_t symbolSize = sizeof(hostVar);

    rtError_t error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, symbolSize, 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    size_t size = 0;
    error = SymbolTable::Instance()->GetSize(&hostVar, &size);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(size, symbolSize);

    UnregisterBinary();
}

TEST_F(SymbolTest, SymbolTable_GetSize_NotFound)
{
    int hostVar = 0;
    size_t size = 0;

    rtError_t error = SymbolTable::Instance()->GetSize(&hostVar, &size);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);
}

TEST_F(SymbolTest, SymbolTable_RemoveByBinHandle_Success)
{
    RegisterBinary();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(binHandle_, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolTable::Instance()->RemoveByBinHandle(binHandle_);

    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    rtDevBinaryUnRegister(binHandle_);
    binHandle_ = nullptr;
}
