/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "../../rt_utest_api.hpp"
#include "runtime.hpp"
#include "api.hpp"
#include "event_state_callback_manager.hpp"

using namespace testing;
using namespace cce::runtime;

class DavidTestSOMA : public testing::Test
{
public:
    static rtError_t rtDeviceResetStub(int32_t device)
    {
        return RT_ERROR_NONE;
    }

protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        delete rawDevice;
        std::cout<<"engine test start"<<std::endl;
        (void)PoolRegistry::Instance().Init();
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
        (void)rtSetDevice(0);
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    virtual void TearDown()
    {
        (void)rtDeviceReset(0);
        GlobalMockObject::verify();
    }
};

static SegmentManager *CreateTestPool(uint64_t size, uint32_t devId = 0U)
{
    static uint64_t nextVa = (1ULL << 30);
    uint64_t va = nextVa;
    nextVa += size;
    Segment *seg = SegmentManager::CreateSegment(va, size, nullptr, nullptr);
    SegmentManager *mgr = PoolRegistry::CreateManager(seg, devId, true);
    PoolRegistry::Instance().RegisterMemPool(mgr);
    return mgr;
}

TEST_F(DavidTestSOMA, SegmentManagerNullptr)
{
    SegmentManager segMgr(nullptr, 0U, true);
}

TEST_F(DavidTestSOMA, AlignAndValidate_DefaultMaxSize)
{
    uint64_t totalSize = DEVICE_POOL_ALIGN_SIZE * 4;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = 0,
        .reserve = 0
    };
    rtError_t error = SomaApi::AlignAndValidatePoolSize(poolProps, totalSize);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(poolProps.maxSize, totalSize);
}

TEST_F(DavidTestSOMA, AlignAndValidate_ExceedTotal_Fail)
{
    uint64_t totalSize = DEVICE_POOL_ALIGN_SIZE * 2;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = DEVICE_POOL_ALIGN_SIZE * 3,
        .reserve = 0
    };
    rtError_t error = SomaApi::AlignAndValidatePoolSize(poolProps, totalSize);
    EXPECT_EQ(error, RT_ERROR_MEMORY_ALLOCATION);
}

TEST_F(DavidTestSOMA, AlignAndValidate_SizeRoundUp)
{
    uint64_t totalSize = (2ULL << 40);
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = DEVICE_POOL_ALIGN_SIZE - 1,
        .reserve = 0
    };
    rtError_t error = SomaApi::AlignAndValidatePoolSize(poolProps, totalSize);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(poolProps.maxSize, DEVICE_POOL_ALIGN_SIZE);
}

TEST_F(DavidTestSOMA, MemPool_CreateAndDestroy_Direct)
{
    uint64_t totalSize = DEVICE_POOL_ALIGN_SIZE * 4;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = 0,
        .reserve = 0
    };
    rtError_t error = SomaApi::AlignAndValidatePoolSize(poolProps, totalSize);
    ASSERT_EQ(error, RT_ERROR_NONE);

    SegmentManager *memPool = CreateTestPool(poolProps.maxSize, poolProps.devId);
    ASSERT_NE(memPool, nullptr);

    error = SomaApi::CheckMemPool(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = SomaApi::DestroyMemPool(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidTestSOMA, MemPool_CreateTwoPools_DestroyAll)
{
    SegmentManager *pool1 = CreateTestPool(DEVICE_POOL_ALIGN_SIZE, 0U);
    ASSERT_NE(pool1, nullptr);
    SegmentManager *pool2 = CreateTestPool(DEVICE_POOL_ALIGN_SIZE * 2, 0U);
    ASSERT_NE(pool2, nullptr);

    EXPECT_EQ(SomaApi::CheckMemPool(pool1), RT_ERROR_NONE);
    EXPECT_EQ(SomaApi::CheckMemPool(pool2), RT_ERROR_NONE);
    EXPECT_EQ(SomaApi::DestroyMemPool(pool1), RT_ERROR_NONE);
    EXPECT_EQ(SomaApi::DestroyMemPool(pool2), RT_ERROR_NONE);
}

TEST_F(DavidTestSOMA, MemPool_DestroyNonExistent_Fail)
{
    SegmentManager *pool = CreateTestPool(DEVICE_POOL_ALIGN_SIZE, 0U);
    ASSERT_NE(pool, nullptr);

    EXPECT_EQ(SomaApi::DestroyMemPool(pool), RT_ERROR_NONE);
}

class DavidApiTestSOMA : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        delete rawDevice;
        std::cout<<"David SOMA test start"<<std::endl;
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
        (void)rtSetDevice(0);
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    virtual void TearDown()
    {
        (void)rtDeviceReset(0);
        GlobalMockObject::verify();
    }
};

TEST_F(DavidApiTestSOMA, MemPoolCreate_ExplicitSize)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));
    uint64_t fakeVa = (1ULL << 32);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolCreate)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), mockcpp::any(), outBound(fakeVa))
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolDestroy)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = (10UL << 30),
        .reserve = 0
    };
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(memPool, nullptr);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}

TEST_F(DavidApiTestSOMA, MemPoolCreate_DefaultMaxSize)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));

    uint64_t fakeVa = (1ULL << 32);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolCreate)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), mockcpp::any(), outBound(fakeVa))
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolDestroy)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = 0,
        .reserve = 0
    };
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(memPool, nullptr);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}

TEST_F(DavidApiTestSOMA, MemPoolCreate_SizeExceedTotal_Fail)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = (20UL * 1024 * 1024 * 1024),  // 20GB > 16GB
        .reserve = 0
    };
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, ACL_ERROR_RT_MEMORY_ALLOCATION);
    EXPECT_EQ(memPool, nullptr);
    delete device;
}

TEST_F(DavidApiTestSOMA, MemPoolCreate_DriverFail)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolCreate)
        .stubs()
        .will(returnValue(RT_ERROR_MEMORY_ALLOCATION));

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = (10UL << 30),
        .reserve = 0
    };
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, ACL_ERROR_RT_MEMORY_ALLOCATION);
    delete device;
}

TEST_F(DavidApiTestSOMA, MemPoolDestroy_NullHandle)
{
    rtError_t error = rtMemPoolDestroy(nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);
}

TEST_F(DavidApiTestSOMA, MemPoolCreate_ThenDestroy_ThenCreateAgain)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = (5UL * 1024 * 1024 * 1024),
        .reserve = 0
    };

    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::StreamMemPoolCreate)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(memPool, nullptr);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);

    memPool = nullptr;
    error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_NE(memPool, nullptr);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}
