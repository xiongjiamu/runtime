/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "acl/acl_rt.h"
#include "acl_stub.h"

using namespace testing;

class UTEST_ACL_Symbol : public Test {
public:
    void SetUp() override
    {
        Mock::VerifyAndClear((void *)(&MockFunctionTest::aclStubInstance()));
    }
    void TearDown() override
    {
        Mock::VerifyAndClear((void *)(&MockFunctionTest::aclStubInstance()));
    }
};

// aclrtGetSymbolAddress tests
TEST_F(UTEST_ACL_Symbol, GetSymbolAddress_NullSymbol)
{
    void *devPtr = nullptr;
    aclError ret = aclrtGetSymbolAddress(nullptr, &devPtr);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolAddress_NullDevPtr)
{
    int hostVar = 0;
    aclError ret = aclrtGetSymbolAddress(&hostVar, nullptr);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolAddress_SymbolNotFound)
{
    int hostVar = 0;
    void *devPtr = nullptr;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(ACL_ERROR_RT_INVALID_SYMBOL));
    aclError ret = aclrtGetSymbolAddress(&hostVar, &devPtr);
    EXPECT_EQ(ret, ACL_ERROR_RT_INVALID_SYMBOL);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolAddress_Success)
{
    int hostVar = 0;
    void *devPtr = nullptr;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtGetSymbolAddress(&hostVar, &devPtr);
    EXPECT_EQ(ret, ACL_SUCCESS);
}

// aclrtGetSymbolSize tests
TEST_F(UTEST_ACL_Symbol, GetSymbolSize_NullSymbol)
{
    size_t size = 0;
    aclError ret = aclrtGetSymbolSize(nullptr, &size);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolSize_NullSize)
{
    int hostVar = 0;
    aclError ret = aclrtGetSymbolSize(&hostVar, nullptr);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolSize_SymbolNotFound)
{
    int hostVar = 0;
    size_t size = 0;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(ACL_ERROR_RT_INVALID_SYMBOL));
    aclError ret = aclrtGetSymbolSize(&hostVar, &size);
    EXPECT_EQ(ret, ACL_ERROR_RT_INVALID_SYMBOL);
}

TEST_F(UTEST_ACL_Symbol, GetSymbolSize_Success)
{
    int hostVar = 0;
    size_t size = 0;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtGetSymbolSize(&hostVar, &size);
    EXPECT_EQ(ret, ACL_SUCCESS);
}

// aclrtMemcpyFromSymbol tests
TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_NullDst)
{
    int hostVar = 0;
    aclError ret = aclrtMemcpyFromSymbol(nullptr, 10, &hostVar, 5, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_NullSymbol)
{
    char dst[10] = {};
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, nullptr, 5, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_ZeroCount)
{
    char dst[10] = {};
    int hostVar = 0;
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, &hostVar, 0, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_CountOverDstMax)
{
    char dst[10] = {};
    int hostVar = 0;
    aclError ret = aclrtMemcpyFromSymbol(dst, 5, &hostVar, 10, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_InvalidKind)
{
    char dst[10] = {};
    int hostVar = 0;
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, &hostVar, 5, 0, (aclrtMemcpyKind)100);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_SymbolNotFound)
{
    char dst[10] = {};
    int hostVar = 0;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(ACL_ERROR_RT_INVALID_SYMBOL));
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, &hostVar, 5, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_RT_INVALID_SYMBOL);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_OffsetOverflow)
{
    char dst[10] = {};
    int hostVar = 0;
    size_t symbolSize = 5;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, &hostVar, 5, 3, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbol_Success)
{
    char dst[10] = {};
    int hostVar = 0;
    size_t symbolSize = 100;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtMemcpy(_, _, _, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtMemcpyFromSymbol(dst, 10, &hostVar, 5, 0, ACL_MEMCPY_DEVICE_TO_HOST);
    EXPECT_EQ(ret, ACL_SUCCESS);
}

// aclrtMemcpyFromSymbolAsync tests
TEST_F(UTEST_ACL_Symbol, MemcpyFromSymbolAsync_Success)
{
    char dst[10] = {};
    int hostVar = 0;
    aclrtStream stream = (aclrtStream)0x10;
    size_t symbolSize = 100;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtMemcpyAsync(_, _, _, _, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtMemcpyFromSymbolAsync(dst, 10, &hostVar, 5, 0, ACL_MEMCPY_DEVICE_TO_HOST, stream);
    EXPECT_EQ(ret, ACL_SUCCESS);
}

// aclrtMemcpyToSymbol tests
TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_NullSymbol)
{
    char src[10] = {};
    aclError ret = aclrtMemcpyToSymbol(nullptr, src, 5, 0, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_NullSrc)
{
    int hostVar = 0;
    aclError ret = aclrtMemcpyToSymbol(&hostVar, nullptr, 5, 0, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_ZeroCount)
{
    int hostVar = 0;
    char src[10] = {};
    aclError ret = aclrtMemcpyToSymbol(&hostVar, src, 0, 0, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_InvalidKind)
{
    int hostVar = 0;
    char src[10] = {};
    aclError ret = aclrtMemcpyToSymbol(&hostVar, src, 5, 0, (aclrtMemcpyKind)100);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_SymbolNotFound)
{
    int hostVar = 0;
    char src[10] = {};
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(Return(ACL_ERROR_RT_INVALID_SYMBOL));
    aclError ret = aclrtMemcpyToSymbol(&hostVar, src, 5, 0, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_ERROR_RT_INVALID_SYMBOL);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_OffsetOverflow)
{
    int hostVar = 0;
    char src[10] = {};
    size_t symbolSize = 5;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    aclError ret = aclrtMemcpyToSymbol(&hostVar, src, 5, 3, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
}

TEST_F(UTEST_ACL_Symbol, MemcpyToSymbol_Success)
{
    int hostVar = 0;
    char src[10] = {};
    size_t symbolSize = 100;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtMemcpy(_, _, _, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtMemcpyToSymbol(&hostVar, src, 5, 0, ACL_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(ret, ACL_SUCCESS);
}

// aclrtMemcpyToSymbolAsync tests
TEST_F(UTEST_ACL_Symbol, MemcpyToSymbolAsync_Success)
{
    int hostVar = 0;
    char src[10] = {};
    aclrtStream stream = (aclrtStream)0x10;
    size_t symbolSize = 100;
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
        .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));
    EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtMemcpyAsync(_, _, _, _, _, _))
        .WillOnce(Return(RT_ERROR_NONE));
    aclError ret = aclrtMemcpyToSymbolAsync(&hostVar, src, 5, 0, ACL_MEMCPY_HOST_TO_DEVICE, stream);
    EXPECT_EQ(ret, ACL_SUCCESS);
}