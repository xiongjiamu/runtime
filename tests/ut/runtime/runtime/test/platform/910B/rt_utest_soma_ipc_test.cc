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
#include "platform_manager_v2.h"

class CloudV2ApiTestSOMAIPC : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        delete rawDevice;
        std::cout<<"engine test start"<<std::endl;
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

private:
    rtChipType_t oldChipType;
};

TEST_F(CloudV2ApiTestSOMAIPC, rtMemPoolIPC_TEST_Normal)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1,
        .devId = 0,
        .handleType = RT_MEM_HANDLE_TYPE_POSIX,
        .maxSize = (10UL << 30),
        .reserve = 0
    };
    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    auto memPool1 = memPool;
    EXPECT_EQ(error, RT_ERROR_NONE);
    poolProps.maxSize = (5UL * 1024 * 1024 * 1024);
    error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);

    uint64_t shareableHandle = -1;
    // void *shareableHandle = nullptr;
    error = rtMemPoolExportToShareableHandle(&shareableHandle, memPool, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    rtMemPool_t importMemPool = nullptr;
    error = rtMemPoolImportToShareableHandle(&importMemPool, &shareableHandle, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtMemPoolDestroy(memPool1);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}

TEST_F(CloudV2ApiTestSOMAIPC, rtMemPoolIPC_TEST_Failed)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1, .devId = 0, .handleType = RT_MEM_HANDLE_TYPE_POSIX, .maxSize = (10UL << 30), .reserve = 0};
    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    poolProps.maxSize = (5UL * 1024 * 1024 * 1024);

    uint64_t shareableHandle = -1;
    // void *shareableHandle = nullptr;
    rtError_t error = rtMemPoolExportToShareableHandle(&shareableHandle, memPool, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_NE(error, RT_ERROR_NONE);

    memPool = (rtMemPool_t)0xff;
    error = rtMemPoolExportToShareableHandle(&shareableHandle, memPool, RT_MEM_HANDLE_TYPE_NONE, 0);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtMemPoolExportToShareableHandle(&shareableHandle, memPool, RT_MEM_HANDLE_TYPE_POSIX, 121231);
    EXPECT_NE(error, RT_ERROR_NONE);

    rtMemPool_t importMemPool = nullptr;
    error = rtMemPoolImportToShareableHandle(&importMemPool, nullptr, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtMemPoolImportToShareableHandle(&importMemPool, &shareableHandle, RT_MEM_HANDLE_TYPE_NONE, 0);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtMemPoolImportToShareableHandle(&importMemPool, &shareableHandle, RT_MEM_HANDLE_TYPE_POSIX, 1231231);
    EXPECT_NE(error, RT_ERROR_NONE);

    delete device;
}

TEST_F(CloudV2ApiTestSOMAIPC, rtMemPoolIPC_TEST_IPCAccess)
{
    RawDevice *device = new RawDevice(0);
    device->Init();

    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {
        .side = 1, .devId = 0, .handleType = RT_MEM_HANDLE_TYPE_POSIX, .maxSize = (10UL << 30), .reserve = 0};
    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));
    rtError_t error = SomaApi::StreamMemPoolCreate(&memPool, &poolProps, true);

    EXPECT_EQ(error, RT_ERROR_NONE);
    SegmentManager *mempool = RtPtrToPtr<SegmentManager*>(memPool);

    error = mempool->SetAttribute(rtMemPoolAttrUsedMemHigh, nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = mempool->GetAttribute(rtMemPoolAttrUsedMemHigh, nullptr);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = mempool->TrimTo(0);
    Segment seg = Segment(1, 1);
    Segment *segx = &seg;
    ReuseFlag f = ReuseFlag::REUSE_FLAG_STANDARD;
    error = mempool->SegmentAlloc(segx, 1, 1, f);
    EXPECT_NE(error, RT_ERROR_NONE);    

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}

TEST_F(CloudV2ApiTestSOMAIPC, sharing_pointer)
{
    RawDevice *device = new RawDevice(0);
    device->Init();
    rtMemPool_t memPool = nullptr;
    rtMemPoolProps poolProps = {.side = 1, .devId = 0, .handleType = RT_MEM_HANDLE_TYPE_POSIX, .maxSize = (10UL << 30), .reserve = 0 };
    size_t totalSize = (16UL * 1024 * 1024 * 1024);
    MOCKER_CPP_VIRTUAL(*device->driver_, &Driver::MemGetInfoEx)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&totalSize, sizeof(totalSize)))
        .will(returnValue(RT_ERROR_NONE));
    rtError_t error = rtMemPoolCreate(&memPool, &poolProps);
    auto memPool1 = memPool;
    EXPECT_EQ(error, RT_ERROR_NONE);
    poolProps.maxSize = (5UL * 1024 * 1024 * 1024);
    error = rtMemPoolCreate(&memPool, &poolProps);
    EXPECT_EQ(error, RT_ERROR_NONE);

    uint64_t shareableHandle = -1;
    // void *shareableHandle = nullptr;
    error = rtMemPoolExportToShareableHandle(&shareableHandle, memPool, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    void *ptr = nullptr;
    rtStream_t streamId;
    error = rtStreamCreate(&streamId, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    uint64_t mallocsize = 3UL * 1024 * 1024 * 1024;
    error = rtMemPoolMallocAsync(&ptr, mallocsize, memPool, streamId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    rtMemPoolSharePtr exportdata = {.dev_id = 0, .share_blk_id = 0, .offset = 100, .size = sizeof(ptr), {0}};
    error = rtMemPoolExportPointer(&exportdata, ptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    void *ptr1 = nullptr;
    rtMemPool_t importMemPool = nullptr;
    error = rtMemPoolImportToShareableHandle(&importMemPool, &shareableHandle, RT_MEM_HANDLE_TYPE_POSIX, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtMemPoolImportPointer(&ptr1, importMemPool, &exportdata);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemPoolDestroy(memPool);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtMemPoolDestroy(memPool1);
    EXPECT_EQ(error, RT_ERROR_NONE);
    delete device;
}