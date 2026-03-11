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
#include "stream_timeline.hpp"
#include "scheduler.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#undef private
#undef protected
#include "api.hpp"
#include "npu_driver.hpp"

using namespace testing;
using namespace cce::runtime;

class StreamTimelineTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "StreamTimelineTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "StreamTimelineTest end" << std::endl;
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

TEST_F(StreamTimelineTest, ConstructorDefaults)
{
    StreamTimeline timeline;

    EXPECT_EQ(timeline.timelineAddr_, nullptr);
    EXPECT_EQ(timeline.timelineBase_, 0U);
    EXPECT_TRUE(timeline.timelineOffset_.empty());
}

// --- ReleaseTimeline validation ---

TEST_F(StreamTimelineTest, ReleaseTimelineInvalidBase)
{
    StreamTimeline timeline;

    // Set a known base so we can test mismatch
    timeline.timelineBase_ = 0x1000U;
    timeline.timelineOffset_.insert(0);

    // Wrong base should fail
    rtError_t ret = timeline.ReleaseTimeline(0, 0x2000U, 0);
    EXPECT_NE(ret, RT_ERROR_NONE);

    // Correct base, correct offset should succeed
    ret = timeline.ReleaseTimeline(0, 0x1000U, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_TRUE(timeline.timelineOffset_.empty());
}

TEST_F(StreamTimelineTest, ReleaseTimelineInvalidOffset)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;

    // Offset not in set should fail
    rtError_t ret = timeline.ReleaseTimeline(0, 0x1000U, 99);
    EXPECT_NE(ret, RT_ERROR_NONE);
}

TEST_F(StreamTimelineTest, ReleaseTimelineSuccess)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;
    timeline.timelineOffset_.insert(5);
    timeline.timelineOffset_.insert(10);

    rtError_t ret = timeline.ReleaseTimeline(0, 0x1000U, 5);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(timeline.timelineOffset_.size(), 1U);
    EXPECT_EQ(timeline.timelineOffset_.count(5), 0U);
    EXPECT_EQ(timeline.timelineOffset_.count(10), 1U);
}

// --- GetTimelineValue validation ---

TEST_F(StreamTimelineTest, GetTimelineValueInvalidBase)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;

    // Wrong base should return 0
    uint64_t val = timeline.GetTimelineValue(nullptr, 0, 0x2000U, 0);
    EXPECT_EQ(val, 0U);
}

TEST_F(StreamTimelineTest, GetTimelineValueInvalidOffset)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;

    // Offset not in set should return 0
    uint64_t val = timeline.GetTimelineValue(nullptr, 0, 0x1000U, 99);
    EXPECT_EQ(val, 0U);
}

// --- Destroy ---

TEST_F(StreamTimelineTest, DestroyNullAddrIsNoop)
{
    StreamTimeline timeline;

    // Destroy with nullptr should not crash
    NpuDriver drv;
    timeline.Destroy(&drv, 0);
    EXPECT_EQ(timeline.timelineAddr_, nullptr);
}

// --- Offset set management ---

TEST_F(StreamTimelineTest, OffsetSetTracksAllocations)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;

    // Simulate multiple offset allocations
    timeline.timelineOffset_.insert(0);
    timeline.timelineOffset_.insert(1);
    timeline.timelineOffset_.insert(2);

    EXPECT_EQ(timeline.timelineOffset_.size(), 3U);

    // Release middle offset
    rtError_t ret = timeline.ReleaseTimeline(0, 0x1000U, 1);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(timeline.timelineOffset_.size(), 2U);
    EXPECT_EQ(timeline.timelineOffset_.count(1), 0U);

    // Release remaining
    ret = timeline.ReleaseTimeline(0, 0x1000U, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    ret = timeline.ReleaseTimeline(0, 0x1000U, 2);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_TRUE(timeline.timelineOffset_.empty());
}

TEST_F(StreamTimelineTest, DoubleReleaseFails)
{
    StreamTimeline timeline;
    timeline.timelineBase_ = 0x1000U;
    timeline.timelineOffset_.insert(0);

    rtError_t ret = timeline.ReleaseTimeline(0, 0x1000U, 0);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    // Second release of same offset should fail
    ret = timeline.ReleaseTimeline(0, 0x1000U, 0);
    EXPECT_NE(ret, RT_ERROR_NONE);
}

// --- Stream forwarding ---

TEST_F(StreamTimelineTest, StreamTimelineMemberAccess)
{
    RawDevice *device = new RawDevice(0);
    NpuDriver drv;
    MOCKER_CPP_VIRTUAL(&drv, &NpuDriver::GetRunMode).stubs()
                       .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    device->Init();
    EXPECT_NE(device->engine_, nullptr);

    Stream *stream = new Stream(device, 0);
    EXPECT_NE(stream, nullptr);

    // Verify timeline_ member is accessible and properly initialized
    EXPECT_EQ(stream->timeline_.timelineAddr_, nullptr);
    EXPECT_EQ(stream->timeline_.timelineBase_, 0U);
    EXPECT_TRUE(stream->timeline_.timelineOffset_.empty());

    delete stream;
    delete device;
}
