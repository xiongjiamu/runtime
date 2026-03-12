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
#include <stdlib.h>

#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "engine.hpp"
#include "stream_dfx_helper.hpp"
#include "scheduler.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#undef private
#undef protected
#include "api.hpp"
#include "npu_driver.hpp"

using namespace testing;
using namespace cce::runtime;

class StreamDfxHelperTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "StreamDfxHelperTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "StreamDfxHelperTest end" << std::endl;
    }

    virtual void SetUp()
    {
        (void)rtSetDevice(0);
        std::cout << "ut test start." << std::endl;
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
        std::cout << "ut test end." << std::endl;
    }
};

// --- Constructor defaults ---

TEST_F(StreamDfxHelperTest, ConstructorDefaults)
{
    StreamDfxHelper helper;

    EXPECT_EQ(helper.GetOnProfDeviceAddr(), nullptr);
    EXPECT_EQ(helper.GetOnProfHostRtAddr(), nullptr);
    EXPECT_EQ(helper.GetOnProfHostTsAddr(), nullptr);
    EXPECT_FALSE(helper.IsDebugRegister());
    EXPECT_FALSE(helper.GetOverflowSwitch());
    EXPECT_FALSE(helper.IsOverflowEnable());
    EXPECT_EQ(helper.GetStreamTag(), UINT32_MAX);
    EXPECT_EQ(helper.SyncMdlId(), -1);
    EXPECT_TRUE(helper.SyncMdlName().empty());
}

// --- Profiling address getters/setters ---

TEST_F(StreamDfxHelperTest, ProfAddrsGetSet)
{
    StreamDfxHelper helper;
    int dummyDev = 0;
    int dummyHostRt = 0;
    int dummyHostTs = 0;

    helper.SetOnProfDeviceAddr(&dummyDev);
    helper.SetOnProfHostRtAddr(&dummyHostRt);
    helper.SetOnProfHostTsAddr(&dummyHostTs);

    EXPECT_EQ(helper.GetOnProfDeviceAddr(), &dummyDev);
    EXPECT_EQ(helper.GetOnProfHostRtAddr(), &dummyHostRt);
    EXPECT_EQ(helper.GetOnProfHostTsAddr(), &dummyHostTs);
}

TEST_F(StreamDfxHelperTest, ResetProfAddrs)
{
    StreamDfxHelper helper;
    int dummy = 0;
    helper.SetOnProfDeviceAddr(&dummy);
    helper.SetOnProfHostRtAddr(&dummy);
    helper.SetOnProfHostTsAddr(&dummy);

    helper.ResetProfAddrs();

    EXPECT_EQ(helper.GetOnProfDeviceAddr(), nullptr);
    EXPECT_EQ(helper.GetOnProfHostRtAddr(), nullptr);
    EXPECT_EQ(helper.GetOnProfHostTsAddr(), nullptr);
}

// --- Debug/overflow flag logic ---

TEST_F(StreamDfxHelperTest, OverflowSwitchGetSet)
{
    StreamDfxHelper helper;

    helper.SetOverflowSwitch(true);
    EXPECT_TRUE(helper.GetOverflowSwitch());
    EXPECT_TRUE(helper.IsOverflowEnable());

    helper.SetOverflowSwitch(false);
    EXPECT_FALSE(helper.GetOverflowSwitch());
    EXPECT_FALSE(helper.IsOverflowEnable());
}

TEST_F(StreamDfxHelperTest, DebugRegisterGetSet)
{
    StreamDfxHelper helper;

    helper.SetDebugRegister(true);
    EXPECT_TRUE(helper.IsDebugRegister());
    EXPECT_TRUE(helper.IsOverflowEnable());

    helper.SetDebugRegister(false);
    EXPECT_FALSE(helper.IsDebugRegister());
    EXPECT_FALSE(helper.IsOverflowEnable());
}

TEST_F(StreamDfxHelperTest, IsOverflowEnableCombination)
{
    StreamDfxHelper helper;

    // Both false => false
    EXPECT_FALSE(helper.IsOverflowEnable());

    // Only debug => true
    helper.SetDebugRegister(true);
    EXPECT_TRUE(helper.IsOverflowEnable());

    // Both true => true
    helper.SetOverflowSwitch(true);
    EXPECT_TRUE(helper.IsOverflowEnable());

    // Only overflow => true
    helper.SetDebugRegister(false);
    EXPECT_TRUE(helper.IsOverflowEnable());

    // Back to both false => false
    helper.SetOverflowSwitch(false);
    EXPECT_FALSE(helper.IsOverflowEnable());
}

// --- Stream tag ---

TEST_F(StreamDfxHelperTest, StreamTagGetSet)
{
    StreamDfxHelper helper;
    EXPECT_EQ(helper.GetStreamTag(), UINT32_MAX);

    helper.SetStreamTag(42U);
    EXPECT_EQ(helper.GetStreamTag(), 42U);

    helper.SetStreamTag(0U);
    EXPECT_EQ(helper.GetStreamTag(), 0U);
}

// --- Task tag map (mutex-protected) ---

