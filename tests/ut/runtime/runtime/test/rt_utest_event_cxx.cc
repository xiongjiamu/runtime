/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "mockcpp/mockcpp.hpp"
#include "runtime/event.h"
#include "runtime/event_cxx.h"
#include "gtest/gtest.h"

class EventCxxTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        std::cout << "event cxx test start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "event cxx test end" << std::endl;
    }

    virtual void SetUp() {}

    virtual void TearDown() {}
};

TEST_F(EventCxxTest, rtEventCreateDefaultFlags)
{
    rtEvent_t event = nullptr;
    MOCKER_CPP(::rtEventCreateWithFlag)
        .stubs()
        .with(eq(&event), eq(RT_EVENT_DEFAULT))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventCreate(&event);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtEventCreateWithCustomFlags)
{
    rtEvent_t event = nullptr;
    uint32_t customFlag = RT_EVENT_DDSYNC_NS;
    
    MOCKER_CPP(::rtEventCreateWithFlag)
        .stubs()
        .with(eq(&event), eq(customFlag))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventCreate(&event, customFlag);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtEventCreateExDefaultFlags)
{
    rtEvent_t event = nullptr;
    MOCKER_CPP(::rtEventCreateExWithFlag)
        .stubs()
        .with(eq(&event), eq(RT_EVENT_DEFAULT))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventCreateEx(&event);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtEventCreateExWithCustomFlags)
{
    rtEvent_t event = nullptr;
    uint32_t customFlag = RT_EVENT_DDSYNC_NS;
    
    MOCKER_CPP(::rtEventCreateExWithFlag)
        .stubs()
        .with(eq(&event), eq(customFlag))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventCreateEx(&event, customFlag);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtEventSynchronizeInfiniteWait)
{
    rtEvent_t event = reinterpret_cast<rtEvent_t>(0x1234);
    
    MOCKER_CPP(::rtEventSynchronizeWithTimeout)
        .stubs()
        .with(eq(event), eq(-1))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventSynchronize(event);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtEventSynchronizeWithTimeout)
{
    rtEvent_t event = reinterpret_cast<rtEvent_t>(0x1234);
    int32_t timeout = 1000;
    
    MOCKER_CPP(::rtEventSynchronizeWithTimeout)
        .stubs()
        .with(eq(event), eq(timeout))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtEventSynchronize(event, timeout);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtNotifyCreateDefaultFlags)
{
    rtNotify_t notify = nullptr;
    int32_t deviceId = 0;
    
    MOCKER_CPP(::rtNotifyCreateWithFlag)
        .stubs()
        .with(eq(deviceId), eq(&notify), eq(RT_NOTIFY_DEFAULT))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtNotifyCreate(deviceId, &notify);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtNotifyCreateWithCustomFlags)
{
    rtNotify_t notify = nullptr;
    int32_t deviceId = 0;
    uint32_t customFlag = RT_NOTIFY_MC2;
    
    MOCKER_CPP(::rtNotifyCreateWithFlag)
        .stubs()
        .with(eq(deviceId), eq(&notify), eq(customFlag))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtNotifyCreate(deviceId, &notify, customFlag);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtNotifyWaitInfiniteWait)
{
    rtNotify_t notify = reinterpret_cast<rtNotify_t>(0x1234);
    rtStream_t stream = reinterpret_cast<rtStream_t>(0x5678);
    
    MOCKER_CPP(::rtNotifyWaitWithTimeOut)
        .stubs()
        .with(eq(notify), eq(stream), eq(0U))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtNotifyWait(notify, stream);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}

TEST_F(EventCxxTest, rtNotifyWaitWithTimeout)
{
    rtNotify_t notify = reinterpret_cast<rtNotify_t>(0x1234);
    rtStream_t stream = reinterpret_cast<rtStream_t>(0x5678);
    uint32_t timeout = 1000U;
    
    MOCKER_CPP(::rtNotifyWaitWithTimeOut)
        .stubs()
        .with(eq(notify), eq(stream), eq(timeout))
        .will(returnValue(RT_ERROR_NONE));
    
    rtError_t error = rtNotifyWait(notify, stream, timeout);
    EXPECT_EQ(error, RT_ERROR_NONE);
    
    GlobalMockObject::verify();
}