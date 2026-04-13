/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <string>
#include <iostream>

#include "acl/acl.h"
#include "acl/acl_rt.h"
#include "acl/acl_rt_allocator.h"
#include "acl/acl_mdlri.h"
#include "acl_stub.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace testing;
using namespace std;

class UTEST_ZXX_NewMacros : public testing::Test
{
protected:
    void SetUp() override
    {
        MockFunctionTest::aclStubInstance().ResetToDefaultMock();
        ON_CALL(MockFunctionTest::aclStubInstance(), GetPlatformResWithLock(_, _))
            .WillByDefault(Return(true));
    }
    void TearDown() override
    {
        Mock::VerifyAndClear((void *)(&MockFunctionTest::aclStubInstance()));
    }
};

// ============================================================
// ACL_REQUIRES_POSITIVE_REPORT 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtMalloc_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtMalloc(&ptr, 0, ACL_MEM_MALLOC_NORMAL_ONLY);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemcpyAsync_failed_with_zero_size)
{
    TcAclDevice dev;
    void *dst = nullptr;
    void *src = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtMemcpyAsync(dst, 0, src, 0, ACL_MEMCPY_HOST_TO_HOST, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMallocHost_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtMallocHost(&ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemAllocHost_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtMemAllocHost(&ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemset_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtMemset(ptr, 1024, 0, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemsetAsync_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtMemsetAsync(ptr, 1024, 0, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemManagedPrefetchAsync_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    aclrtMemManagedLocation location = {ACL_MEM_LOCATION_TYPE_DEVICE, 0};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemManagedPrefetchAsync(ptr, 0, location, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemAdvise_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    aclrtMemLocation location = {ACL_MEM_LOCATION_TYPE_DEVICE, 0};
    auto ret = aclrtMemAdvise(ptr, 0, location, ACL_MEM_ADVISE_SET_READ_MOSTLY);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtIpcGetMemHandle_failed_with_zero_size)
{
    TcAclDevice dev;
    aclIpcMemHandle handle = {};
    void *ptr = nullptr;
    auto ret = aclrtIpcGetMemHandle(handle, ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtIpcCloseMemHandle_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtIpcCloseMemHandle(ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtIpcMemAttach_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtIpcMemAttach(ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemGetAddressRange_failed_with_zero_size)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    void *baseAddr = nullptr;
    size_t rangeSize = 0;
    auto ret = aclrtMemGetAddressRange(ptr, 0, &baseAddr, &rangeSize);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemExportToShareMemHandle_failed_with_zero_size)
{
    TcAclDevice dev;
    aclIpcMemHandle handle = {};
    void *ptr = nullptr;
    auto ret = aclrtMemExportToShareMemHandle(handle, ptr, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolExportToShareMemHandle_failed_with_zero_size)
{
    TcAclDevice dev;
    aclIpcMemPoolHandle handle = {};
    aclrtMemPool pool = nullptr;
    auto ret = aclrtMemPoolExportToShareMemHandle(handle, pool, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolMallocAsync_failed_with_zero_size)
{
    TcAclDevice dev;
    aclrtMemPool pool = nullptr;
    void *ptr = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtMemPoolMallocAsync(pool, 0, &ptr, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// ACL_CHECK_RESERVED_PARAM_REPORT_RET 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtHostGetDevicePointer_failed_with_nonzero_flag)
{
    TcAclDevice dev;
    void *pHost = nullptr;
    void *pDevice = nullptr;
    auto ret = aclrtHostGetDevicePointer(pHost, &pDevice, 1);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtDeviceEnablePeerAccess_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    auto ret = aclrtDeviceEnablePeerAccess(1, 1);
    EXPECT_EQ(ret, ACL_ERROR_FEATURE_UNSUPPORTED);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemManagedPrefetchAsync_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    aclrtMemManagedLocation location = {ACL_MEM_LOCATION_TYPE_DEVICE, 0};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemManagedPrefetchAsync(ptr, 1024, location, 1, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemImportFromShareableHandleV2_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    void *shareableHandle = nullptr;
    aclrtDrvMemHandle handle = nullptr;
    auto ret = aclrtMemImportFromShareableHandleV2(shareableHandle, ACL_MEM_SHARED_HANDLE_TYPE_FD, 1, &handle);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMallocPhysical_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    aclrtDrvMemHandle handle = nullptr;
    aclrtPhysicalMemProp prop = {};
    prop.handleType = ACL_MEM_HANDLE_TYPE_NONE;
    prop.allocationType = ACL_MEM_ALLOCATION_TYPE_PINNED;
    prop.location.type = ACL_MEM_LOCATION_TYPE_DEVICE;
    prop.location.id = 0;
    auto ret = aclrtMallocPhysical(&handle, 1024, &prop, 1);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// ACL_REQUIRES_PARAM_EQUAL_REPORT 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtMemAttach_failed_with_invalid_flag)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtMemAttach(ptr, 1024, ACL_RT_MEM_ATTACH_DEFAULT);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemCreateImportedMemoryWithHandle_failed_with_invalid_handleType)
{
    TcAclDevice dev;
    aclMemHandle handle = {};
    aclMemImportedMemoryDesc desc = {};
    aclMemImportedMemory importedMem = nullptr;
    desc.handleType = ACL_MEM_HANDLE_TYPE_FD;
    auto ret = aclrtMemCreateImportedMemoryWithHandle(handle, &desc, &importedMem, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemCreateImportedMemoryWithHandle_failed_with_invalid_allocationType)
{
    TcAclDevice dev;
    aclMemHandle handle = {};
    aclMemImportedMemoryDesc desc = {};
    aclMemImportedMemory importedMem = nullptr;
    desc.handleType = ACL_MEM_HANDLE_TYPE_NONE;
    desc.allocationType = ACL_MEM_ALLOCATION_TYPE_VIRTUAL;
    auto ret = aclrtMemCreateImportedMemoryWithHandle(handle, &desc, &importedMem, 0);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemGetAddressRange_failed_with_invalid_flags)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    void *baseAddr = nullptr;
    size_t rangeSize = 0;
    auto ret = aclrtMemGetAddressRange(ptr, 1024, &baseAddr, &rangeSize, 1);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemExportToShareMemHandle_failed_with_invalid_flags)
{
    TcAclDevice dev;
    aclIpcMemHandle handle = {};
    void *ptr = nullptr;
    auto ret = aclrtMemExportToShareMemHandle(handle, ptr, 1024, 1);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtSetStreamThreadLevel_failed_with_invalid_level)
{
    TcAclDevice dev;
    auto ret = aclrtSetStreamThreadLevel(ACL_RT_THREAD_LEVEL_DEFAULT);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtUnsetStreamThreadLevel_failed_with_invalid_level)
{
    TcAclDevice dev;
    auto ret = aclrtUnsetStreamThreadLevel(ACL_RT_THREAD_LEVEL_DEFAULT);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// ACL_CHECK_INVALID_VALUE_WITH_EXPECT 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtIpcOpenMemHandle_failed_with_invalid_flags)
{
    TcAclDevice dev;
    aclIpcMemHandle handle = {};
    void *ptr = nullptr;
    auto ret = aclrtIpcOpenMemHandle(&ptr, handle, 2);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolExportToShareMemHandle_failed_with_invalid_flags)
{
    TcAclDevice dev;
    aclIpcMemPoolHandle handle = {};
    aclrtMemPool pool = nullptr;
    auto ret = aclrtMemPoolExportToShareMemHandle(handle, pool, 1024, 2);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtSetStreamOverflowSwitch_failed_with_invalid_flag)
{
    TcAclDevice dev;
    aclrtStream stream = nullptr;
    auto ret = aclrtSetStreamOverflowSwitch(stream, 2);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtReserveMemAddressNoUCMemory_failed_with_invalid_flags)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtReserveMemAddressNoUCMemory(&ptr, 1024, 0, nullptr, 2);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemP2PMap_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    void *ptr = nullptr;
    auto ret = aclrtMemP2PMap(ptr, 1024, 0, 1);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolCreate_failed_with_invalid_allocType)
{
    TcAclDevice dev;
    aclrtMemPool pool = nullptr;
    aclrtMemPoolProps props = {};
    props.allocType = ACL_MEM_ALLOCATION_TYPE_VIRTUAL;
    props.location.type = ACL_MEM_LOCATION_TYPE_DEVICE;
    props.location.id = 0;
    auto ret = aclrtMemPoolCreate(&pool, &props);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolCreate_failed_with_invalid_locationType)
{
    TcAclDevice dev;
    aclrtMemPool pool = nullptr;
    aclrtMemPoolProps props = {};
    props.allocType = ACL_MEM_ALLOCATION_TYPE_PINNED;
    props.location.type = ACL_MEM_LOCATION_TYPE_HOST;
    props.location.id = 0;
    auto ret = aclrtMemPoolCreate(&pool, &props);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// ACL_CHECK_INVALID_PARAM_NO_VALUE 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPoolCreate_failed_with_nonnull_reserved)
{
    TcAclDevice dev;
    aclrtMemPool pool = nullptr;
    aclrtMemPoolProps props = {};
    props.allocType = ACL_MEM_ALLOCATION_TYPE_PINNED;
    props.location.type = ACL_MEM_LOCATION_TYPE_DEVICE;
    props.location.id = 0;
    props.reserved[0] = 1;
    auto ret = aclrtMemPoolCreate(&pool, &props);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtGetDeviceUtilization_failed_with_nonnull_utilizationExtend)
{
    TcAclDevice dev;
    aclrtDeviceUtilizationInfo info = {};
    aclrtDeviceUtilizationExtend extend = {};
    info.utilizationExtend = &extend;
    auto ret = aclrtGetDeviceUtilization(0, ACL_UTILIZATION_AICORE, &info);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclmdlRIBuildEnd_failed_with_nonnull_reserve)
{
    TcAclDevice dev;
    aclmdlRI modelRI = nullptr;
    void *reserve = (void*)0x01;
    auto ret = aclmdlRIBuildEnd(modelRI, reserve);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtSwitchStream_failed_with_nonnull_falseStream)
{
    TcAclDevice dev;
    void *leftValue = nullptr;
    void *rightValue = nullptr;
    aclrtStream trueStream = nullptr;
    aclrtStream falseStream = (aclrtStream)0x01;
    aclrtStream stream = nullptr;
    auto ret = aclrtSwitchStream(leftValue, ACL_CONDITION_EQUAL, rightValue,
                                  ACL_SWITCH_DATA_TYPE_INT, trueStream, falseStream, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtLaunchKernel_failed_with_nonnull_reserve)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    aclrtStream stream = nullptr;
    void *reserve = (void*)0x01;
    auto ret = aclrtLaunchKernel(kernelBin, 1, nullptr, 0, reserve, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// kernel.cpp ACL_REQUIRES_POSITIVE_REPORT 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtLaunchKernel_failed_with_zero_numBlocks)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtLaunchKernel(kernelBin, 0, nullptr, 0, nullptr, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtGetKernelBinDumpData_failed_with_zero_dataSize)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    void *data = nullptr;
    size_t dataSize = 0;
    auto ret = aclrtGetKernelBinDumpData(kernelBin, &data, &dataSize);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtGetKernelBinDumpDataSize_failed_with_zero_size)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    size_t size = 0;
    auto ret = aclrtGetKernelBinDumpDataSize(kernelBin, &size);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtQueryKernelBin_failed_with_zero_size)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    void *data = nullptr;
    size_t size = 0;
    auto ret = aclrtQueryKernelBin(kernelBin, &data, &size);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtLaunchKernelByParma_failed_with_zero_paramSize)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    aclrtStream stream = nullptr;
    auto ret = aclrtLaunchKernelByParma(kernelBin, nullptr, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtKernelGetInfo_failed_with_zero_infoSize)
{
    TcAclDevice dev;
    aclrtKernelBin kernelBin = nullptr;
    void *info = nullptr;
    size_t infoSize = 0;
    auto ret = aclrtKernelGetInfo(kernelBin, ACL_KERNEL_BIN_INFO_TYPE_DATA, info, &infoSize);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// acl.cpp ACL_CHECK_FILE_OPEN_FAILED 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclInit_failed_with_nonexistent_config_file)
{
    const char *configPath = "/nonexistent/path/config.json";
    aclError ret = aclInit(configPath);
    EXPECT_NE(ret, ACL_SUCCESS);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

// ============================================================
// ACL_REQUIRES_POSITIVE_REPORT batch 测试用例
// ============================================================

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPrefetchBatchAsync_failed_with_zero_count)
{
    TcAclDevice dev;
    const void *ptrs[1] = {nullptr};
    size_t sizes[1] = {1024};
    aclrtMemLocation locations[1] = {{ACL_MEM_LOCATION_TYPE_DEVICE, 0}};
    size_t locationIdxs[1] = {0};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemPrefetchBatchAsync(ptrs, sizes, 0, locations, 1, locationIdxs, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPrefetchBatchAsync_failed_with_zero_numPrefetchLocs)
{
    TcAclDevice dev;
    const void *ptrs[1] = {nullptr};
    size_t sizes[1] = {1024};
    aclrtMemLocation locations[1] = {{ACL_MEM_LOCATION_TYPE_DEVICE, 0}};
    size_t locationIdxs[1] = {0};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemPrefetchBatchAsync(ptrs, sizes, 1, locations, 0, locationIdxs, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPrefetchBatchAsync_failed_with_count_less_than_numPrefetchLocs)
{
    TcAclDevice dev;
    const void *ptrs[1] = {nullptr};
    size_t sizes[1] = {1024};
    aclrtMemLocation locations[2] = {{ACL_MEM_LOCATION_TYPE_DEVICE, 0}, {ACL_MEM_LOCATION_TYPE_DEVICE, 1}};
    size_t locationIdxs[2] = {0, 1};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemPrefetchBatchAsync(ptrs, sizes, 1, locations, 2, locationIdxs, 0, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}

TEST_F(UTEST_ZXX_NewMacros, aclrtMemPrefetchBatchAsync_failed_with_nonzero_flags)
{
    TcAclDevice dev;
    const void *ptrs[1] = {nullptr};
    size_t sizes[1] = {1024};
    aclrtMemLocation locations[1] = {{ACL_MEM_LOCATION_TYPE_DEVICE, 0}};
    size_t locationIdxs[1] = {0};
    aclrtStream stream = nullptr;
    auto ret = aclrtMemPrefetchBatchAsync(ptrs, sizes, 1, locations, 1, locationIdxs, 1, stream);
    EXPECT_EQ(ret, ACL_ERROR_INVALID_PARAM);
    RTS_EVENTLOG("\n %s", aclGetRecentErrMsg());
}