TEST_F(StreamDfxHelperTest, AddAndGetTaskTag)
{
    StreamDfxHelper helper;

    helper.AddTaskTag(1, "kernel_op_1");
    helper.AddTaskTag(2, "kernel_op_2");

    EXPECT_STREQ(helper.GetTaskTag(1).c_str(), "kernel_op_1");
    EXPECT_STREQ(helper.GetTaskTag(2).c_str(), "kernel_op_2");
}

TEST_F(StreamDfxHelperTest, GetTaskTagNotFound)
{
    StreamDfxHelper helper;

    // Non-existent task ID returns empty string
    EXPECT_STREQ(helper.GetTaskTag(999).c_str(), "");
}

TEST_F(StreamDfxHelperTest, AddTaskTagOverwrite)
{
    StreamDfxHelper helper;

    helper.AddTaskTag(1, "old_tag");
    helper.AddTaskTag(1, "new_tag");

    EXPECT_STREQ(helper.GetTaskTag(1).c_str(), "new_tag");
}

TEST_F(StreamDfxHelperTest, DelTaskTag)
{
    StreamDfxHelper helper;

    helper.AddTaskTag(1, "tag_1");
    helper.AddTaskTag(2, "tag_2");

    helper.DelTaskTag(1);
    EXPECT_STREQ(helper.GetTaskTag(1).c_str(), "");
    EXPECT_STREQ(helper.GetTaskTag(2).c_str(), "tag_2");
}

TEST_F(StreamDfxHelperTest, DelTaskTagNonExistent)
{
    StreamDfxHelper helper;

    // Deleting non-existent key should not crash
    helper.DelTaskTag(999);
    EXPECT_STREQ(helper.GetTaskTag(999).c_str(), "");
}

TEST_F(StreamDfxHelperTest, ClearTaskTags)
{
    StreamDfxHelper helper;

    helper.AddTaskTag(1, "tag_1");
    helper.AddTaskTag(2, "tag_2");
    helper.AddTaskTag(3, "tag_3");

    helper.ClearTaskTags();

    EXPECT_STREQ(helper.GetTaskTag(1).c_str(), "");
    EXPECT_STREQ(helper.GetTaskTag(2).c_str(), "");
    EXPECT_STREQ(helper.GetTaskTag(3).c_str(), "");
}

TEST_F(StreamDfxHelperTest, ClearEmptyTaskTags)
{
    StreamDfxHelper helper;

    // Clear on empty map should not crash
    helper.ClearTaskTags();
    EXPECT_STREQ(helper.GetTaskTag(0).c_str(), "");
}

// --- Sync model identification ---

TEST_F(StreamDfxHelperTest, SyncMdlIdGetSet)
{
    StreamDfxHelper helper;
    EXPECT_EQ(helper.SyncMdlId(), -1);

    helper.SetSyncMdlId(42);
    EXPECT_EQ(helper.SyncMdlId(), 42);

    helper.SetSyncMdlId(0);
    EXPECT_EQ(helper.SyncMdlId(), 0);
}

// --- Stream-level forwarding (via Stream wrapper methods) ---

TEST_F(StreamDfxHelperTest, StreamForwardingOverflowEnable)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    // Test the forwarding path: Stream -> dfxHelper_
    EXPECT_FALSE(stream->IsOverflowEnable());

    stream->SetOverflowSwitch(true);
    EXPECT_TRUE(stream->IsOverflowEnable());

    stream->SetOverflowSwitch(false);
    stream->SetDebugRegister(true);
    EXPECT_TRUE(stream->IsOverflowEnable());

    stream->SetDebugRegister(false);
    EXPECT_FALSE(stream->IsOverflowEnable());

    delete stream;
    delete device;
}

TEST_F(StreamDfxHelperTest, StreamForwardingTaskTag)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    // Test forwarding: Stream::AddTaskTag -> dfxHelper_.AddTaskTag
    stream->AddTaskTag(10, "test_kernel");
    EXPECT_STREQ(stream->GetTaskTag(10).c_str(), "test_kernel");

    stream->DelTaskTag(10);
    EXPECT_STREQ(stream->GetTaskTag(10).c_str(), "");

    delete stream;
    delete device;
}

TEST_F(StreamDfxHelperTest, StreamForwardingStreamTag)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    stream->SetStreamTag(100U);
    EXPECT_EQ(stream->dfxHelper_.GetStreamTag(), 100U);

    delete stream;
    delete device;
}

TEST_F(StreamDfxHelperTest, StreamForwardingProfAddrs)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    int dummyAddr = 0;
    stream->SetOnProfDeviceAddr(&dummyAddr);
    EXPECT_EQ(stream->GetOnProfDeviceAddr(), &dummyAddr);

    stream->SetOnProfHostRtAddr(&dummyAddr);
    EXPECT_EQ(stream->GetOnProfHostRtAddr(), &dummyAddr);

    stream->SetOnProfHostTsAddr(&dummyAddr);
    EXPECT_EQ(stream->GetOnProfHostTsAddr(), &dummyAddr);

    // Reset via dfxHelper_ directly (simulates destructor path)
    stream->dfxHelper_.ResetProfAddrs();
    EXPECT_EQ(stream->GetOnProfDeviceAddr(), nullptr);
    EXPECT_EQ(stream->GetOnProfHostRtAddr(), nullptr);
    EXPECT_EQ(stream->GetOnProfHostTsAddr(), nullptr);

    delete stream;
    delete device;
}
