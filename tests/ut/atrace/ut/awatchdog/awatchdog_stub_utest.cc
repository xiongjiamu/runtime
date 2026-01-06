/**
 * @file awatchdog_stub_utest.cc
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include <thread>
#include <future>
#include <unistd.h>
#include <sys/syscall.h>
#include "awatchdog.h"
#include "slog.h"

class AwatchdogStubUtest: public testing::Test {
protected:
    virtual void SetUp()
    {
        Clear();
        system("mkdir -p " LLT_TEST_DIR );
    }
    void Clear()
    {
        system("rm -rf " LLT_TEST_DIR "/*");
    }
    virtual void TearDown()
    {
        GlobalMockObject::verify();
        Clear();
    }

    static void SetUpTestCase()
    {
    }

    static void TearDownTestCase()
    {
    }
};

DEFINE_THREAD_WATCHDOG(threadHandle);
TEST_F(AwatchdogStubUtest, TestWatchDogInvalidhandle)
{
    AwdCreateThreadWatchdog(0, 0, NULL);
    AwdStartThreadWatchdog(threadHandle);
    EXPECT_NE(AwdStartThreadWatchdog(threadHandle), AWD_SUCCESS);
    AwdFeedThreadWatchdog(threadHandle);
    AwdStopThreadWatchdog(threadHandle);
    AwdDestroyThreadWatchdog(threadHandle);
}

TEST_F(AwatchdogStubUtest, TestWatchDogValidhandle)
{
    AwdThreadWatchdog dog;
    AwdHandle handle = (AwdHandle)&dog;
    EXPECT_NE(AwdStartThreadWatchdog(threadHandle), AWD_SUCCESS);
    AwdFeedThreadWatchdog(handle);
    AwdStopThreadWatchdog(handle);
    AwdDestroyThreadWatchdog(handle);
}
