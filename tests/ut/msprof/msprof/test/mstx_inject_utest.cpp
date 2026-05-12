/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include <string>

#define protected public
#define private public
#include "mstx_inject.h"
#include "mstx_data_handler.h"
#include "mstx_domain_mgr.h"

using namespace MsprofMstxApi;
using namespace Collector::Dvvp::Mstx;

class MSTX_INJECT_TEST : public testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(MSTX_INJECT_TEST, MstxMarkA_NotStarted_EarlyReturn)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    MstxMarkAFunc("hello", nullptr);
}

TEST_F(MSTX_INJECT_TEST, MstxRangeStartA_NotStarted_ReturnsInvalid)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxRangeStartAFunc("hello", nullptr));
}

TEST_F(MSTX_INJECT_TEST, MstxRangeEnd_NotStarted_EarlyReturn)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    MstxRangeEndFunc(123);
}

TEST_F(MSTX_INJECT_TEST, MstxDomainCreate_InvalidName)
{
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc(nullptr));
    // first char in invalid set: '=' '+' '-' '@' '\0'
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc("=evil"));
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc("+plus"));
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc("-minus"));
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc("@at"));
}

TEST_F(MSTX_INJECT_TEST, MstxDomainCreate_NameTooLong)
{
    std::string longName(2048, 'x');
    EXPECT_EQ(nullptr, MstxDomainCreateAFunc(longName.c_str()));
}

TEST_F(MSTX_INJECT_TEST, MstxDomainMarkA_NotStarted_EarlyReturn)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    MstxDomainMarkAFunc(nullptr, "msg", nullptr);
}

TEST_F(MSTX_INJECT_TEST, MstxDomainRangeStart_NotStarted_ReturnsInvalid)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    EXPECT_EQ(MSTX_INVALID_RANGE_ID,
              MstxDomainRangeStartAFunc(nullptr, "msg", nullptr));
}

TEST_F(MSTX_INJECT_TEST, MstxDomainRangeEnd_NotStarted_EarlyReturn)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(false));
    MstxDomainRangeEndFunc(nullptr, 9);
}

TEST_F(MSTX_INJECT_TEST, MstxDomainDestroy_NullHandle)
{
    MstxDomainDestroyFunc(nullptr);
}

TEST_F(MSTX_INJECT_TEST, InitInjectionMstx_NullArg)
{
    // GetModuleTableFunc dereferences its function pointer; only InitInjectionMstx
    // has an explicit nullptr guard.
    EXPECT_NE(0, InitInjectionMstx(nullptr));
}

TEST_F(MSTX_INJECT_TEST, MstxMark_InvalidMsg)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&MstxDomainMgr::IsDomainEnabled)
        .stubs()
        .will(returnValue(true));
    // null msg + leading-invalid-char msg should be rejected by GetMsgPtrToSave
    MstxMarkAFunc(nullptr, nullptr);
    MstxMarkAFunc("=bad", nullptr);
}

TEST_F(MSTX_INJECT_TEST, MstxRangeStart_InvalidMsg)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&MstxDomainMgr::IsDomainEnabled)
        .stubs()
        .will(returnValue(true));
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxRangeStartAFunc(nullptr, nullptr));
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxRangeStartAFunc("=bad", nullptr));
}

TEST_F(MSTX_INJECT_TEST, MstxMark_DomainDisabled)
{
    MOCKER_CPP(&MstxDataHandler::IsStart)
        .stubs()
        .will(returnValue(true));
    MOCKER_CPP(&MstxDomainMgr::IsDomainEnabled)
        .stubs()
        .will(returnValue(false));
    // even with a valid msg, disabled domain returns early
    MstxMarkAFunc("hello", nullptr);
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxRangeStartAFunc("hello", nullptr));
}
