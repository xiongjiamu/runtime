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
#include "driver/ascend_hal.h"
#include "securec.h"
#include "runtime/rt.h"
#include "runtime/rts/rts.h"
#include "runtime/event.h"
#define private public
#define protected public
#include "runtime.hpp"
#include "api.hpp"
#include "api_impl.hpp"
#include "api_error.hpp"
#include "api_c.h"
#include "api_error.hpp"
#include "raw_device.hpp"
#include "npu_driver.hpp"
#include <fstream>
#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#undef protected
#undef private

using namespace testing;
using namespace cce::runtime;

class RtMemoryApiTest : public testing::Test
{

protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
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
        GlobalMockObject::verify();
        (void)rtDeviceReset(0);
    }

private:
    rtChipType_t originType_;
};

TEST_F(RtMemoryApiTest, rtReserveMemAddress)
{
    void *devPtr = nullptr;
    rtError_t error = rtReserveMemAddress(&devPtr, 0, 0, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halMemAddressReserve)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = rtReserveMemAddress(&devPtr, 0, 0, nullptr, 0);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtReleaseMemAddress)
{
    rtError_t error = rtReleaseMemAddress(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halMemAddressFree)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = rtReleaseMemAddress(nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtMallocPhysical)
{
    rtDrvMemHandle handle = nullptr;
    rtDrvMemProp_t prop = {};
    prop.mem_type = RT_MEMORY_DEFAULT;  // HBM 内存，当前只支持申请HBM内存
    prop.pg_type = 1;
    prop.side = 1;
    prop.devid = 0;
    prop.module_id = 0;
    size_t size = 32;

    MOCKER(halMemCreate)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));

    rtError_t error = rtMallocPhysical(&handle, size, &prop, 0);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtFreePhysical)
{
    rtDrvMemHandle handle = nullptr;
    rtError_t error = rtFreePhysical(handle);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halMemRelease)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = rtFreePhysical(handle);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtMapMem)
{
    rtError_t error = rtMapMem(nullptr, 0, 0, nullptr, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halMemMap)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = rtMapMem(nullptr, 0, 0, nullptr, 0);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtUnmapMem)
{
    rtError_t error = rtUnmapMem(nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halMemUnmap)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));
    error = rtUnmapMem(nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtSetIpcMemorySuperPodPid)
{
    rtError_t error;
    int32_t pids[2] = {100, 1000};
    error = rtSetIpcMemorySuperPodPid("test1", 100, pids, sizeof(pids)/sizeof(int32_t));
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(halShmemSetPodPid)
        .stubs()
        .will(returnValue(DRV_ERROR_INVALID_VALUE));

    error = rtSetIpcMemorySuperPodPid("test1", 100, pids, sizeof(pids)/sizeof(int32_t));
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtBindHostPid)
{
    rtBindHostpidInfo info = {};
    rtError_t error = rtBindHostPid(info);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(drvBindHostPid)
    .stubs()
    .will(returnValue(DRV_ERROR_INVALID_VALUE));  

    error = rtBindHostPid(info);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtUnbindHostPid)
{
    rtBindHostpidInfo info = {};
    rtError_t error = rtUnbindHostPid(info);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(drvUnbindHostPid)
    .stubs()
    .will(returnValue(DRV_ERROR_INVALID_VALUE));  

    error = rtUnbindHostPid(info);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtQueryProcessHostPid)
{
    rtError_t error;
    error = rtQueryProcessHostPid(0, nullptr, nullptr, nullptr, nullptr);
    EXPECT_EQ(error, RT_ERROR_NONE);

    MOCKER(drvQueryProcessHostPid)
    .stubs()
    .will(returnValue(DRV_ERROR_INVALID_VALUE));

    error = rtQueryProcessHostPid(0, nullptr, nullptr, nullptr, nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtMemoryApiTest, rtGetServerIDBySDID)
{
    rtError_t error;
    uint32_t sdid1 = 0x66660000U;
    uint32_t srvid = 0;

    error = rtGetServerIDBySDID(sdid1, &srvid);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    MOCKER(halParseSDID)
    .stubs()
    .will(returnValue(DRV_ERROR_INVALID_VALUE));

    error = rtGetServerIDBySDID(sdid1, &srvid);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
}

TEST_F(RtApiTest, host_register_pinned)
{
    rtError_t error;
    auto ptr = std::make_unique<uint32_t>();
    uintptr_t value = 0x123U;
    void **devPtr = (void **)&value;

    error = rtHostRegisterV2(ptr.get(), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtHostGetDevicePointer(ptr.get(), devPtr, 0U);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 1U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 2U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 3U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtsHostUnregister(ptr.get()); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtsHostUnregister(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U)); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

drvError_t halHostRegister_stub(void *hostPtr, UINT64 size, UINT32 flag, UINT32 devid, void **devPtr)
{
    *devPtr = hostPtr;
    return DRV_ERROR_NONE;
}

TEST_F(RtApiTest, host_register_pinned)
{
    rtError_t error;
    auto ptr = std::make_unique<uint32_t>();
    uintptr_t value = 0x123U;
    void **devPtr = (void **)&value;

    error = rtHostRegisterV2(ptr.get(), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtHostGetDevicePointer(ptr.get(), devPtr, 0U);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 1U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 2U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 3U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtsHostUnregister(ptr.get()); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtsHostUnregister(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U)); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

drvError_t halHostRegister_stub(void *hostPtr, UINT64 size, UINT32 flag, UINT32 devid, void **devPtr)
{
    *devPtr = hostPtr;
    return DRV_ERROR_NONE;
}

TEST_F(RtApiTest, host_register_pinned_mapped)
{
    rtError_t error;
    auto ptr = std::make_unique<uint32_t>();
    uintptr_t value = 0x123U;
    void **devPtr = (void **)&value;

    MOCKER(&halHostRegister)
        .stubs()
        .will(invoke(halHostRegister_stub));

    error = rtHostRegisterV2(ptr.get(), sizeof(uint32_t), RT_MEM_HOST_REGISTER_MAPPED | RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtHostGetDevicePointer(ptr.get(), devPtr, 0U);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, ptr.get());

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 1U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 2U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 3U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_ERROR_HOST_MEMORY_ALREADY_REGISTERED);

    error = rtHostRegisterV2(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtHostGetDevicePointer(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U), devPtr, 0U);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtHostGetDevicePointer(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 5U), devPtr, 1U);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
    EXPECT_EQ(*devPtr, nullptr);

    error = rtsHostUnregister(ptr.get()); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtsHostUnregister(RtValueToPtr<void *>(RtPtrToValue(ptr.get()) + 4U)); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    auto ptr2 = std::make_unique<uint32_t>();
    uintptr_t value2 = 0x123U;
    void **devPtr2 = (void **)&value2;

    error = rtsHostRegister(ptr2.get(), sizeof(uint32_t), RT_HOST_REGISTER_MAPPED, devPtr2);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    error = rtsHostUnregister(ptr2.get());
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

TEST_F(RtApiTest, pin_memory_attribute)
{
    rtError_t error;
    auto ptr = std::make_unique<uint32_t>();
    rtPointerAttributes_t attributes;

    error = rtHostRegisterV2(ptr.get(), sizeof(uint32_t), RT_MEM_HOST_REGISTER_PINNED);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    MOCKER(drvMemGetAttribute).stubs().will(invoke(drvMemGetAttribute_7));
    error = rtPointerGetAttributes(&attributes, ptr.get());
    EXPECT_EQ(error, RT_ERROR_NONE);
    EXPECT_EQ(attributes.locationType, RT_MEMORY_LOC_HOST);

    error = rtsHostUnregister(ptr.get()); 
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}