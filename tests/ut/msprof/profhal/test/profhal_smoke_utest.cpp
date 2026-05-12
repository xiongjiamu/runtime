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
#include <vector>

#include "prof_hal_api.h"
#include "prof_server_manager.h"
#include "errno/error_code.h"
#include "utils/utils.h"

using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;

class PROFHAL_SMOKE_TEST : public testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override
    {
        (void)ProfHalModuleFinalize();
    }
};

TEST_F(PROFHAL_SMOKE_TEST, GetVersion_NullPtr)
{
    EXPECT_EQ(PROFILING_FAILED, ProfHalGetVersion(nullptr));
}

TEST_F(PROFHAL_SMOKE_TEST, GetVersion_Success)
{
    uint32_t v = 0;
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalGetVersion(&v));
    EXPECT_EQ(static_cast<uint32_t>(0x1 << 16), v);
}

TEST_F(PROFHAL_SMOKE_TEST, ModuleInitialize_NullConfig)
{
    EXPECT_EQ(PROFILING_FAILED, ProfHalModuleInitialize(PROF_HAL_HELPER, nullptr, 0));
}

TEST_F(PROFHAL_SMOKE_TEST, ModuleInitialize_BelowHostId)
{
    std::vector<uint32_t> ids{0u, 1u};
    ProfHalModuleConfig cfg{};
    cfg.devIdList = ids.data();
    cfg.devIdListNums = static_cast<uint32_t>(ids.size());
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalModuleInitialize(PROF_HAL_HELPER, &cfg, sizeof(cfg)));
}

TEST_F(PROFHAL_SMOKE_TEST, ModuleInitialize_AboveHostId_Skipped)
{
    std::vector<uint32_t> ids{static_cast<uint32_t>(DEFAULT_HOST_ID),
                              static_cast<uint32_t>(DEFAULT_HOST_ID) + 1};
    ProfHalModuleConfig cfg{};
    cfg.devIdList = ids.data();
    cfg.devIdListNums = static_cast<uint32_t>(ids.size());
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalModuleInitialize(PROF_HAL_HELPER, &cfg, sizeof(cfg)));
}

TEST_F(PROFHAL_SMOKE_TEST, ModuleInitialize_UnknownModuleType)
{
    std::vector<uint32_t> ids{0u};
    ProfHalModuleConfig cfg{};
    cfg.devIdList = ids.data();
    cfg.devIdListNums = static_cast<uint32_t>(ids.size());
    // moduleType other than PROF_HAL_HELPER: branch not taken, still SUCCESS
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalModuleInitialize(999u, &cfg, sizeof(cfg)));
}

TEST_F(PROFHAL_SMOKE_TEST, ModuleFinalize_Idempotent)
{
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalModuleFinalize());
    EXPECT_EQ(PROFILING_SUCCESS, ProfHalModuleFinalize());
}

TEST_F(PROFHAL_SMOKE_TEST, SetCallbacks_AllNullAndNonNull)
{
    ProfHalSetFlushModuleCallback(nullptr);
    ProfHalSetSendDataCallback(nullptr);
    ProfHalSetHelperDirCallback(nullptr);
    ProfHalSetSendHelperDataCallback(nullptr);

    auto flushCb = []() {};
    auto sendCb = [](SHARED_PTR_ALIA<analysis::dvvp::ProfileFileChunk>) -> int32_t {
        return PROFILING_SUCCESS;
    };
    auto helperDirCb = [](const std::string) -> int32_t { return PROFILING_SUCCESS; };
    auto sendHelperCb = [](SHARED_PTR_ALIA<analysis::dvvp::ProfileFileChunk>) -> int32_t {
        return PROFILING_SUCCESS;
    };

    ProfHalSetFlushModuleCallback(flushCb);
    ProfHalSetSendDataCallback(sendCb);
    ProfHalSetHelperDirCallback(helperDirCb);
    ProfHalSetSendHelperDataCallback(sendHelperCb);
}

TEST_F(PROFHAL_SMOKE_TEST, ServerManager_DirectCalls)
{
    using namespace Dvvp::Hal::Server;
    auto *mgr = ServerManager::instance();
    ASSERT_NE(nullptr, mgr);

    std::vector<uint32_t> ids{0u};
    ProfHalModuleConfig cfg{};
    cfg.devIdList = ids.data();
    cfg.devIdListNums = static_cast<uint32_t>(ids.size());
    EXPECT_EQ(PROFILING_SUCCESS, mgr->ProfServerInit(PROF_HAL_HELPER, &cfg, sizeof(cfg)));
    EXPECT_EQ(PROFILING_SUCCESS, mgr->ProfServerFinal());

    mgr->SetFlushModuleCallback(nullptr);
    mgr->SetSendAicpuDataCallback(nullptr);
    mgr->SetHelperDirCallback(nullptr);
    mgr->SetSendHelperDataCallback(nullptr);
}
