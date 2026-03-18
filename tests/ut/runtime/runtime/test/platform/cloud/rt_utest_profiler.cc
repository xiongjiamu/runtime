/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "runtime/rt.h"
#include "runtime.hpp"
#include "device.hpp"
#include "event.hpp"
#include "context.hpp"

using namespace cce::runtime;
using namespace cce::runtime;

class ProfilerLogFunctionTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        oldChipType = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_CLOUD);
        GlobalContainer::SetRtChipType(CHIP_CLOUD);
        rtSetDevice(0);
        uint16_t type_log = PROF_RUNTIME_PROFILE_LOG_MASK;
        rtError_t error1 = rtEventCreate(&event_);

        for (uint32_t i = 0; i < sizeof(binary_)/sizeof(uint32_t); i++)
        {
            binary_[i] = i;
        }

        rtDevBinary_t devBin;
        devBin.magic = RT_DEV_BINARY_MAGIC_PLAIN;
        devBin.version = 1;
        devBin.length = sizeof(binary_);
        devBin.data = binary_;
        rtError_t error2 = rtDevBinaryRegister(&devBin, &binHandle_);
        rtError_t error3 = rtFunctionRegister(binHandle_, &function_, "foo", NULL, 0);
    }

    static void TearDownTestCase()
    {
        Context *context = NULL;

        rtError_t error1 = rtEventDestroy(event_);
        rtError_t error2 = rtDevBinaryUnRegister(binHandle_);

        rtDeviceReset(0);
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetChipType(oldChipType);
        GlobalContainer::SetRtChipType(oldChipType);
        std::cout << "tear down" << std::endl;
    }

    virtual void SetUp()
    {
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }

    void AddObserver()
    {
    }

    void DecObserver()
    {
    }

public:
    static rtStream_t stream_;
    static rtEvent_t  event_;
    static void      *binHandle_;
    static char       function_;
    static uint32_t   binary_[32];
    static rtChipType_t oldChipType;
};

rtStream_t ProfilerLogFunctionTest::stream_ = NULL;
rtEvent_t ProfilerLogFunctionTest::event_ = NULL;
void* ProfilerLogFunctionTest::binHandle_ = NULL;
char  ProfilerLogFunctionTest::function_ = 'a';
uint32_t ProfilerLogFunctionTest::binary_[32] = {};
rtChipType_t ProfilerLogFunctionTest::oldChipType = CHIP_CLOUD;

