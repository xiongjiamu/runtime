/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <iostream>
#include <unistd.h>

#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#define protected public
#include "api.hpp"
#include "runtime.hpp"
#include "device.hpp"
#include "program.hpp"
#include "kernel/kernel.hpp"
#include "task_fail_callback_manager.hpp"
#undef private
#undef protected
#include "securec.h"

extern int64_t g_device_driver_version_stub;
extern unsigned char g_bin_data[];
extern const size_t g_bin_data_len;
static rtChipType_t g_chipType;

static drvError_t stubDavidGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_CORE_NUM) {
            *value = g_device_driver_version_stub;
        } else {
            *value = 0;
        }
    }
    return DRV_ERROR_NONE;
}


class MemoryCorruptionTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        MOCKER(halGetDeviceInfo).stubs().will(invoke(stubDavidGetDeviceInfo));
        char *socVer = "Ascend950PR_9599";
        MOCKER(halGetSocVersion).stubs().with(mockcpp::any(), outBoundP(socVer, strlen("Ascend950PR_9599")), mockcpp::any()).will(returnValue(DRV_ERROR_NONE));
        std::cout << "MemoryCorruptionTest SetUp" << std::endl;
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        g_chipType = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
    }

    static void TearDownTestCase()
    {
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetChipType(g_chipType);
        std::cout << "MemoryCorruptionTest TearDown" << std::endl;
    }

    void SetUp() override
    {
        Test::SetUp();
        (void)rtSetDevice(0);
    }

    void TearDown() override
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
        Test::TearDown();
    }
};

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_AicoreException)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    for (int i = 0; i < 256; i++) {
        tempBuffer[i] = static_cast<char>(i);
    }
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(&exceptionInfo, nullptr, 0));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_FusionAicoreCcuException)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_CCU;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(&exceptionInfo, nullptr, 0));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_DirectParameters)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionArgsInfo_t kernelInfo;
    (void)memset_s(&kernelInfo, sizeof(rtExceptionArgsInfo_t), 0, sizeof(rtExceptionArgsInfo_t));
    kernelInfo.exceptionKernelInfo.bin = bin_handle;
    kernelInfo.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(nullptr, nullptr, 0, bin_handle, &kernelInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_OtherException)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_UB;

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(&exceptionInfo, nullptr, 0));
}

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_NullBinHandle)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(&exceptionInfo, nullptr, 0));
}

