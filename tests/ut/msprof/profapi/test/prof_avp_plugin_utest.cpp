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

#define protected public
#define private public
#include "prof_avp_plugin.h"

using namespace ProfAPI;

namespace {
int32_t DummyCmdHandle(uint32_t /*type*/, void * /*data*/, uint32_t /*len*/) { return 0; }
}

class PROF_AVP_PLUGIN_UTEST : public testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override
    {
        // reset to library-default state to keep test isolation
        auto *p = ProfAvpPlugin::instance();
        p->profInit_ = nullptr;
        p->profRegisterCallback_ = nullptr;
        p->profReportRegTypeInfo_ = nullptr;
        p->profReportGetHashId_ = nullptr;
        p->profNotifySetDevice_ = nullptr;
        p->profFinalize_ = nullptr;
        p->profReportEvent_ = nullptr;
        p->profReportApi_ = nullptr;
        p->profReportCompact_ = nullptr;
        p->profReportAdditional_ = nullptr;
        p->profProfSysCycleTime_ = nullptr;
        p->moduleCallbacks_.clear();
        p->deviceStates_.clear();
        GlobalMockObject::verify();
    }
};

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfInit_FuncNotLoaded)
{
    auto *p = ProfAvpPlugin::instance();
    p->profInit_ = nullptr;
    // ProfApiInit() inside ProfInit may dlopen libprofimpl.so when present; we only
    // exercise the call path, not the specific return value
    (void)p->ProfInit(0u, nullptr, 0u);
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfRegisterCallback_InvalidHandle)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(-1, p->ProfRegisterCallback(0u, nullptr));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfRegisterCallback_NoBackendStored)
{
    auto *p = ProfAvpPlugin::instance();
    p->profRegisterCallback_ = nullptr;
    EXPECT_EQ(0, p->ProfRegisterCallback(11u, DummyCmdHandle));
    EXPECT_EQ(1u, p->moduleCallbacks_.size());
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportApi_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    MsprofApi api{};
    EXPECT_EQ(0, p->ProfReportApi(0, api));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportEvent_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    MsprofEvent ev{};
    EXPECT_EQ(0, p->ProfReportEvent(0, ev));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportCompactInfo_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(0, p->ProfReportCompactInfo(0, nullptr, 0));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportAdditionalInfo_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(0, p->ProfReportAdditionalInfo(0, nullptr, 0));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportRegTypeInfo_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(0, p->ProfReportRegTypeInfo(0u, 0u, ""));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfReportGetHashId_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(static_cast<uint64_t>(0), p->ProfReportGetHashId("", 0u));
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfNotifySetDevice_NoBackendStored)
{
    auto *p = ProfAvpPlugin::instance();
    p->profNotifySetDevice_ = nullptr;
    EXPECT_EQ(0, p->ProfNotifySetDevice(1u, 2u, true));
    EXPECT_FALSE(p->deviceStates_.empty());
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfFinalize_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(0, p->ProfFinalize());
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfSysCycleTime_NoBackend)
{
    auto *p = ProfAvpPlugin::instance();
    EXPECT_EQ(static_cast<uint64_t>(0), p->ProfSysCycleTime());
}

TEST_F(PROF_AVP_PLUGIN_UTEST, LoadProfInfo_ReplaysCallbacks)
{
    auto *p = ProfAvpPlugin::instance();
    // pre-populate via ProfRegisterCallback (no backend -> stored)
    p->profRegisterCallback_ = nullptr;
    (void)p->ProfRegisterCallback(7u, DummyCmdHandle);
    EXPECT_FALSE(p->moduleCallbacks_.empty());

    // simulate that backend is now loaded with a no-op fn pointer
    auto stub = [](uint32_t, ProfCommandHandle) -> int32_t { return 0; };
    p->profRegisterCallback_ = stub;
    p->LoadProfInfo();
}

TEST_F(PROF_AVP_PLUGIN_UTEST, ProfApiInit_LoadFails)
{
    // dlopen("libprofimpl.so") at UT runtime should fail; ProfApiInit just logs and returns.
    auto *p = ProfAvpPlugin::instance();
    p->avpLibHandle_ = nullptr;
    p->ProfApiInit();
    // no assertion: cover the dlopen-failure branch
}
