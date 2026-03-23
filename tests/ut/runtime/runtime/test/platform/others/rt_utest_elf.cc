/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
// #define private public
#include "runtime.hpp"
#include "program.hpp"
#undef private
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include "securec.h"
#include <thread>
#include <unistd.h>
#include "device.hpp"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "thread_local_container.hpp"

#include "elf.hpp"

using namespace testing;
using namespace cce::runtime;

class ChipELFTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        std::cout<<"ELF test start"<<std::endl;

    }

    static void TearDownTestCase()
    {
        std::cout<<"ELF test start end"<<std::endl;

    }

    // Some expensive resource shared by all tests.
    virtual void SetUp()
    {
        rtSetDevice(0);
        std::cout << "a test SetUP" << std::endl;
		GlobalMockObject::verify();
    }
    virtual void TearDown()
    {
        rtDeviceReset(0);
        std::cout << "a test TearDown" << std::endl;
		GlobalMockObject::verify();
    }
};

TEST_F(ChipELFTest, ELF_UPDATE_FUNC_TYPE_BY_PROG_TYPE)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtChipType_t chipType = rtInstance->GetChipType();

    ElfKernelInfo kernelInfo;
    kernelInfo.funcType = KERNEL_FUNCTION_TYPE_INVALID;
    bool isUpdate = false;
    uint32_t progType = Program::MACH_AI_CPU;

    isUpdate = true;
    rtInstance->SetChipType(CHIP_DAVID);
    GlobalContainer::SetRtChipType(CHIP_DAVID);
    UpdateFuncTypeByProgType(&kernelInfo, progType, &isUpdate);
    EXPECT_EQ(kernelInfo.funcType, KERNEL_FUNCTION_TYPE_INVALID);
    EXPECT_EQ(isUpdate, false);

    isUpdate = true;
    progType = Program::MACH_AI_CORE;
    UpdateFuncTypeByProgType(&kernelInfo, progType, &isUpdate);
    EXPECT_EQ(kernelInfo.funcType, KERNEL_FUNCTION_TYPE_AIC);
    EXPECT_EQ(isUpdate, true);

    progType = Program::MACH_AI_VECTOR;
    UpdateFuncTypeByProgType(&kernelInfo, progType, &isUpdate);
    EXPECT_EQ(kernelInfo.funcType, KERNEL_FUNCTION_TYPE_AIV);
    EXPECT_EQ(isUpdate, true);
    rtInstance->SetChipType(chipType);
    GlobalContainer::SetRtChipType(chipType);
}

TEST_F(ChipELFTest, UpdateKernelsInfoMiniV3)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtChipType_t chipType = rtInstance->GetChipType();
    rtInstance->SetChipType(CHIP_MINI_V3);
    GlobalContainer::SetRtChipType(CHIP_MINI_V3);

    rtElfData elfData = {};
    elfData.kernel_num = 1;
    bool isSupportMix = true;

    RtKernel newKernels;
    newKernels.name = new (std::nothrow) char[5];
    strcpy_s(newKernels.name, 5, "test");
    newKernels.offset = 0;
    newKernels.length = 1;
    newKernels.funcType = 1;
    newKernels.crossCoreSync = 1;
    newKernels.taskRation = 1;
    newKernels.dfxSize = 1;

    ElfKernelInfo * kernelInfo = new (std::nothrow) ElfKernelInfo();
    if (kernelInfo == nullptr) {
        return;
    }
    kernelInfo->funcType = 1;
    kernelInfo->crossCoreSync = FUNC_NO_USE_SYNC;
    kernelInfo->taskRation[0] = 0U; // init value 0
    kernelInfo->taskRation[1] = 0U; // init value 0
    kernelInfo->dfxAddr = nullptr;
    kernelInfo->dfxSize = 0ULL;
    std::map<std::string, ElfKernelInfo *> kernelInfoMap;

    std::string kernelName = "test";
    kernelInfoMap[kernelName] = kernelInfo;

    rtError_t rtn = UpdateKernelsInfo(kernelInfoMap, &newKernels, &elfData, &isSupportMix);
    EXPECT_EQ(rtn, RT_ERROR_NONE);
    delete [] newKernels.name;
    delete kernelInfo;
    kernelInfo = NULL;
    rtInstance->SetChipType(chipType);
    GlobalContainer::SetRtChipType(chipType);
}
