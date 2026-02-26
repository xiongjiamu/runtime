/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "kernel_dfx_dumper.h"
#include "common/thread.h"
#include "rt_inner_dfx.h"

using namespace Adx;

class KernelDfxDumperUtest: public testing::Test {
protected:
    virtual void SetUp() {
        KernelDfxDumper::Instance().UnInitProcess();
    }
    virtual void TearDown()
    {
        KernelDfxDumper::Instance().UnInitProcess();
        GlobalMockObject::verify();
    }
};

TEST_F(KernelDfxDumperUtest, Test_DfxDumper_EnableWithEnv)
{
    MOCKER_CPP(&Adx::Thread::CreateDetachTaskWithDefaultAttr).stubs().will(returnValue(EN_OK));

    (void)system("rm -rf ./Test_DfxDumper_EnableWithEnv");
    (void)system("mkdir ./Test_DfxDumper_EnableWithEnv");
    (void)system("mkdir ./Test_DfxDumper_EnableWithEnv/NoPermission");
    (void)system("chmod 400 ./Test_DfxDumper_EnableWithEnv/NoPermission");

    // 没有环境变量，不使能
    KernelDfxDumper::Instance().EnableDfxDumper();
    EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(), false);

    // 环境变量ASCEND_WORK_PATH，无效路径，不使能
    (void)setenv("ASCEND_WORK_PATH", "./Test_DfxDumper_EnableWithEnv/NoPermission/ascendWorkPath", 1);
    KernelDfxDumper::Instance().EnableDfxDumper();
    EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(), false);

    // 环境变量ASCEND_WORK_PATH，有效路径，使能
    (void)setenv("ASCEND_WORK_PATH", "./Test_DfxDumper_EnableWithEnv/ascendWorkPath", 1);
    KernelDfxDumper::Instance().EnableDfxDumper();
    EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(rtKernelDfxInfoType::RT_KERNEL_DFX_INFO_DEFAULT), true);
    EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(rtKernelDfxInfoType::RT_KERNEL_DFX_INFO_PRINTF), false);
    // EXPECT_EQ(KernelDfxDumper::Instance().GetDumpPath().empty(), false);

    KernelDfxDumper::Instance().UnInitProcess();
    (void)setenv("ASCEND_DUMP_PATH", "./Test_DfxDumper_EnableWithEnv/ascendDumpPath", 1);
    (void)setenv("ASCEND_WORK_PATH", "./Test_DfxDumper_EnableWithEnv/ascendWorkPath", 1);

    // DumpDfxConfig config;
    // KernelDfxDumper::Instance().EnableDfxDumper(config);
    // EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(rtKernelDfxInfoType::RT_KERNEL_DFX_INFO_DEFAULT), true);
    // EXPECT_EQ(KernelDfxDumper::Instance().IsEnabled(rtKernelDfxInfoType::RT_KERNEL_DFX_INFO_PRINTF), false);

    // config.

    (void)system("rm -rf ./Test_DfxDumper_EnableWithEnv");
    (void)unsetenv("ASCEND_WORK_PATH");
}