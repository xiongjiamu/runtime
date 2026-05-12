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

#define protected public
#define private public
#include "message/prof_params.h"
#include "message/message.h"
#include "json/json.h"

using namespace analysis::dvvp::message;

class PROF_PARAMS_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(PROF_PARAMS_EXTRA_TEST, DefaultConstructor)
{
    ProfileParams params;
    EXPECT_EQ("ProfileParams", params.GetStructName());
    EXPECT_FALSE(params.isCancel);
    EXPECT_EQ(-1, params.profiling_period);
    EXPECT_FALSE(params.hostProfiling);
}

TEST_F(PROF_PARAMS_EXTRA_TEST, ToObject_All)
{
    ProfileParams params;
    params.result_dir = "/some/result";
    params.app = "myapp";
    params.devices = "0,1";
    params.profiling_mode = "task-based";
    params.ai_core_profiling = "on";
    params.aiv_profiling = "on";
    params.aiv_metrics = "metric1";
    params.cpu_profiling = "on";
    params.scaleType = "opType:a";
    params.scaleName = "opName:b";

    NanoJson::Json object;
    params.ToObject(object);

    EXPECT_TRUE(object.Contains("result_dir"));
    EXPECT_TRUE(object.Contains("ai_core_profiling"));
}

TEST_F(PROF_PARAMS_EXTRA_TEST, FromObject_Roundtrip)
{
    ProfileParams params;
    params.result_dir = "/path";
    params.devices = "0";
    params.profiling_mode = "task-based";
    params.app = "app1";
    params.ai_core_profiling = "on";

    NanoJson::Json object;
    params.ToObject(object);

    ProfileParams p2;
    p2.FromObject(object);

    EXPECT_EQ(params.result_dir, p2.result_dir);
}

TEST_F(PROF_PARAMS_EXTRA_TEST, IsHostProfiling)
{
    ProfileParams params;
    EXPECT_FALSE(params.IsHostProfiling());

    params.host_cpu_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.host_cpu_profiling = "off";
    params.host_mem_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.host_mem_profiling = "off";
    params.msproftx = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.msproftx = "off";
    params.hostAllPidCpuProfiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.hostAllPidCpuProfiling = "off";
    params.hostAllPidMemProfiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.hostAllPidMemProfiling = "off";
    params.host_network_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.host_network_profiling = "off";
    params.host_disk_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.host_disk_profiling = "off";
    params.host_osrt_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());

    params.host_osrt_profiling = "off";
    params.host_platform_profiling = "on";
    EXPECT_TRUE(params.IsHostProfiling());
}

TEST_F(PROF_PARAMS_EXTRA_TEST, IsMsprofTx)
{
    ProfileParams params;
    EXPECT_FALSE(params.IsMsprofTx());
    params.msproftx = "on";
    EXPECT_TRUE(params.IsMsprofTx());
}

TEST_F(PROF_PARAMS_EXTRA_TEST, PrintAllFields)
{
    ProfileParams params;
    params.PrintAllFields();
}

TEST_F(PROF_PARAMS_EXTRA_TEST, ToObjectPart_Individual)
{
    ProfileParams params;
    NanoJson::Json obj1;
    params.ToObjectPartOne(obj1);

    NanoJson::Json obj2;
    params.ToObjectPartTwo(obj2);

    NanoJson::Json obj3;
    params.ToObjectPartThree(obj3);
}

TEST_F(PROF_PARAMS_EXTRA_TEST, FromObjectPart_Empty)
{
    ProfileParams params;
    NanoJson::Json obj1;
    params.FromObjectPartOne(obj1);

    NanoJson::Json obj2;
    params.FromObjectPartTwo(obj2);

    NanoJson::Json obj3;
    params.FromObjectPartThree(obj3);
}
