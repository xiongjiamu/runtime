/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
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
};

// ============================================================================
// rtRegisterVariable 测试
// ============================================================================
TEST_F(SymbolTest, rtRegisterVariable_Success)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    // rtRegisterVariable 成功场景
    rtRegisterVariable(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U, nullptr);

    // 清理符号表
    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, rtRegisterVariable_NullBinHandle)
{
    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    // binHandle 为 nullptr，不做任何操作（void 函数）
    rtRegisterVariable(nullptr, &hostVar, deviceVarName, sizeof(hostVar), 0U, nullptr);
}

TEST_F(SymbolTest, rtRegisterVariable_NullHostVar)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    const char *deviceVarName = "test_symbol";

    // hostVar 为 nullptr，不做任何操作
    rtRegisterVariable(binHandle, nullptr, deviceVarName, sizeof(hostVar), 0U, nullptr);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, rtRegisterVariable_NullDeviceVarName)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;

    // deviceVarName 为 nullptr，不做任何操作
    rtRegisterVariable(binHandle, &hostVar, nullptr, sizeof(hostVar), 0U, nullptr);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

// ============================================================================
// rtSymbolLookup 测试
// ============================================================================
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

// ============================================================================
// SymbolTable::Register 测试
// ============================================================================
TEST_F(SymbolTest, SymbolTable_Register_Success)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, SymbolTable_Register_Duplicate)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    // 第一次注册
    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    // 重复注册：跳过，返回 RT_ERROR_NONE
    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

// ============================================================================
// SymbolTable::Lookup 测试
// ============================================================================
TEST_F(SymbolTest, SymbolTable_Lookup_Success)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(entry, nullptr);

    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, SymbolTable_Lookup_NotFound)
{
    int hostVar = 0;
    SymbolEntry *entry = nullptr;

    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);
}

// ============================================================================
// SymbolTable::GetSize 测试
// ============================================================================
TEST_F(SymbolTest, SymbolTable_GetSize_Success)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";
    size_t symbolSize = sizeof(hostVar);

    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, symbolSize, 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    size_t size = 0;
    error = SymbolTable::Instance()->GetSize(&hostVar, &size);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(size, symbolSize);

    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, SymbolTable_GetSize_NotFound)
{
    int hostVar = 0;
    size_t size = 0;

    rtError_t error = SymbolTable::Instance()->GetSize(&hostVar, &size);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);
}

// ============================================================================
// SymbolTable::RemoveByBinHandle 测试
// ============================================================================
TEST_F(SymbolTest, SymbolTable_RemoveByBinHandle_Success)
{
    rtError_t error;
    rtDevBinary_t devBin;
    void *binHandle = nullptr;

    devBin.magic = RT_DEV_BINARY_MAGIC_ELF;
    devBin.version = 2;
    devBin.data = (void *)elf_o;
    devBin.length = elf_o_len;

    error = rtDevBinaryRegister(&devBin, &binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    error = SymbolTable::Instance()->Register(binHandle, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    // 移除符号
    SymbolTable::Instance()->RemoveByBinHandle(binHandle);

    // 移除后查找失败
    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    error = rtDevBinaryUnRegister(binHandle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(SymbolTest, SymbolTable_RemoveByBinHandle_NullHandle)
{
    // nullptr 不做任何操作
    SymbolTable::Instance()->RemoveByBinHandle(nullptr);
}