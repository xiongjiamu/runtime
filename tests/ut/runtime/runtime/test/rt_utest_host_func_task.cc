/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to License for details. You may not use this file except in compliance with License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "runtime/rt.h"
#include "event.hpp"
#include "task_info.hpp"
#include "kernel_utils.hpp"
#include "inner_thread_local.hpp"
#include "gtest/gtest.h"
#include <thread>
#include <mutex>

using namespace testing;
using namespace cce::runtime;

class HostFuncTaskTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        (void)rtSetDevice(0);
        rtError_t error = rtStreamCreate((rtStream_t *)&stream_, 0);
        std::cout << "host func task test start: " << error << std::endl;
    }

    static void TearDownTestCase()
    {
        rtError_t error = rtStreamDestroy(stream_);
        std::cout << "host func task test end: " << error << std::endl;
        rtDeviceReset(0);
    }

    virtual void SetUp() {}

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }

    static Stream *stream_;
};

Stream *HostFuncTaskTest::stream_ = nullptr;

TEST_F(HostFuncTaskTest, TestInnerThreadLocalFlagIsolation)
{
    InnerThreadLocalContainer::SetStarsLaunchEventProcFlag(true);

    bool mainThreadFlag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();
    EXPECT_EQ(mainThreadFlag, true);

    std::thread childThread([&]() {
        bool childFlag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();
        EXPECT_EQ(childFlag, false);

        InnerThreadLocalContainer::SetStarsLaunchEventProcFlag(true);
        childFlag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();
        EXPECT_EQ(childFlag, true);
    });

    childThread.join();

    mainThreadFlag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();
    EXPECT_EQ(mainThreadFlag, true);

    InnerThreadLocalContainer::SetStarsLaunchEventProcFlag(false);
    mainThreadFlag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();
    EXPECT_EQ(mainThreadFlag, false);
}

TEST_F(HostFuncTaskTest, TestConvertTaskTypeWithHostFuncTaskFlag)
{
    if (stream_ == nullptr) {
        GTEST_SKIP() << "Stream not initialized";
        return;
    }

    TaskInfo task = {};
    task.stream = stream_;
    task.id = 1;
    task.type = TS_TASK_TYPE_EVENT_WAIT;
    task.typeName = "EVENT_WAIT";
    task.isHostFuncTask = 1U;

    rtTaskType taskType;
    rtError_t ret = ConvertTaskType(&task, &taskType);

    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(taskType, (rtTaskType::RT_TASK_DEFAULT));
}

TEST_F(HostFuncTaskTest, TestConvertTaskTypeWithoutHostFuncTaskFlag)
{
    if (stream_ == nullptr) {
        GTEST_SKIP() << "Stream not initialized";
        return;
    }

    TaskInfo task = {};
    task.stream = stream_;
    task.id = 1;
    task.type = TS_TASK_TYPE_EVENT_WAIT;
    task.typeName = "EVENT_WAIT";
    task.isHostFuncTask = 0U;

    rtTaskType taskType;
    rtError_t ret = ConvertTaskType(&task, &taskType);

    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(taskType, (rtTaskType::RT_TASK_EVENT_WAIT));
}

TEST_F(HostFuncTaskTest, TestConvertTaskTypeWithNullStream)
{
    TaskInfo task = {};
    task.stream = nullptr;
    task.id = 1;
    task.type = TS_TASK_TYPE_EVENT_WAIT;
    task.typeName = "EVENT_WAIT";
    task.isHostFuncTask = 1U;

    rtTaskType taskType;
    rtError_t ret = ConvertTaskType(&task, &taskType);

    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(HostFuncTaskTest, TestConvertTaskTypeWithEventResetFlag)
{
    if (stream_ == nullptr) {
        GTEST_SKIP() << "Stream not initialized";
        return;
    }

    TaskInfo task = {};
    task.stream = stream_;
    task.id = 1;
    task.type = TS_TASK_TYPE_EVENT_RESET;
    task.typeName = "EVENT_RESET";
    task.isHostFuncTask = 1U;

    rtTaskType taskType;
    rtError_t ret = ConvertTaskType(&task, &taskType);

    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(taskType, (rtTaskType::RT_TASK_DEFAULT));
}

TEST_F(HostFuncTaskTest, TestConvertTaskTypeWithoutEventResetFlag)
{
    if (stream_ == nullptr) {
        GTEST_SKIP() << "Stream not initialized";
        return;
    }

    TaskInfo task = {};
    task.stream = stream_;
    task.id = 1;
    task.type = TS_TASK_TYPE_EVENT_RESET;
    task.typeName = "EVENT_RESET";
    task.isHostFuncTask = 0U;

    rtTaskType taskType;
    rtError_t ret = ConvertTaskType(&task, &taskType);

    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(taskType, (rtTaskType::RT_TASK_EVENT_RESET));
}

TEST_F(HostFuncTaskTest, TestMultiThreadFlagConcurrentAccess)
{
    const int threadCount = 10;
    std::vector<std::thread> threads;
    std::mutex mtx;
    std::vector<bool> results(threadCount);

    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back([&, i]() {
            InnerThreadLocalContainer::SetStarsLaunchEventProcFlag(true);
            bool flag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();

            std::lock_guard<std::mutex> lock(mtx);
            results[i] = flag;

            std::this_thread::sleep_for(std::chrono::milliseconds(10));

            InnerThreadLocalContainer::SetStarsLaunchEventProcFlag(false);
            flag = InnerThreadLocalContainer::GetStarsLaunchEventProcFlag();

            std::lock_guard<std::mutex> lock2(mtx);
            results[i] = results[i] && !flag;
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    for (bool result : results) {
        EXPECT_EQ(result, true);
    }
}