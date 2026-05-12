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
#include <cstdint>

#include "prof_mstx_plugin.h"

using namespace ProfApi::MstxPlugin;

class PROF_MSTX_PLUGIN_TEST : public testing::Test {};

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxMarkA_NoFuncRegistered)
{
    // singletons are default-constructed with all ptrs null; calls just early-return
    MstxMarkAImpl("hello", nullptr);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxRangeStartA_NoFuncRegistered)
{
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxRangeStartAImpl("hello", nullptr));
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxRangeEnd_NoFuncRegistered)
{
    MstxRangeEndImpl(123);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxGetToolId_Returns)
{
    uint64_t id = 0;
    MstxGetToolIdImpl(&id);
    EXPECT_NE(0u, id);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxDomainCreate_NoFuncRegistered)
{
    EXPECT_EQ(nullptr, MstxDomainCreateAImpl("dom"));
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxDomainDestroy_NoFuncRegistered)
{
    MstxDomainDestroyImpl(nullptr);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxDomainMarkA_NoFuncRegistered)
{
    MstxDomainMarkAImpl(nullptr, "msg", nullptr);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxDomainRangeStart_NoFuncRegistered)
{
    EXPECT_EQ(MSTX_INVALID_RANGE_ID, MstxDomainRangeStartAImpl(nullptr, "msg", nullptr));
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MstxDomainRangeEnd_NoFuncRegistered)
{
    MstxDomainRangeEndImpl(nullptr, 7);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, EnableMstxFunc_Both)
{
    EnableMstxFunc(PROF_MODULE_MSPROF);
    EnableMstxFunc(PROF_MODULE_MSPTI);
    EnableMstxFunc(PROF_MODULE_MSPROF);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MsprofMstxGetModuleFuncTable_Variants)
{
    MstxFuncTable outTable = nullptr;
    unsigned int outSize = 0;
    EXPECT_EQ(MSTX_SUCCESS, MsprofMstxGetModuleFuncTable(MSTX_API_MODULE_CORE, &outTable, &outSize));
    EXPECT_NE(nullptr, outTable);

    EXPECT_EQ(MSTX_SUCCESS, MsprofMstxGetModuleFuncTable(MSTX_API_MODULE_CORE_DOMAIN, &outTable, &outSize));
    EXPECT_NE(nullptr, outTable);

    EXPECT_EQ(MSTX_FAIL, MsprofMstxGetModuleFuncTable(static_cast<MstxFuncModule>(999), &outTable, &outSize));
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MsprofMstxGetModuleFuncTable_NullArgs)
{
    MstxFuncTable t = nullptr;
    unsigned int s = 0;
    EXPECT_EQ(MSTX_FAIL, MsprofMstxGetModuleFuncTable(MSTX_API_MODULE_CORE, nullptr, &s));
    EXPECT_EQ(MSTX_FAIL, MsprofMstxGetModuleFuncTable(MSTX_API_MODULE_CORE, &t, nullptr));
}

TEST_F(PROF_MSTX_PLUGIN_TEST, MsptiMstxGetModuleFuncTable_Variants)
{
    MstxFuncTable outTable = nullptr;
    unsigned int outSize = 0;
    EXPECT_EQ(MSTX_SUCCESS, MsptiMstxGetModuleFuncTable(MSTX_API_MODULE_CORE, &outTable, &outSize));
    EXPECT_NE(nullptr, outTable);

    EXPECT_EQ(MSTX_SUCCESS, MsptiMstxGetModuleFuncTable(MSTX_API_MODULE_CORE_DOMAIN, &outTable, &outSize));
    EXPECT_NE(nullptr, outTable);
}

TEST_F(PROF_MSTX_PLUGIN_TEST, GetModuleTableFunc_NullStub)
{
    // GetModuleTableFunc(nullptr) would segfault in mstx_inject; the profapi one
    // is a thin wrapper and similar behavior - only call with stub returning fail.
    auto failStub = [](MstxFuncModule, MstxFuncTable *, unsigned int *) -> int {
        return MSTX_FAIL;
    };
    EXPECT_EQ(MSTX_SUCCESS, GetModuleTableFunc(failStub));
}
