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
#include <thread>
#include <vector>
#define private public
#define protected public
#include "runtime/rt.h"
#include "thread_local_container.hpp"
#undef private
#undef protected

using namespace testing;
using namespace cce::runtime;

class DfxApiTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(DfxApiTest, rtSetTaskTag_param_check)
{
    ThreadLocalContainer::ResetTaskTag();
    rtError_t error = rtSetTaskTag(nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtSetTaskTag("");
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(DfxApiTest, rtSetTaskTag_success)
{
    ThreadLocalContainer::ResetTaskTag();
    bool isTaskTagValid = ThreadLocalContainer::IsTaskTagValid();;
    EXPECT_FALSE(isTaskTagValid);
    const char *taskTag = "123456";
    rtError_t error = rtSetTaskTag(taskTag);
    EXPECT_EQ(error, RT_ERROR_NONE);

    isTaskTagValid = ThreadLocalContainer::IsTaskTagValid();
    EXPECT_TRUE(isTaskTagValid);

    std::string tagName;
    ThreadLocalContainer::GetTaskTag(tagName);
    EXPECT_STREQ(tagName.c_str(), taskTag);
    ThreadLocalContainer::ResetTaskTag();
}

TEST_F(DfxApiTest, rtSetTaskTag_overlens)
{
    ThreadLocalContainer::ResetTaskTag();
    bool isTaskTagValid = ThreadLocalContainer::IsTaskTagValid();;
    EXPECT_FALSE(isTaskTagValid);

    constexpr size_t overLen = TASK_TAG_MAX_LEN + 10;
    char buffer[overLen] = {0};
    memset(buffer, 'a', sizeof(buffer));
    buffer[overLen - 1] = '\0';

    rtError_t error = rtSetTaskTag(buffer);
    EXPECT_EQ(error, RT_ERROR_NONE);

    isTaskTagValid = ThreadLocalContainer::IsTaskTagValid();
    EXPECT_TRUE(isTaskTagValid);

    std::string tagName;
    ThreadLocalContainer::GetTaskTag(tagName);
    EXPECT_EQ(tagName.length(), TASK_TAG_MAX_LEN - 1);
    // trunk
    buffer[TASK_TAG_MAX_LEN - 1] = '\0';
    EXPECT_STREQ(tagName.c_str(), buffer);

    ThreadLocalContainer::ResetTaskTag();
}

TEST_F(DfxApiTest, rtSetAicpuAttr_success)
{
    const char *key = "key";
    const char *value = "value";
    rtError_t error = rtSetAicpuAttr(key, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
    auto func = [](const char_t * const, const char_t * const)->TDT_StatusType {
        return 0U;
    };
    Runtime::Instance()->tsdSetAttr_ = func;
    error = rtSetAicpuAttr(key, value);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DfxApiTest, getTsdQos_success)
{
    auto func = [](const int32_t, const int32_t, const uint64_t)->TDT_StatusType {
        return 0U;
    };

    uint16_t qos;
    Runtime::Instance()->tsdGetCapability_ = func;
    rtError_t error = Runtime::Instance()->GetTsdQos(0, qos);
    EXPECT_EQ(error, RT_ERROR_NONE);

    auto failStub = [](const int32_t, const int32_t, const uint64_t)->TDT_StatusType {
        return 1U;
    };

    Runtime::Instance()->tsdGetCapability_ = failStub;
    error = Runtime::Instance()->GetTsdQos(0, qos);
    EXPECT_EQ(error, RT_ERROR_DRV_TSD_ERR);
}

class ThreadLocalContainerArgsBufferTest : public testing::Test {
protected:
    virtual void SetUp()
    {
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_FirstAllocation_SmallSize)
{
    uint64_t requiredSize = 1024ULL;
    void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(requiredSize);
    EXPECT_NE(buffer, nullptr);
    
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer);
}

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_FirstAllocation_LargeSize)
{
    uint64_t requiredSize = 8192ULL;
    void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(requiredSize);
    EXPECT_NE(buffer, nullptr);
    
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 8192ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer);
}

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_ReuseExistingBuffer)
{
    uint64_t firstSize = 1024ULL;
    void *buffer1 = ThreadLocalContainer::GetOrCreateArgsBuffer(firstSize);
    EXPECT_NE(buffer1, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer1);

    uint64_t secondSize = 2048ULL;
    void *buffer2 = ThreadLocalContainer::GetOrCreateArgsBuffer(secondSize);
    EXPECT_EQ(buffer2, buffer1);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer2);
}

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_ReallocateLargerBuffer)
{
    uint64_t firstSize = 1024ULL;
    void *buffer1 = ThreadLocalContainer::GetOrCreateArgsBuffer(firstSize);
    EXPECT_NE(buffer1, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer1);

    uint64_t largerSize = 8192ULL;
    void *buffer2 = ThreadLocalContainer::GetOrCreateArgsBuffer(largerSize);
    EXPECT_NE(buffer2, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 8192ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer2);
}

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_MallocFailure)
{
    MOCKER(malloc).stubs().will(returnValue((void *)nullptr));

    uint64_t requiredSize = 1024ULL;
    void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(requiredSize);
    EXPECT_EQ(buffer, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 0ULL);
}

TEST_F(ThreadLocalContainerArgsBufferTest, GetOrCreateArgsBuffer_ZeroSize)
{
    uint64_t requiredSize = 0ULL;
    void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(requiredSize);
    EXPECT_NE(buffer, nullptr);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
    EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.buffer_, buffer);
}

TEST_F(ThreadLocalContainerArgsBufferTest, ArgsBufferAutoCleanupOnThreadExit)
{
    std::thread t([]() {
        void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(1024);
        EXPECT_NE(buffer, nullptr);
        EXPECT_EQ(ThreadLocalContainer::argsBufferGuard_.size_, 4096ULL);
        EXPECT_NE(ThreadLocalContainer::argsBufferGuard_.buffer_, nullptr);
    });
    
    t.join();
}

TEST_F(ThreadLocalContainerArgsBufferTest, MultiThreadIndependentBuffers)
{
    std::vector<std::thread> threads;
    std::vector<void*> threadBuffers(10, nullptr);
    
    for (int i = 0; i < 10; i++) {
        threads.emplace_back([&, i]() {
            void *buffer = ThreadLocalContainer::GetOrCreateArgsBuffer(1024);
            threadBuffers[i] = buffer;
            EXPECT_NE(buffer, nullptr);
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    // 所有线程完成后，验证每个线程有独立的 buffer
    for (int i = 0; i < 10; i++) {
        EXPECT_NE(threadBuffers[i], nullptr);
        for (int j = i + 1; j < 10; j++) {
            EXPECT_NE(threadBuffers[i], threadBuffers[j]);
        }
    }
}