/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <cstdio>
#include <cstdio>
#include <cstdlib>

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#include "runtime/rt.h"
#include "runtime.hpp"
#include "context.hpp"
#include "kernel.hpp"
#include "stream.hpp"
#include "npu_driver.hpp"
#include "api.hpp"
#include "aicpu_c.hpp"

using namespace testing;
using namespace cce::runtime;

class CloudV2AicpuKernelLaunchTest : public testing::Test {
protected:
    static void SetUpTestCase() {}

    static void TearDownTestCase() {}

    void SetUp() override
    {
        std::cout << "CloudV2AicpuKernelLaunchTest SetUp" << std::endl;
        rtSetDevice(0);
        std::cout << "CloudV2AicpuKernelLaunchTest SetUp end" << std::endl;
    }

    void TearDown() override
    {
        std::cout << "CloudV2AicpuKernelLaunchTest TearDown" << std::endl;
        GlobalMockObject::verify();
        rtDeviceReset(0);
        std::cout << "CloudV2AicpuKernelLaunchTest TearDown end" << std::endl;
    }
};

TEST_F(CloudV2AicpuKernelLaunchTest, CPU_KERNEL_LAUNCH_TEST)
{
    rtError_t error = RT_ERROR_NONE;
    Context* ctx = nullptr;
    Stream* stream = nullptr;

    Device* device = Runtime::Instance()->GetDevice(0, 0);
    MOCKER_CPP_VIRTUAL(device, &Device::SubmitTask)
        .stubs()
        .will(returnValue(0))   // 第 1 次调用：返回 0
        .then(returnValue(0))   // 第 2 次调用：返回 0
        .then(returnValue(-1)); // 第 3 次调用：返回 -1

    Api* api = Api::Instance();
    error = api->ContextGetCurrent(&ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream = ctx->DefaultStream_();
    char soName[] = "libDvpp.so";
    char kernelName[] = "DvppResize";
    rtKernelLaunchNames_t name = {soName, kernelName, ""};
    uint64_t arg = 0x1234567890;
    rtArgsEx_t argsInfo = {};
    argsInfo.args = static_cast<void*>(&arg);
    argsInfo.argsSize = sizeof(arg);
    error = StreamLaunchCpuKernel(&name, 1, &argsInfo, stream, RT_KERNEL_DEFAULT);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchCpuKernel(&name, 1, &argsInfo, stream, RT_KERNEL_HOST_ONLY);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchCpuKernel(&name, 1, &argsInfo, stream, RT_KERNEL_HOST_ONLY);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(CloudV2AicpuKernelLaunchTest, CPU_KERNEL_LAUNCH_EX_TEST)
{
    rtError_t error = RT_ERROR_NONE;
    Context* ctx = nullptr;
    Stream* stream = nullptr;

    Device* device = Runtime::Instance()->GetDevice(0, 0);
    MOCKER_CPP_VIRTUAL(device, &Device::SubmitTask)
        .stubs()
        .will(returnValue(0))   // 第 1 次调用：返回 0
        .then(returnValue(-1)); // 第 2 次调用：返回 -1

    Api* api = Api::Instance();
    error = api->ContextGetCurrent(&ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream = ctx->DefaultStream_();
    uint64_t arg = 0x1234567890;
    auto args = static_cast<void*>(&arg);
    auto argsSize = sizeof(arg);
    error = StreamLaunchKernelEx(args, argsSize, RT_KERNEL_DEFAULT, stream);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchKernelEx(args, argsSize, RT_KERNEL_DEFAULT, stream);
    EXPECT_NE(error, RT_ERROR_NONE);
}

/*
 * test entry: Context::LaunchCpuKernelExWithArgs
 * test conditions:
 *     1.cpu args load with args size: 8 bytes;
 *     2.use UmaArgLoder::argAllocator_;
 *     3.mock H2D args copy and dev mem alloc;
 *     4.return success;
 */
TEST_F(CloudV2AicpuKernelLaunchTest, CPU_KERNEL_LAUNCH_EX_WITH_ARGS_TEST_00)
{
    rtError_t error = RT_ERROR_NONE;
    Context* ctx = nullptr;
    Stream* stream = nullptr;
    Api* api = Api::Instance();
    void* memBase = reinterpret_cast<void*>(100);
    NpuDriver* rawDrv = new NpuDriver();

    MOCKER(memcpy_s).stubs().will(returnValue(nullptr));
    MOCKER_CPP_VIRTUAL(rawDrv, &NpuDriver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memBase, sizeof(memBase)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));

    Device* device = Runtime::Instance()->GetDevice(0, 0);
    MOCKER_CPP_VIRTUAL(device, &Device::SubmitTask)
        .stubs()
        .will(returnValue(0))   // 第 1 次调用：返回 0
        .then(returnValue(-1))  // 第 1 次调用：返回 0
        .then(returnValue(0))   // 第 2 次调用：返回 0
        .then(returnValue(-1)); // 第 3 次调用：返回 -1

    error = api->ContextGetCurrent(&ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream = ctx->DefaultStream_();
    uint64_t arg = 0x1234567890;
    rtAicpuArgsEx_t argsInfo = {};
    argsInfo.args = static_cast<void*>(&arg);
    argsInfo.argsSize = sizeof(arg);

    error = StreamLaunchCpuKernelExWithArgs(
        1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream->SetIsHasPcieBarFlag(true);
    error = StreamLaunchCpuKernelExWithArgs(
        1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);

    PlainProgram stubProg(Program::MACH_AI_CPU);
    Program* program = &stubProg;
    int32_t fun1;
    Kernel* k1 = new Kernel(&fun1, "f1", "", program, 1);
    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_NE(error, RT_ERROR_NONE);

    delete rawDrv;
}

/*
 * test entry: Context::LaunchCpuKernelExWithArgs
 * test conditions:
 *     1.cpu args load with args size: 8bytes;
 *     2.use UmaArgLoder::argPcieBarAllocator_;
 *     3.mock H2D args copy and dev mem alloc;
 *     4.return success;
 */
TEST_F(CloudV2AicpuKernelLaunchTest, CPU_KERNEL_LAUNCH_EX_WITH_ARGS_TEST_01)
{
    rtError_t error = RT_ERROR_NONE;
    Context* ctx = nullptr;
    Stream* stream = nullptr;
    Api* api = Api::Instance();
    void* memBase = reinterpret_cast<void*>(100);
    NpuDriver* rawDrv = new NpuDriver();
    uint32_t supportPcieBar = 1;

    MOCKER(memcpy_s).stubs().will(returnValue(nullptr));
    MOCKER_CPP_VIRTUAL(rawDrv, &NpuDriver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memBase, sizeof(memBase)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));

    MOCKER_CPP_VIRTUAL(rawDrv, &NpuDriver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(supportPcieBar))
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(rawDrv, &NpuDriver::GetRunMode).stubs().will(returnValue(RT_RUN_MODE_ONLINE));

    Device* device = Runtime::Instance()->GetDevice(0, 0);
    MOCKER_CPP_VIRTUAL(device, &Device::SubmitTask)
        .stubs()
        .will(returnValue(0))   // 第 1 次调用：返回 0
        .then(returnValue(0))   // 第 2 次调用：返回 0
        .then(returnValue(-1)); // 第 3 次调用：返回 -1

    error = api->ContextGetCurrent(&ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream = ctx->DefaultStream_();
    uint64_t arg = 0x1234567890;
    rtAicpuArgsEx_t argsInfo = {};
    argsInfo.args = static_cast<void*>(&arg);
    argsInfo.argsSize = sizeof(arg);

    error = StreamLaunchCpuKernelExWithArgs(
        1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU,
        nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    PlainProgram stubProg(Program::MACH_AI_CPU);
    Program* program = &stubProg;
    int32_t fun1;
    Kernel* k1 = new Kernel(&fun1, "f1", "", program, 1);
    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_NE(error, RT_ERROR_NONE);

    delete rawDrv;
}

/*
 * test entry: Context::LaunchCpuKernelExWithArgs
 * test conditions:
 *     1.cpu args load with args size: 7000bytes;
 *     2.use UmaArgLoder::maxArgAllocator_;
 *     3.mock H2D args copy and dev mem alloc;
 *     4.return success;
 */
TEST_F(CloudV2AicpuKernelLaunchTest, CPU_KERNEL_LAUNCH_EX_WITH_ARGS_TEST_02)
{
    rtError_t error = RT_ERROR_NONE;
    Context* ctx = nullptr;
    Stream* stream = nullptr;
    Api* api = Api::Instance();
    void* memBase = reinterpret_cast<void*>(100);
    NpuDriver* rawDrv = new NpuDriver();

    MOCKER(memcpy_s).stubs().will(returnValue(nullptr));
    MOCKER_CPP_VIRTUAL(rawDrv, &NpuDriver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memBase, sizeof(memBase)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));

    Device* device = Runtime::Instance()->GetDevice(0, 0);
    MOCKER_CPP_VIRTUAL(device, &Device::SubmitTask)
        .stubs()
        .will(returnValue(0))   // 第 1 次调用：返回 0
        .then(returnValue(0))   // 第 2 次调用：返回 0
        .then(returnValue(-1)); // 第 3 次调用：返回 -1

    error = api->ContextGetCurrent(&ctx);
    EXPECT_EQ(error, RT_ERROR_NONE);

    stream = ctx->DefaultStream_();
    uint64_t arg = 0x1234567890;
    rtAicpuArgsEx_t argsInfo = {};
    argsInfo.args = static_cast<void*>(&arg);
    argsInfo.argsSize = 7000;

    error = StreamLaunchCpuKernelExWithArgs(
        1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU,
        nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    argsInfo.kernelNameAddrOffset = 1;
    PlainProgram stubProg(Program::MACH_AI_CPU);
    Program* program = &stubProg;
    int32_t fun1;
    Kernel* k1 = new Kernel(&fun1, "f1", "", program, 1);
    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = StreamLaunchCpuKernelExWithArgs(1, &argsInfo, nullptr, stream, RT_KERNEL_DEFAULT, KERNEL_TYPE_AICPU, k1, 1);
    EXPECT_NE(error, RT_ERROR_NONE);

    delete rawDrv;
}