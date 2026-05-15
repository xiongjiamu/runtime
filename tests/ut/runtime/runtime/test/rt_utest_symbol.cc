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
#include "kernel/program.hpp"
#include "kernel/elf.hpp"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "raw_device.hpp"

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

    ElfProgram *CreateMockElfProgram()
    {
        ElfProgram *prog = new ElfProgram();
        prog->elfData_ = new rtElfData();
        prog->elfData_->globalSymbolMap["test_symbol"] = {0x100, sizeof(int)};
        prog->SetBinBaseAddr((void *)0x8000, 0);
        prog->SetBinAlignBaseAddr((void *)0x8000, 0);
        return prog;
    }
};

TEST_F(SymbolTest, rtRegisterVariable_Success)
{
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtRegisterVariable(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(entry, nullptr);

    delete prog;
}

TEST_F(SymbolTest, rtRegisterVariable_NullHostVar)
{
    ElfProgram *prog = CreateMockElfProgram();

    const char *deviceVarName = "test_symbol";

    rtRegisterVariable(prog, nullptr, deviceVarName, sizeof(int), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(nullptr, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    delete prog;
}

TEST_F(SymbolTest, rtRegisterVariable_NullDeviceVarName)
{
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;

    rtRegisterVariable(prog, &hostVar, nullptr, sizeof(hostVar), 0U, nullptr);

    SymbolEntry *entry = nullptr;
    rtError_t error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    delete prog;
}

TEST_F(SymbolTest, rtSymbolLookup_NullHostVar)
{
    void *devPtr = nullptr;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(nullptr, &devPtr, &size);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(SymbolTest, rtSymbolLookup_NullDevPtr)
{
    int hostVar = 0;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(&hostVar, nullptr, &size);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(SymbolTest, rtSymbolLookup_NullSize)
{
    int hostVar = 0;
    void *devPtr = nullptr;

    rtError_t error = rtSymbolLookup(&hostVar, &devPtr, nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(SymbolTest, rtSymbolLookup_SymbolNotFound)
{
    int hostVar = 0;
    void *devPtr = nullptr;
    size_t size = 0;

    rtError_t error = rtSymbolLookup(&hostVar, &devPtr, &size);
    EXPECT_EQ(error, ACL_ERROR_RT_INVALID_SYMBOL);
}

TEST_F(SymbolTest, SymbolTable_Register_Success)
{
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete prog;
}

TEST_F(SymbolTest, SymbolTable_Register_Duplicate)
{
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete prog;
}

TEST_F(SymbolTest, SymbolTable_Lookup_Success)
{
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(entry, nullptr);

    delete prog;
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
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";
    size_t symbolSize = sizeof(hostVar);

    rtError_t error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, symbolSize, 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    size_t size = 0;
    error = SymbolTable::Instance()->GetSize(&hostVar, &size);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(size, symbolSize);

    delete prog;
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
    ElfProgram *prog = CreateMockElfProgram();

    int hostVar = 0;
    const char *deviceVarName = "test_symbol";

    rtError_t error = SymbolTable::Instance()->Register(prog, &hostVar, deviceVarName, sizeof(hostVar), 0U);
    EXPECT_EQ(error, RT_ERROR_NONE);

    SymbolTable::Instance()->RemoveByBinHandle(prog);

    SymbolEntry *entry = nullptr;
    error = SymbolTable::Instance()->Lookup(&hostVar, &entry);
    EXPECT_EQ(error, RT_ERROR_INVALID_SYMBOL);

    delete prog;
}