TEST_F(MemoryCorruptionTest, TriggerMemoryCorruptionCheck_NullExceptionInfo)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    EXPECT_NO_THROW(TriggerMemoryCorruptionCheck(nullptr, nullptr, 0, bin_handle, nullptr));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, CheckKernelMemoryCorruption_Normal)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    for (int i = 0; i < 256; i++) {
        tempBuffer[i] = static_cast<char>(i);
    }
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionArgsInfo_t kernelInfo;
    (void)memset_s(&kernelInfo, sizeof(rtExceptionArgsInfo_t), 0, sizeof(rtExceptionArgsInfo_t));
    kernelInfo.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(CheckKernelMemoryCorruption(program, nullptr, 0, &kernelInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, CheckKernelMemoryCorruption_NullKernelInfo)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);

    EXPECT_NO_THROW(CheckKernelMemoryCorruption(program, nullptr, 0, nullptr));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, CheckKernelMemoryCorruption_NullKernelName)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);

    rtExceptionArgsInfo_t kernelInfo;
    (void)memset_s(&kernelInfo, sizeof(rtExceptionArgsInfo_t), 0, sizeof(rtExceptionArgsInfo_t));
    kernelInfo.exceptionKernelInfo.kernelName = nullptr;

    EXPECT_NO_THROW(CheckKernelMemoryCorruption(program, nullptr, 0, &kernelInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, CheckKernelMemoryCorruption_NullProgram)
{
    rtExceptionArgsInfo_t kernelInfo;
    (void)memset_s(&kernelInfo, sizeof(rtExceptionArgsInfo_t), 0, sizeof(rtExceptionArgsInfo_t));
    kernelInfo.exceptionKernelInfo.kernelName = "test_kernel";

    EXPECT_NO_THROW(CheckKernelMemoryCorruption(nullptr, nullptr, 0, &kernelInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullBinHandle)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = "test_kernel";

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_InvalidExceptionType)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = static_cast<rtExceptionExpandType_t>(999);

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullDevice)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 999;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = "test_kernel";

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_MemoryCorruptionCheck)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::MemCopySync)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_ZeroKernelLength)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_CrcMismatch)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    for (int i = 0; i < 256; i++) {
        tempBuffer[i] = static_cast<char>(i);
    }
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemAlloc)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::MemCopySync)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullKernel)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = "non_existent_kernel_name_xyz";

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullBinaryData)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    void *originalBinary = program->binary_;
    program->binary_ = nullptr;

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    program->binary_ = originalBinary;
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_FusionNullKernelName)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_AICPU;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.kernelName = nullptr;

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullProgram)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = nullptr;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = "test_kernel";

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullDeviceBaseAddr)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    program->SetBinBaseAddr(nullptr, 0);

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = "test_kernel";

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_HostMemAllocFail)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemAlloc)
        .stubs()
        .will(returnValue(ACL_ERROR_RT_DRV_INTERNAL_ERROR));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_MemCopySyncFail)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::MemCopySync)
        .stubs()
        .will(returnValue(ACL_ERROR_RT_DRV_INTERNAL_ERROR));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_FusionException)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::MemCopySync)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_AICPU;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_OtherExceptionType)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_CCU;

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_NullKernelInfo)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = nullptr;

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_FusionOtherType)
{
    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_FUSION;
    exceptionInfo.expandInfo.u.fusionInfo.type = RT_FUSION_AICORE_CCU;

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
}

TEST_F(MemoryCorruptionTest, TaskFailCallBackNotify_HostMemFreeFail)
{
    unsigned char *bin_data = g_bin_data;
    size_t bin_len = g_bin_data_len;
    rtBinHandle bin_handle = nullptr;
    rtDevBinary_t bin;
    bin.magic = RT_DEV_BINARY_MAGIC_ELF_AICUBE;
    bin.version = 2;
    bin.data = bin_data;
    bin.length = bin_len;
    EXPECT_EQ(rtBinaryLoad(&bin, &bin_handle), RT_ERROR_NONE);

    Program *program = RtPtrToPtr<Program *>(bin_handle);
    char tempBuffer[256] = {0};
    program->SetBinBaseAddr(static_cast<void *>(tempBuffer), 0);

    const std::string &kernelNames = program->GetKernelNamesBuffer();
    std::string actualKernelName = "test_kernel";
    if (!kernelNames.empty()) {
        size_t pos = kernelNames.find('\0');
        if (pos != std::string::npos) {
            actualKernelName = kernelNames.substr(0, pos);
        } else {
            actualKernelName = kernelNames;
        }
    }

    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::MemCopySync)
        .stubs()
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::HostMemFree)
        .stubs()
        .will(returnValue(ACL_ERROR_RT_DRV_INTERNAL_ERROR));

    rtExceptionInfo_t exceptionInfo;
    (void)memset_s(&exceptionInfo, sizeof(rtExceptionInfo_t), 0, sizeof(rtExceptionInfo_t));
    exceptionInfo.taskid = 1;
    exceptionInfo.streamid = 1;
    exceptionInfo.tid = 0;
    exceptionInfo.deviceid = 0;
    exceptionInfo.retcode = 100;
    exceptionInfo.expandInfo.type = RT_EXCEPTION_AICORE;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.bin = bin_handle;
    exceptionInfo.expandInfo.u.aicoreInfo.exceptionArgs.exceptionKernelInfo.kernelName = actualKernelName.c_str();

    EXPECT_NO_THROW(TaskFailCallBackNotify(&exceptionInfo));
    EXPECT_EQ(rtBinaryUnLoad(bin_handle), RT_ERROR_NONE);
}