TEST_F(ProfilerLogFunctionTest, stream_wait_event_default_stream)
{
    rtError_t error;
    rtStream_t stream;
    rtEvent_t event;

    error = rtEventCreate(&event);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtEventRecord(event, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtStreamWaitEvent(NULL, event);

    error = rtStreamSynchronize(NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtEventDestroy(event);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, kernel_launch)
{
    rtError_t error;
    void *args[] = {&error, NULL};

    error = rtKernelLaunch(&error, 1, (void *)args, sizeof(args), NULL, stream_);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtKernelLaunch(&function_, 1, NULL, 0, NULL, stream_);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtKernelLaunch(&function_, 1, (void *)args, sizeof(args), NULL, stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtStreamSynchronize(stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);
}


TEST_F(ProfilerLogFunctionTest, kernel_launch_l2_preload)
{
    rtError_t error;
    rtL2Ctrl_t ctrl;
    void *args[] = {&error, NULL};

    memset_s(&ctrl, sizeof(rtL2Ctrl_t), 0, sizeof(rtL2Ctrl_t));

    ctrl.size = 0;

    /* preload is right */
    ctrl.size = 128;
    error = rtKernelLaunch(&function_, 1, (void *)args, sizeof(args), &ctrl, stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtStreamSynchronize(stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, kernel_launch_config)
{
    rtSmDesc_t desc;
    rtError_t error;
    void *args[] = {(void*)100, (void*)200};

    //MOCKER(rtKernelLaunch).stubs().will(invoke(kernel_launch_stub))

    desc.size = 128;

    error = rtConfigureCall(1, NULL, stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtConfigureCall(1, &desc, stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtSetupArgument(&args[0], sizeof(void*), 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtSetupArgument(&args[1], sizeof(void*), sizeof(void*));
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtSetupArgument(NULL, sizeof(void*), 0);
    EXPECT_NE(error, RT_ERROR_NONE);

    error = rtLaunch(&function_);
    EXPECT_EQ(error, RT_ERROR_NONE);
}


TEST_F(ProfilerLogFunctionTest, kernel_launch_ex)
{
    rtError_t error;
    error = rtKernelLaunchEx((void *)1, 1, 0, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, kernel_launch_with_default_stream)
{
    rtError_t error;
    void *args[] = {&error, NULL};

    error = rtKernelLaunch(&function_, 1, (void *)args, sizeof(args), NULL, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, get_device_count)
{
    rtError_t error;
    int32_t count;

    error = rtGetDeviceCount(&count);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, get_device_handle)
{
    rtError_t error;
    int32_t handle;

    error = rtGetDevice(&handle);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, set_device_repeat)
{
    rtError_t error;

    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, get_priority_range)
{
    rtError_t error;
    int32_t leastPriority;
    int32_t greatestPriority;

    error = rtDeviceGetStreamPriorityRange(&leastPriority, &greatestPriority);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, host_mem_alloc_free)
{
    rtError_t error;
    void * hostPtr;

    error = rtMallocHost(&hostPtr, 64, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFreeHost(hostPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, device_mem_alloc_free)
{
    rtError_t error;
    void * devPtr;

    error = rtMalloc(&devPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemset(&devPtr, 64, 0, 64);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(devPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, device_dvpp_mem_alloc_free)
{
    rtError_t error;
    void * devPtr;

    error = rtDvppMalloc(&devPtr, 64, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtDvppFree(devPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, memcpy_host_to_device)
{
    rtError_t error;
    void *hostPtr;
    void *devPtr;

    error = rtMalloc(&hostPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMalloc(&devPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemcpy(devPtr, 64, hostPtr, 64, RT_MEMCPY_HOST_TO_DEVICE);
    EXPECT_EQ(error, RT_ERROR_NONE);

    //error = rtMemcpy(devPtr, 64, hostPtr, 64, RT_MEMCPY_HOST_TO_DEVICE)
    //EXPECT_EQ(error, RT_ERROR_NONE)

    error = rtFree(devPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(hostPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, memcpy_async_host_to_device)
{
    rtError_t error;
    void *hostPtr;
    void *devPtr;

    error = rtMalloc(&hostPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMalloc(&devPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemcpyAsync(devPtr, 64, hostPtr, 64, RT_MEMCPY_HOST_TO_DEVICE, stream_);
    //EXPECT_EQ(error, RT_ERROR_NONE)

    error = rtMemsetAsync(hostPtr, 64, 1, 64, stream_);

    error = rtStreamSynchronize(stream_);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(devPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(hostPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, memcpy_async_host_to_device_default_stream)
{
    rtError_t error;
    void *hostPtr;
    void *devPtr;

    error = rtMalloc(&hostPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMalloc(&devPtr, 64, RT_MEMORY_HBM, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemcpyAsync(devPtr, 64, hostPtr, 64, RT_MEMCPY_HOST_TO_DEVICE, NULL);
    //EXPECT_EQ(error, RT_ERROR_NONE)

    error = rtStreamSynchronize(NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(devPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtFree(hostPtr);
    EXPECT_EQ(error, RT_ERROR_NONE);
}



TEST_F(ProfilerLogFunctionTest, dev_sync_null)
{
    int32_t devId;
    rtError_t error;

    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    (RefObject<Context*> *)((Runtime *)Runtime::Instance())->PrimaryContextRetain(devId);

    error = rtDeviceSynchronize();
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtDeviceSynchronizeWithTimeout(1);
    // EXPECT_EQ(error, RT_ERROR_NONE)

    error = rtsDeviceSynchronize(2);
    // EXPECT_EQ(error, RT_ERROR_NONE)

    error = rtSetDevice(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    (void)((Runtime *)Runtime::Instance())->PrimaryContextRelease(devId);
}

TEST_F(ProfilerLogFunctionTest, dev_sync_ok)
{
    rtError_t error;

    error = rtDeviceSynchronize();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, dev_get_all)
{
    int32_t devId;
    rtError_t error;

    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    (RefObject<Context*> *)((Runtime *)Runtime::Instance())->PrimaryContextRetain(devId);

    error = rtGetDevice(&devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(devId, 0);

    error = rtSetDevice(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(devId);
    EXPECT_EQ(error, RT_ERROR_NONE);

    (void)((Runtime *)Runtime::Instance())->PrimaryContextRelease(devId);
}

TEST_F(ProfilerLogFunctionTest, managed_mem)
{
    rtError_t error;
    void *ptr = NULL;

    error = rtMemAllocManaged(&ptr, 128, 0, DEFAULT_MODULEID);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtMemFreeManaged(ptr);
}

TEST_F(ProfilerLogFunctionTest, SET_DEVICE_TEST_1)
{
    rtError_t error;

    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, SET_DEVICE_TEST_2)
{
    rtError_t error;

    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, notify_record_cloud)
{
    rtNotify_t notify;
    rtError_t error;
    int32_t device_id = 0;

    error = rtNotifyCreate(device_id, &notify);
    EXPECT_EQ(error, RT_ERROR_NONE);


    error = rtNotifyRecord(notify, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtNotifyWait(notify, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtStreamSynchronize(0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtNotifyDestroy(notify);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(ProfilerLogFunctionTest, notify_record_mini)
{
    rtNotify_t notify;
    rtError_t error;
    int32_t device_id = 0;

    error = rtNotifyCreate(device_id, &notify);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtNotifyRecord(notify, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtNotifyWait(notify, NULL);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtStreamSynchronize(0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    error = rtNotifyDestroy(notify);
    EXPECT_EQ(error, RT_ERROR_NONE);
}