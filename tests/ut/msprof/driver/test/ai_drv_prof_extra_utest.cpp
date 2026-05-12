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
#include <memory>
#include <string>
#include <vector>

#define protected public
#define private public
#include "ai_drv_prof_api.h"
#include "ai_drv_dev_api.h"
#include "errno/error_code.h"
#include "message/prof_params.h"

using namespace analysis::dvvp::driver;
using namespace analysis::dvvp::message;
using namespace analysis::dvvp::common::error;

class AI_DRV_PROF_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvGetChannels)
{
    DrvProfChannelsInfo channels;
    channels.deviceId = -1;
    EXPECT_EQ(PROFILING_FAILED, DrvGetChannels(channels));

    channels.deviceId = 0;
    EXPECT_EQ(PROFILING_SUCCESS, DrvGetChannels(channels));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, ChannelsMgr)
{
    DrvChannelsMgr mgr;
    EXPECT_EQ(PROFILING_SUCCESS, mgr.GetAllChannels(0));

    EXPECT_FALSE(mgr.ChannelIsValid(99, PROF_CHANNEL_AI_CORE));

    bool valid = mgr.ChannelIsValid(0, PROF_CHANNEL_AI_CORE);
    (void)valid;
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, AiDrvProfApiCtor)
{
    AiDrvProfApi api;
    (void)api;
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvPeripheralStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    cfg.configP = nullptr;
    cfg.configSize = 0;
    EXPECT_EQ(PROFILING_SUCCESS, DrvPeripheralStart(cfg));
    EXPECT_TRUE(cfg.startSuccess);
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvTscpuStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    std::vector<std::string> events = {"0x1", "0x2"};
    EXPECT_EQ(PROFILING_SUCCESS, DrvTscpuStart(cfg, events));

    std::vector<std::string> empty;
    EXPECT_EQ(PROFILING_SUCCESS, DrvTscpuStart(cfg, empty));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvAicoreStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    std::vector<int32_t> cores = {0, 1};
    std::vector<std::string> events = {"0x1", "0x2"};
    EXPECT_EQ(PROFILING_SUCCESS, DrvAicoreStart(cfg, cores, events));

    std::vector<std::string> tooMany(64, "0x1");
    EXPECT_EQ(PROFILING_FAILED, DrvAicoreStart(cfg, cores, tooMany));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvAicoreTaskBasedStart)
{
    std::vector<std::string> events = {"0x1", "0x2"};
    EXPECT_EQ(PROFILING_SUCCESS, DrvAicoreTaskBasedStart(0, PROF_CHANNEL_AI_CORE, events));

    std::vector<std::string> tooMany(64, "0x1");
    EXPECT_EQ(PROFILING_FAILED, DrvAicoreTaskBasedStart(0, PROF_CHANNEL_AI_CORE, tooMany));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvAicpuStart)
{
    EXPECT_EQ(PROFILING_SUCCESS, DrvAicpuStart(0, PROF_CHANNEL_AICPU));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvPackSocPmuSize)
{
    EXPECT_GT(DrvPackSocPmuSize("HA:0x1"), 0U);
    EXPECT_GT(DrvPackSocPmuSize("HA:0x1;MATA:0x2"), 0U);
    EXPECT_GT(DrvPackSocPmuSize("SMMU:0x3"), 0U);
    EXPECT_GT(DrvPackSocPmuSize("NOC:0x4"), 0U);
    EXPECT_GT(DrvPackSocPmuSize("0x1,0x2"), 0U);  // no ":"
    EXPECT_GT(DrvPackSocPmuSize("HA:0x1;MATA:0x2;SMMU:0x3;NOC:0x4"), 0U);
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvPackSocPmuParam)
{
    constexpr size_t configSize = 1024;
    uint8_t buf[configSize] = {0};
    size_t pos = 0;
    DrvPackSocPmuParam("HA:0x1,0x2", buf, configSize, pos);
    EXPECT_GT(pos, 0U);

    pos = 0;
    DrvPackSocPmuParam("MATA:0x3", buf, configSize, pos);
    EXPECT_GT(pos, 0U);

    pos = 0;
    DrvPackSocPmuParam("SMMU:0x4", buf, configSize, pos);
    EXPECT_GT(pos, 0U);

    pos = 0;
    DrvPackSocPmuParam("NOC:0x5", buf, configSize, pos);
    EXPECT_GT(pos, 0U);

    pos = 0;
    DrvPackSocPmuParam("0x6", buf, configSize, pos);
    EXPECT_GT(pos, 0U);
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvCopyTlvOverflow)
{
    uint8_t buf[16] = {0};
    size_t pos = 0;
    DrvCopySocPmuTlv(SocPmuTlvType::SOC_PMU_HA_CFG, buf, 16, pos);
    EXPECT_GT(pos, 0U);

    pos = 14;  // near end
    DrvCopySocPmuTlv(SocPmuTlvType::SOC_PMU_NOC_CFG, buf, 16, pos);

    pos = 0;
    std::vector<std::string> events = {"0x1", "0x2"};
    DrvCopySocPmuParam(events, buf, 16, pos);

    pos = 0;
    DrvCopySocPmuNocParam(events, buf, 1024, pos);
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvSocPmuTaskStart)
{
    std::string events = "HA:0x1";
    EXPECT_EQ(PROFILING_SUCCESS, DrvSocPmuTaskStart(0, PROF_CHANNEL_AI_CORE, events));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvL2CacheTaskStart)
{
    std::vector<std::string> events = {"0x1", "0x2"};
    EXPECT_EQ(PROFILING_SUCCESS, DrvL2CacheTaskStart(0, PROF_CHANNEL_AI_CORE, events));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvSetTsCommandType)
{
    TsTsFwProfileConfigT cfg;
    EXPECT_EQ(PROFILING_FAILED, DrvSetTsCommandType(cfg, nullptr));

    auto params = std::make_shared<ProfileParams>();
    EXPECT_EQ(PROFILING_SUCCESS, DrvSetTsCommandType(cfg, params));

    params->ts_task_track = "on";
    params->ts_cpu_usage = "on";
    params->ai_core_status = "on";
    params->ts_timeline = "on";
    params->ai_vector_status = "on";
    params->ts_keypoint = "on";
    params->ts_memcpy = "on";
    params->taskTsfw = "on";
    EXPECT_EQ(PROFILING_SUCCESS, DrvSetTsCommandType(cfg, params));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvTsFwStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    EXPECT_EQ(PROFILING_FAILED, DrvTsFwStart(cfg, nullptr));

    auto params = std::make_shared<ProfileParams>();
    EXPECT_EQ(PROFILING_SUCCESS, DrvTsFwStart(cfg, params));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvStarsSocLogStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    EXPECT_EQ(PROFILING_FAILED, DrvStarsSocLogStart(cfg, nullptr));

    auto params = std::make_shared<ProfileParams>();
    EXPECT_EQ(PROFILING_SUCCESS, DrvStarsSocLogStart(cfg, params));

    params->stars_acsq_task = "on";
    params->taskBlock = "on";
    params->taskBlockShink = "on";
    EXPECT_EQ(PROFILING_SUCCESS, DrvStarsSocLogStart(cfg, params));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvFftsAccProfileStart)
{
    DrvPeripheralProfileCfg cfg;
    cfg.profDeviceId = 0;
    cfg.profChannel = PROF_CHANNEL_AI_CORE;
    cfg.profSamplePeriod = 10;
    cfg.profSamplePeriodHi = 20;
    cfg.cfgMode = 3;
    cfg.aicMode = 0xd;
    cfg.aivMode = 0xa;

    StarsAccProfileConfigT inCfg;
    (void)memset_s(&inCfg, sizeof(inCfg), 0, sizeof(inCfg));
    inCfg.aicScale = 0;
    cfg.configP = &inCfg;

    std::vector<int32_t> aicCores = {0, 1};
    std::vector<std::string> aicEvents = {"0x1", "0x2"};
    std::vector<int32_t> aivCores = {0};
    std::vector<std::string> aivEvents = {"0x3"};

    EXPECT_EQ(PROFILING_SUCCESS, DrvFftsProfileStart(cfg, aicCores, aicEvents, aivCores, aivEvents));
    EXPECT_EQ(PROFILING_SUCCESS, DrvAccProfileStart(cfg, aicCores, aicEvents, aivCores, aivEvents));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvCcuInstrHwtsFmkAdprofStart)
{
    EXPECT_EQ(PROFILING_SUCCESS, DrvCcuStart(0, PROF_CHANNEL_AI_CORE));
    EXPECT_EQ(PROFILING_SUCCESS, DrvInstrProfileStart(0, PROF_CHANNEL_AI_CORE, nullptr, 0));
    EXPECT_EQ(PROFILING_SUCCESS, DrvHwtsLogStart(0, PROF_CHANNEL_HWTS_LOG));
    EXPECT_EQ(PROFILING_SUCCESS, DrvFmkDataStart(0, PROF_CHANNEL_HWTS_LOG));
    EXPECT_EQ(PROFILING_SUCCESS, DrvAdprofStart(0, PROF_CHANNEL_AI_CORE));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvStartStop)
{
    prof_start_para para = {};
    para.channel_type = PROF_TS_TYPE;
    EXPECT_EQ(PROF_OK, DrvStart(0, PROF_CHANNEL_AI_CORE, &para));

    EXPECT_EQ(PROFILING_SUCCESS, DrvStop(0, PROF_CHANNEL_AI_CORE));
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvChannelReadPoll)
{
    EXPECT_EQ(PROFILING_FAILED, DrvChannelRead(0, PROF_CHANNEL_AI_CORE, nullptr, 0));

    uint8_t buf[256] = {0};
    int32_t r = DrvChannelRead(0, PROF_CHANNEL_AI_CORE, buf, sizeof(buf));
    (void)r;

    EXPECT_EQ(PROFILING_FAILED, DrvChannelPoll(nullptr, 0, 0));

    struct prof_poll_info infoBuf[1] = {};
    int32_t pr = DrvChannelPoll(infoBuf, 1, 0);
    (void)pr;
}

TEST_F(AI_DRV_PROF_EXTRA_TEST, DrvProfFlush)
{
    uint32_t bufSize = 0;
    int32_t r = DrvProfFlush(0, 0, bufSize);
    (void)r;
}
