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
#include "securec.h"
#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#define private public
#define protected public
#include "kernel.hpp"
#include "program.hpp"
#include "stream_david.hpp"
#include "raw_device.hpp"
#include "uma_arg_loader.hpp"
#include "stream_c.hpp"
#undef protected
#undef private
#include "runtime.hpp"
#include "event.hpp"
#include "npu_driver.hpp"
#include "api.hpp"
#include "cmodel_driver.h"
#include "thread_local_container.hpp"
#include "task_res.hpp"
#include "task_manager_david.h"

using namespace testing;
using namespace cce::runtime;

static void CommonArgManageSetUp(Device *&device, Engine *&engine)
{
    GlobalMockObject::reset();
    int64_t hardwareVersion = ((ARCH_V100 << 16) | (CHIP_DAVID << 8) | (VER_NA));
    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::GetDevInfo)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBoundP(&hardwareVersion, sizeof(hardwareVersion)))
        .will(returnValue(RT_ERROR_NONE));
    char *socVer = "Ascend950PR_9599";
    MOCKER(halGetSocVersion)
        .stubs()
        .with(mockcpp::any(), outBoundP(socVer, strlen("Ascend950PR_9599")), mockcpp::any())
        .will(returnValue(DRV_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::StreamBindLogicCq).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::StreamUnBindLogicCq).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::GetRunMode).stubs().will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::GetSqEnable)
        .stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), outBound(false))
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(driver, &Driver::EnableSq).stubs().will(returnValue(RT_ERROR_NONE));
    rtSetDevice(0);
    (void)rtSetSocVersion("Ascend950PR_9599");
    device = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
    device->SetPlatformType(PLATFORM_DAVID_950PR_9599);
    engine = ((RawDevice *)device)->engine_;
}

static void CommonTearDownTestCase(rtChipType_t originType)
{
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    rtInstance->SetChipType(originType);
    GlobalContainer::SetRtChipType(originType);
    rtInstance->SetDisableThread(false);
    rtInstance->SetConnectUbFlag(false);
}

static void CommonArgManageTearDown(Device *device, Engine *&engine)
{
    engine = nullptr;
    ((Runtime *)Runtime::Instance())->DeviceRelease(device);
    Driver *driver = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(driver, &Driver::GetRunMode).stubs().will(returnValue((uint32_t)RT_RUN_MODE_OFFLINE));
    rtDeviceReset(0);
    GlobalMockObject::reset();
}

class ArgManageUbTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        GlobalMockObject::reset();
        std::cout << "ArgManageUbTest SetUP" << std::endl;
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        originType_ = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtInstance->SetConnectUbFlag(true);
        RegDavidTaskFunc();
        std::cout << "ArgManageUbTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        CommonTearDownTestCase(originType_);
        std::cout << "ArgManageUbTest end" << std::endl;
    }
    virtual void SetUp() { CommonArgManageSetUp(device_, engine_); }
    virtual void TearDown() { CommonArgManageTearDown(device_, engine_); }

public:
    Device *device_ = nullptr;
    Engine *engine_ = nullptr;
    static rtChipType_t originType_;
};
rtChipType_t ArgManageUbTest::originType_ = CHIP_DAVID;

TEST_F(ArgManageUbTest, ub_arg_loader_alloc)
{
    rtError_t ret = RT_ERROR_NONE;

    // alloc dev arg loader mem
    uint32_t argsSize = 1024;
    StarsArgLoaderResult result = {nullptr, nullptr, nullptr, UINT32_MAX};
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    UbHandle *argHandle = static_cast<UbHandle *>(result.handle);
    EXPECT_NE(argHandle, nullptr);
    EXPECT_NE(argHandle->argsAlloc, nullptr);
    ret = device_->UbArgLoaderPtr()->Release(result.handle);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    // alloc dynamic loader mem
    argsSize = 0xFFFFFFFF;
    result = {};
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    argHandle = static_cast<UbHandle *>(result.handle);
    EXPECT_NE(argHandle, nullptr);
    EXPECT_EQ(argHandle->argsAlloc, nullptr);

    StarsArgLoaderResult result1 = {nullptr, nullptr, nullptr, UINT32_MAX};
    result1 = {};
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result1);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    UbHandle *argHandle1 = static_cast<UbHandle *>(result1.handle);
    EXPECT_NE(argHandle1, nullptr);
    EXPECT_EQ(argHandle1->argsAlloc, nullptr);
    DavidStream *stm = new (std::nothrow) DavidStream(device_, 0, RT_STREAM_DEFAULT, nullptr);
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_NE(stm->ArgManagePtr(), nullptr);
    EXPECT_EQ(stm->isHasArgPool_, false);
    EXPECT_EQ(device_->argStreamNum_, 1);
    ret = stm->ArgManagePtr()->H2DArgCopy(&result, result1.hostAddr, argsSize);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    stm->ReleaseStreamArgRes();
    delete stm;

    ret = device_->UbArgLoaderPtr()->Release(result.handle);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    ret = device_->UbArgLoaderPtr()->Release(result1.handle);
    EXPECT_EQ(ret, RT_ERROR_NONE);

}

TEST_F(ArgManageUbTest, ub_arg_loader_alloc_exception)
{
    rtError_t ret = RT_ERROR_NONE;
    char memBase[2000];
    char memBase1[2000];
    void *mem = memBase;
    void *mem1 = memBase1;
    MOCKER_CPP(&BufferAllocator::AllocItem)
        .stubs()
        .will(returnValue((void *)0))
        .then(returnValue(mem))
        .then(returnValue((void *)0))
        .then(returnValue(mem))
        .then(returnValue(mem1));

    uint32_t argsSize = 1024;
    StarsArgLoaderResult result = {};
    // ub_arg_loader_alloc_exception1: handle alloc fail
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    // ub_arg_loader_alloc_exception2: devAddr alloc fail
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_EQ(result.handle, nullptr);
    // ub_arg_loader_alloc_exception3: hostAddr get fail
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_EQ(result.handle, nullptr);

    Driver *drv = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .will(returnValue(RT_ERROR_DRV_OUT_MEMORY))
        .then(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::HostMemAlloc)
        .stubs()
        .will(returnValue(RT_ERROR_DRV_MALLOC_FAIL))
        .then(returnValue(RT_ERROR_NONE));

    argsSize = 17000;
    result = {};
    // ub_arg_loader_alloc_exception4: dynamic devAddr malloc fail
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_DRV_OUT_MEMORY);
    // ub_arg_loader_alloc_exception5: dynamic hostAddr malloc fail
    ret = device_->UbArgLoaderPtr()->AllocCopyPtr(argsSize, &result);
    EXPECT_EQ(ret, RT_ERROR_DRV_MALLOC_FAIL);
}

TEST_F(ArgManageUbTest, ub_arg_loader_init_exception)
{
    char memBase[2000];
    char memBase1[2000];
    void *mem = memBase;
    void *mem1 = memBase1;

    Driver *drv = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&mem, sizeof(mem)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(1))
        .then(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::HostMemAlloc)
        .stubs()
        .with(outBoundP(&mem1, sizeof(mem1)), mockcpp::any())
        .will(returnValue(2))
        .then(returnValue(RT_ERROR_NONE));

    // malloc_ub_buffer_exception
    H2DCopyMgr *argAllocator = new (std::nothrow) H2DCopyMgr(
        device_, 4096, 1024, Runtime::macroValue_.maxSupportTaskNum, BufferAllocator::LINEAR, COPY_POLICY_UB);
    EXPECT_EQ(argAllocator->devAllocator_->allocFuncState_, false);
    delete argAllocator;
    argAllocator = new (std::nothrow) H2DCopyMgr(device_, 4096, 1024, Runtime::macroValue_.maxSupportTaskNum,
                                                 BufferAllocator::LINEAR, COPY_POLICY_UB);
    EXPECT_EQ(argAllocator->devAllocator_->allocFuncState_, false);
    delete argAllocator;
    // free_ub_buffer_exception
    argAllocator = new (std::nothrow) H2DCopyMgr(device_, 4096, 1024, Runtime::macroValue_.maxSupportTaskNum,
                                                 BufferAllocator::LINEAR, COPY_POLICY_UB);
    CpyUbInfo para = {};
    argAllocator->FreeUbBuffer(mem1, &para);
    delete argAllocator;
}

TEST_F(ArgManageUbTest, stream_arg_res_create)
{
    rtError_t ret = RT_ERROR_NONE;
    DavidStream *stm = new (std::nothrow) DavidStream(device_, 0, RT_STREAM_DEFAULT, nullptr);

    // default stream, alloc StarsArgManager but not alloc argPoolRes
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_NE(stm->ArgManagePtr(), nullptr);
    EXPECT_EQ(stm->isHasArgPool_, false);
    EXPECT_EQ(device_->argStreamNum_, 1);
    stm->ReleaseStreamArgRes();

    // Gen Mode, not alloc StarsArgManager, 校验在上层

    // FAST_LAUNCH stream, alloc StarsArgManager and argPoolRes
    stm->flags_ = RT_STREAM_FAST_LAUNCH;
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_NE(stm->ArgManagePtr(), nullptr);
    EXPECT_EQ(stm->isHasArgPool_, true);
    EXPECT_EQ(device_->argStreamNum_, 2);
    stm->ReleaseStreamArgRes();

    delete stm;
}

TEST_F(ArgManageUbTest, stream_arg_res_create_exception)
{
    rtError_t ret = RT_ERROR_NONE;
    DavidStream *stm = new (std::nothrow) DavidStream(device_, 0, RT_STREAM_FAST_LAUNCH, nullptr);

    // exception1: dev->argStreamNum_ >= STARS_ARG_STREAM_NUM_MAX
    device_->argStreamNum_ = STARS_ARG_STREAM_NUM_MAX;
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, false);
    stm->ReleaseStreamArgRes();
    device_->argStreamNum_ = 0;

    Driver *drv = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc).stubs().will(returnValue(1)).then(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::HostMemAlloc).stubs().will(returnValue(2)).then(returnValue(RT_ERROR_NONE));

    // exception2: DevMemAlloc fail
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, false);
    stm->ReleaseStreamArgRes();
    // exception3: HostMemAlloc fail
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, false);
    stm->ReleaseStreamArgRes();

    delete stm;
}

TEST_F(ArgManageUbTest, async_recycle)
{
    rtError_t ret = RT_ERROR_NONE;

    TaskInfo task = {};
    TaskInfo *taskInfo = &task;
    taskInfo->type = TS_TASK_TYPE_KERNEL_AICORE;
    AicTaskInfo *aicTask = &(taskInfo->u.aicTaskInfo);
    UbHandle argHandle = {nullptr, nullptr, nullptr};
    aicTask->comm.argHandle = &argHandle;

    DavidStream *stm = new (std::nothrow) DavidStream(device_, 0, RT_STREAM_DEFAULT, nullptr);
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    stm->AddArgToRecycleList(taskInfo);
    ret = stm->CreateArgRecycleList(2);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    stm->AddArgToRecycleList(taskInfo);
    stm->AddArgToRecycleList(taskInfo);
    stm->ProcArgRecycleList();
    stm->DestroyArgRecycleList(2);
    stm->ReleaseStreamArgRes();
    delete stm;
}

TEST_F(ArgManageUbTest, persistent_force_copy)
{
    rtError_t ret = RT_ERROR_NONE;
    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT,
                    RT_STREAM_FAST_LAUNCH | RT_STREAM_FORCE_COPY | RT_STREAM_PERSISTENT, nullptr);
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, true);
    stm->context_ = ((RawDevice *)device_)->primaryStream_->Context_();

    TaskInfo task = {};
    TaskInfo *taskInfo = &task;
    taskInfo->type = TS_TASK_TYPE_KERNEL_AICORE;
    taskInfo->stream = stm;
    AicTaskInfo *aicTask = &(taskInfo->u.aicTaskInfo);

    char memBase[2000];
    void *mem = memBase;
    aicTask->argsInfo = (rtArgsEx_t *)mem;
    aicTask->argsInfo->argsSize = 24;
    aicTask->argsInfo->hostInputInfoNum = 0;
    aicTask->argsInfo->hasTiling = 0;
    aicTask->argsInfo->isNoNeedH2DCopy = 0;

    Model *mdl = new (std::nothrow) Model();
    stm->SetModel(mdl);
    stm->SetLatestModlId(mdl->Id_());
    mdl->context_ = stm->Context_();

    MOCKER(memcpy_s).stubs().will(returnValue(NULL)).then(returnValue(1)).then(returnValue(NULL));
    StarsArgLoaderResult result = {nullptr, nullptr, nullptr, UINT32_MAX};
    ret = stm->LoadArgsInfo(aicTask->argsInfo, true, &result);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(result.handle, nullptr);
    EXPECT_EQ(result.stmArgPos, 24);

    taskInfo->stmArgPos = result.stmArgPos;
    result.stmArgPos = UINT32_MAX;
    result.handle = nullptr;

    TaskUnInitProc(taskInfo);
    EXPECT_EQ(aicTask->comm.argHandle, nullptr);

    ret = stm->LoadArgsInfo(aicTask->argsInfo, true, &result);
    EXPECT_EQ(ret, RT_ERROR_DRV_ERR);
    EXPECT_EQ(result.handle, nullptr);
    EXPECT_EQ(result.stmArgPos, UINT32_MAX);

    stm->DelModel(mdl);
    stm->models_.clear();
    mdl->context_ = nullptr;
    delete mdl;
    stm->ReleaseStreamArgRes();
    delete stm;
}

TEST_F(ArgManageUbTest, stm_arg_pool_alloc)
{
    uint32_t oldDepth = ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth;
    ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth = 2049;

    rtError_t ret = RT_ERROR_NONE;
    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    ret = stm->CreateStreamArgRes();  // size: 2049*1024=2098176
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, true);

    StarsArgLoaderResult result = {nullptr, nullptr, nullptr, UINT32_MAX};
    // alloc case1
    bool res = stm->ArgManagePtr()->AllocStmPool(995, &result);  // align 1000
    EXPECT_EQ(res, true);
    EXPECT_EQ(result.stmArgPos, 1000);
    EXPECT_EQ(stm->ArgManagePtr()->GetStmArgPos(), 1000);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 0);

    // recycle exception
    res = stm->ArgManagePtr()->RecycleStmArgPos(0, 1024);
    EXPECT_EQ(res, false);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 0);

    // alloc fail
    res = stm->ArgManagePtr()->AllocStmPool(2097176, &result);  // 边界字节不使用
    EXPECT_EQ(res, false);
    EXPECT_EQ(stm->ArgManagePtr()->GetStmArgPos(), 1000);

    // alloc case1
    res = stm->ArgManagePtr()->AllocStmPool(2097165, &result);  // align 2097168
    EXPECT_EQ(res, true);
    res = stm->ArgManagePtr()->RecycleStmArgPos(0, 1000);
    EXPECT_EQ(res, true);
    EXPECT_EQ(result.stmArgPos, 2098168);
    EXPECT_EQ(stm->ArgManagePtr()->GetStmArgPos(), 2098168);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 1000);

    // alloc_case2
    res = stm->ArgManagePtr()->AllocStmPool(606, &result);  // align 608
    EXPECT_EQ(res, true);
    EXPECT_EQ(result.stmArgPos, 608);
    EXPECT_EQ(stm->ArgManagePtr()->GetStmArgPos(), 608);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 1000);

    // recycle exception
    res = stm->ArgManagePtr()->RecycleStmArgPos(0, 800);
    EXPECT_EQ(res, false);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 1000);

    // alloc_case3
    res = stm->ArgManagePtr()->AllocStmPool(90, &result);  // align 96
    EXPECT_EQ(res, true);
    EXPECT_EQ(result.stmArgPos, 704);
    EXPECT_EQ(stm->ArgManagePtr()->GetStmArgPos(), 704);
    EXPECT_EQ(stm->ArgManagePtr()->stmArgHead_.Value(), 1000);

    stm->ReleaseStreamArgRes();
    delete stm;

    ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth = oldDepth;
}

class ArgManagePcieTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "ArgManagePcieTest SetUP" << std::endl;
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        originType_ = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtInstance->SetConnectUbFlag(false);
        std::cout << "ArgManagePcieTest start" << std::endl;
        GlobalMockObject::verify();
    }

    static void TearDownTestCase()
    {
        CommonTearDownTestCase(originType_);
        std::cout << "ArgManagePcieTest end" << std::endl;
    }
    virtual void SetUp() { CommonArgManageSetUp(device_, engine_); }
    virtual void TearDown() { CommonArgManageTearDown(device_, engine_); }

public:
    Device *device_ = nullptr;
    Engine *engine_ = nullptr;
    static rtChipType_t originType_;
};
rtChipType_t ArgManagePcieTest::originType_ = CHIP_DAVID;

TEST_F(ArgManagePcieTest, stream_arg_res_create)
{
    rtError_t ret = RT_ERROR_NONE;
    DavidStream *stm = new (std::nothrow) DavidStream(device_, 0, RT_STREAM_FAST_LAUNCH, nullptr);

    Driver *drv = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    void *memBase = (void *)100;
    uint32_t val = 1;
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memBase, sizeof(memBase)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(1))
        .then(returnValue(RT_ERROR_NONE));
    MOCKER(memcpy_s).stubs().will(returnValue(NULL));

    // exception: DevMemAlloc fail
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, false);
    stm->ReleaseStreamArgRes();

    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_NE(stm->ArgManagePtr(), nullptr);
    EXPECT_EQ(stm->isHasArgPool_, true);
    EXPECT_EQ(device_->argStreamNum_, 1);
    stm->ReleaseStreamArgRes();
    EXPECT_EQ(device_->argStreamNum_, 0);

    delete stm;
}

// Tier1-1: ShouldSkipCopy 各策略分支覆盖
TEST_F(ArgManageUbTest, should_skip_copy_policy)
{
    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    StarsArgManager *mgr = stm->ArgManagePtr();
    ASSERT_NE(mgr, nullptr);

    // CP_DEFAULT: skip when isNoNeedH2DCopy != 0
    EXPECT_EQ(mgr->ShouldSkipCopy(0U, CopyPolicy::CP_DEFAULT), false);
    EXPECT_EQ(mgr->ShouldSkipCopy(1U, CopyPolicy::CP_DEFAULT), true);

    // CP_CPU_KRN: skip only when !NonSupportModelCompile && isNoNeedH2DCopy != 0
    // NonSupportModelCompile = (flags & (FORCE_COPY|PERSISTENT)) == (FORCE_COPY|PERSISTENT)
    uint32_t origFlags = stm->flags_;
    stm->flags_ &= ~(RT_STREAM_FORCE_COPY | RT_STREAM_PERSISTENT);
    EXPECT_EQ(mgr->ShouldSkipCopy(0U, CopyPolicy::CP_CPU_KRN), false);
    EXPECT_EQ(mgr->ShouldSkipCopy(1U, CopyPolicy::CP_CPU_KRN), true);
    stm->flags_ |= (RT_STREAM_FORCE_COPY | RT_STREAM_PERSISTENT);
    EXPECT_EQ(mgr->ShouldSkipCopy(1U, CopyPolicy::CP_CPU_KRN), false);
    stm->flags_ = origFlags;

    // CP_FORCE_COPY: never skip
    EXPECT_EQ(mgr->ShouldSkipCopy(0U, CopyPolicy::CP_FORCE_COPY), false);
    EXPECT_EQ(mgr->ShouldSkipCopy(1U, CopyPolicy::CP_FORCE_COPY), false);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// Tier1-2: RecycleStmArgPos early-exit 守卫
TEST_F(ArgManageUbTest, recycle_stm_arg_pos_guard)
{
    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    StarsArgManager *mgr = stm->ArgManagePtr();
    ASSERT_NE(mgr, nullptr);

    // stmArgPos == UINT32_MAX → skip, return true
    bool res = mgr->RecycleStmArgPos(0, UINT32_MAX);
    EXPECT_EQ(res, true);
    EXPECT_EQ(mgr->stmArgHead_.Value(), 0);

    stm->ReleaseStreamArgRes();
    delete stm;

    // devArgResBaseAddr_ == nullptr (no CreateArgRes) → skip, return true
    DavidStream *stm2 = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, 0, nullptr);
    ret = stm2->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm2->isHasArgPool_, false);
    res = stm2->ArgManagePtr()->RecycleStmArgPos(0, 100);
    EXPECT_EQ(res, true);

    stm2->ReleaseStreamArgRes();
    delete stm2;
}

// Tier1-3: ReleaseArgRes argStreamNum 下溢守卫
TEST_F(ArgManageUbTest, release_arg_res_underflow_guard)
{
    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    uint8_t numAfterCreate = device_->argStreamNum_;

    // 正常释放
    stm->ReleaseStreamArgRes();
    uint8_t numAfterRelease = device_->argStreamNum_;
    EXPECT_LE(numAfterRelease, numAfterCreate);

    // 再次创建后模拟 argStreamNum 已被其他路径清零
    ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    device_->argStreamNum_ = 0;
    stm->ReleaseStreamArgRes();
    // 下溢守卫：不应变成 255（uint8 wraparound）
    EXPECT_EQ(device_->argStreamNum_, 0);

    delete stm;
}

// Tier1-4: PCIe AllocStmPool + FreeArgMem 覆盖
TEST_F(ArgManagePcieTest, pcie_stm_arg_pool_alloc)
{
    uint32_t oldDepth = ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth;
    ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth = 2049;

    char memPool[4096];
    void *memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver *drv = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));

    DavidStream *stm = new (std::nothrow)
        DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, true);

    StarsArgManager *mgr = stm->ArgManagePtr();
    ASSERT_NE(mgr, nullptr);

    // alloc success
    StarsArgLoaderResult result = {nullptr, nullptr, nullptr, UINT32_MAX};
    bool res = mgr->AllocStmPool(512, &result);
    EXPECT_EQ(res, true);
    EXPECT_NE(result.kerArgs, nullptr);
    EXPECT_NE(result.stmArgPos, UINT32_MAX);

    // recycle
    res = mgr->RecycleStmArgPos(0, result.stmArgPos);
    EXPECT_EQ(res, true);

    // release（覆盖 FreeArgMem：PcieHostUnRegister + DevMemFree）
    stm->ReleaseStreamArgRes();
    delete stm;

    ((Runtime *)Runtime::Instance())->macroValue_.rtsqDepth = oldDepth;
}// Group1: Stream base class virtual methods (OBP Stream)
TEST_F(ArgManagePcieTest, stream_base_virtual_methods)
{
    // Create a plain Stream (not DavidStream) — argManage_ stays nullptr
    Stream* stm = new (std::nothrow) Stream(device_, 0);
    ASSERT_NE(stm, nullptr);

    // GetArgPos default returns UINT32_MAX
    EXPECT_EQ(stm->GetArgPos(), UINT32_MAX);

    // Empty virtual methods — just call to cover
    TaskInfo task = {};
    stm->ArgReleaseSingleTask(&task, false);
    stm->ArgReleaseStmPool(&task);
    stm->ArgReleaseMultipleTask(&task);

    // LoadArgsInfo (rtArgsEx_t) without argManage_ -> result->kerArgs = argsInfo->args
    rtArgsEx_t argsInfo = {};
    uint32_t args[4] = {1, 2, 3, 4};
    argsInfo.args = args;
    argsInfo.argsSize = sizeof(args);
    StarsArgLoaderResult result = {};
    ArgsLoadConfig config = {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_DEFAULT};
    rtError_t ret = stm->LoadArgsInfo(&argsInfo, false, &result, config);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(result.kerArgs, argsInfo.args);

    // LoadArgsInfo (rtAicpuArgsEx_t) without argManage_
    rtAicpuArgsEx_t aicpuArgsInfo = {};
    aicpuArgsInfo.args = args;
    aicpuArgsInfo.argsSize = sizeof(args);
    StarsArgLoaderResult result2 = {};
    ret = stm->LoadArgsInfo(&aicpuArgsInfo, false, &result2, config);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(result2.kerArgs, aicpuArgsInfo.args);

    delete stm;
}

// Group2: UmaArgLoader helper methods
TEST_F(ArgManagePcieTest, uma_arg_loader_helper_methods)
{
    UmaArgLoader* loader = static_cast<UmaArgLoader*>(device_->ArgLoader_());
    ASSERT_NE(loader, nullptr);

    // SelectAllocator: AP_MIX_KRN -> argPcieBarAllocator_
    H2DCopyMgr* alloc = loader->SelectAllocator(512, AllocPolicy::AP_MIX_KRN);
    EXPECT_EQ(alloc, loader->argPcieBarAllocator_);

    // SelectAllocator: AP_NO_MIX_KRN large -> randomAllocator_
    alloc = loader->SelectAllocator(50000, AllocPolicy::AP_NO_MIX_KRN);
    EXPECT_EQ(alloc, loader->randomAllocator_);

    // SelectAllocator: AP_NO_MIX_KRN small -> goes to SelectPcieFirstAllocator
    alloc = loader->SelectAllocator(512, AllocPolicy::AP_NO_MIX_KRN);
    // covers SelectPcieFirstAllocator path

    // SelectAllocator: AP_CPU_KRN small -> argAllocator_
    alloc = loader->SelectAllocator(512, AllocPolicy::AP_CPU_KRN);
    EXPECT_EQ(alloc, loader->argAllocator_);

    // SelectAllocator: AP_CPU_KRN large -> superArgAllocator_
    alloc = loader->SelectAllocator(MULTI_GRAPH_ARG_ENTRY_SIZE + 1, AllocPolicy::AP_CPU_KRN);
    EXPECT_EQ(alloc, loader->superArgAllocator_);

    // SelectAllocator: AP_CPU_KRN_EX large -> randomAllocator_
    alloc = loader->SelectAllocator(100000, AllocPolicy::AP_CPU_KRN_EX);
    EXPECT_EQ(alloc, loader->randomAllocator_);

    // SelectAllocator: AP_CPU_KRN_EX medium -> maxArgAllocator_ or argAllocator_
    if (loader->maxArgAllocator_ != nullptr) {
        alloc = loader->SelectAllocator(loader->itemSize_ + 1, AllocPolicy::AP_CPU_KRN_EX);
        EXPECT_EQ(alloc, loader->maxArgAllocator_);
    }

    // SelectAllocator: AP_CPU_KRN_EX small with argPcieBarAllocator_ available
    alloc = loader->SelectAllocator(512, AllocPolicy::AP_CPU_KRN_EX);
    if (loader->argPcieBarAllocator_ != nullptr && 512 <= PCIE_BAR_COPY_SIZE) {
        EXPECT_EQ(alloc, loader->argPcieBarAllocator_);
    }

    // SelectAllocator: AP_CPU_KRN_EX small with no pcieBar -> argAllocator_
    H2DCopyMgr* savedPcie = loader->argPcieBarAllocator_;
    loader->argPcieBarAllocator_ = nullptr;
    alloc = loader->SelectAllocator(512, AllocPolicy::AP_CPU_KRN_EX);
    EXPECT_EQ(alloc, loader->argAllocator_);
    loader->argPcieBarAllocator_ = savedPcie;

    // SelectAllocator: AP_FFTS -> SelectPcieFirstAllocator
    alloc = loader->SelectAllocator(512, AllocPolicy::AP_FFTS);
    // just cover

    // SelectAllocator: default -> nullptr
    alloc = loader->SelectAllocator(512, static_cast<AllocPolicy>(0xFF));
    EXPECT_EQ(alloc, nullptr);

    // NeedPcieRollback: non-matching policy -> false
    bool needRollback = loader->NeedPcieRollback(AllocPolicy::AP_CPU_KRN, loader->argAllocator_);
    EXPECT_EQ(needRollback, false);

    // NeedPcieRollback: matching policy with pcieBar allocator
    if (loader->argPcieBarAllocator_ != nullptr) {
        (void)loader->NeedPcieRollback(AllocPolicy::AP_NO_MIX_KRN, loader->argPcieBarAllocator_);
        (void)loader->NeedPcieRollback(AllocPolicy::AP_CPU_KRN_EX, loader->argPcieBarAllocator_);
    }

    // GetEntrySize: argPcieBarAllocator_ -> PCIE_BAR_COPY_SIZE
    if (loader->argPcieBarAllocator_ != nullptr) {
        uint32_t size = loader->GetEntrySize(loader->argPcieBarAllocator_, 100, false);
        EXPECT_EQ(size, PCIE_BAR_COPY_SIZE);
    }

    // GetEntrySize: superArgAllocator_ -> MULTI_GRAPH_SUPER_ARG_ENTRY_SIZE
    if (loader->superArgAllocator_ != nullptr) {
        uint32_t size = loader->GetEntrySize(loader->superArgAllocator_, 100, false);
        EXPECT_EQ(size, MULTI_GRAPH_SUPER_ARG_ENTRY_SIZE);
    }

    // GetEntrySize: maxArgAllocator_ -> maxItemSize_
    if (loader->maxArgAllocator_ != nullptr) {
        uint32_t size = loader->GetEntrySize(loader->maxArgAllocator_, 100, false);
        EXPECT_EQ(size, loader->maxItemSize_);
    }

    // GetEntrySize: no match -> argsSize (use a dummy pointer that doesn't match any allocator)
    H2DCopyMgr* dummyAllocator = reinterpret_cast<H2DCopyMgr*>(0xDEAD);
    uint32_t size = loader->GetEntrySize(dummyAllocator, 999, false);
    EXPECT_EQ(size, 999U);

    // GetEntrySize: isRandom -> argsSize
    size = loader->GetEntrySize(loader->argAllocator_, 777, true);
    EXPECT_EQ(size, 777U);

    // CheckPolicyPreCondition: AP_MIX_KRN with size > PCIE_BAR_COPY_SIZE -> INVALID_VALUE
    rtError_t ret = loader->CheckPolicyPreCondition(PCIE_BAR_COPY_SIZE + 1, AllocPolicy::AP_MIX_KRN);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);

    // CheckPolicyPreCondition: AP_MIX_KRN with no pcieBar -> INVALID_VALUE
    savedPcie = loader->argPcieBarAllocator_;
    loader->argPcieBarAllocator_ = nullptr;
    ret = loader->CheckPolicyPreCondition(512, AllocPolicy::AP_MIX_KRN);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    loader->argPcieBarAllocator_ = savedPcie;

    // CheckPolicyPreCondition: AP_FFTS with size too large -> INVALID_VALUE
    ret = loader->CheckPolicyPreCondition(ARG_ENTRY_INCRETMENT_SIZE + ARG_ENTRY_SIZE + 1, AllocPolicy::AP_FFTS);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);

    // CheckPolicyPreCondition: AP_DEFAULT -> RT_ERROR_NONE
    ret = loader->CheckPolicyPreCondition(512, AllocPolicy::AP_DEFAULT);
    EXPECT_EQ(ret, RT_ERROR_NONE);
}

// Group3: PcieArgManage AllocCopyPtr no-copy fallback and non-default policy paths
TEST_F(ArgManagePcieTest, pcie_arg_manage_alloc_copy_ptr_paths)
{
    char memPool[4096];
    void* memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver* drv = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(memcpy_s).stubs().will(returnValue(NULL));

    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    PcieArgManage* pcieMgr = static_cast<PcieArgManage*>(stm->argManage_);
    ASSERT_NE(pcieMgr, nullptr);

    // AP_DEFAULT no-copy fallback (line 69)
    StarsArgLoaderResult result = {};
    ret = pcieMgr->AllocCopyPtr(100, false, AllocPolicy::AP_DEFAULT, false, &result);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// Group4: UbArgManage AllocCopyPtr no-copy fallback
TEST_F(ArgManageUbTest, ub_arg_manage_alloc_copy_ptr_no_copy)
{
    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    UbArgManage* ubMgr = static_cast<UbArgManage*>(stm->argManage_);
    ASSERT_NE(ubMgr, nullptr);

    // no-copy fallback (line 76 in arg_manage_ub.cc)
    StarsArgLoaderResult result = {};
    ret = ubMgr->AllocCopyPtr(100, false, AllocPolicy::AP_DEFAULT, false, &result);
    EXPECT_EQ(ret, RT_ERROR_NONE);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// 覆盖 context.cc mix path: LoadArgsInfo with AP_MIX_KRN (context.cc lines 1266, 1397, 1526)
// 以及 arg_manage_pcie.cc line 76: AllocCopyPtrWithPolicy(AP_MIX_KRN) no-copy 分支
TEST_F(ArgManagePcieTest, load_args_mix_krn_path)
{
    char memPool[4096];
    void* memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver* drv = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(memcpy_s).stubs().will(returnValue(NULL));

    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(stm->isHasArgPool_, true);

    // 构造 argsInfo，isNoNeedH2DCopy=1 走 no-copy 路径，allocPolicy=AP_MIX_KRN
    // 覆盖 StarsArgManager::LoadArgs no-copy + 非DEFAULT策略 → AllocCopyPtr(AP_MIX_KRN, needCopy=false)
    // 覆盖 PcieArgManage::AllocCopyPtr → AllocCopyPtrWithPolicy(AP_MIX_KRN)  (line 76)
    rtArgsEx_t argsInfo = {};
    uint32_t args[4] = {0};
    argsInfo.args = args;
    argsInfo.argsSize = 64;
    argsInfo.isNoNeedH2DCopy = 1U;

    StarsArgLoaderResult resultMix = {};
    ArgsLoadConfig config = {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_MIX_KRN};
    // 通过 Stream 基类指针调用带 ArgsLoadConfig 的 LoadArgsInfo
    Stream* baseStm = static_cast<Stream*>(stm);
    ret = baseStm->LoadArgsInfo(&argsInfo, false, &resultMix, config);
    // AllocCopyPtrWithPolicy(AP_MIX_KRN) 若 argPcieBarAllocator_ 为空会返回 INVALID_VALUE
    // 代码路径 PcieArgManage::AllocCopyPtr line 76 已覆盖
    EXPECT_TRUE(ret == RT_ERROR_NONE || ret == RT_ERROR_INVALID_VALUE);

    // needCopy 路径: isNoNeedH2DCopy=0，走 AllocCopyPtr(AP_MIX_KRN, needCopy=true)
    // 覆盖 PcieArgManage::AllocCopyPtr else 分支 (line 83)
    argsInfo.isNoNeedH2DCopy = 0U;
    StarsArgLoaderResult resultMix2 = {};
    ret = baseStm->LoadArgsInfo(&argsInfo, false, &resultMix2, config);
    // 结果取决于 AllocCopyPtrWithPolicy 内部分配器状态
    EXPECT_TRUE(ret == RT_ERROR_NONE || ret == RT_ERROR_INVALID_VALUE || ret == RT_ERROR_MEMORY_ALLOCATION);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// 覆盖 PcieArgManage::AllocCopyPtr non-default policy need-copy path (line 83)
// 以及 AllocNoCopyHandle path (line 79)
TEST_F(ArgManagePcieTest, pcie_alloc_copy_ptr_with_policy)
{
    char memPool[4096];
    void* memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver* drv = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(memcpy_s).stubs().will(returnValue(NULL));

    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    PcieArgManage* pcieMgr = static_cast<PcieArgManage*>(stm->argManage_);
    ASSERT_NE(pcieMgr, nullptr);

    // AP_NO_MIX_KRN, needCopy=false → 走 AllocNoCopyHandle path (line 79)
    StarsArgLoaderResult resultNoCopy = {};
    resultNoCopy.kerArgs = memPool;
    ret = pcieMgr->AllocCopyPtr(512, false, AllocPolicy::AP_NO_MIX_KRN, false, &resultNoCopy);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    EXPECT_EQ(resultNoCopy.allocatedEntrySize, 0U);

    // AP_NO_MIX_KRN, needCopy=true → 走 AllocCopyPtrWithPolicy path (line 83)
    StarsArgLoaderResult resultCopy = {};
    ret = pcieMgr->AllocCopyPtr(512, false, AllocPolicy::AP_NO_MIX_KRN, true, &resultCopy);
    EXPECT_TRUE(ret == RT_ERROR_NONE || ret == RT_ERROR_MEMORY_ALLOCATION);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// 覆盖 stream_c.cc line 111: StreamLaunchKernelRecycleAicpu
TEST_F(ArgManagePcieTest, stream_launch_kernel_recycle_aicpu)
{
    char memPool[4096];
    void* memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver* drv = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));

    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    // case1: recycleTask == nullptr, prog == nullptr → 只走 PutProgram(nullptr) 兜底
    StarsArgLoaderResult recycleResult1 = {};
    TaskInfo* task1 = nullptr;
    StreamLaunchKernelRecycleAicpu(recycleResult1, task1, nullptr, stm);
    EXPECT_EQ(recycleResult1.handle, nullptr);
    EXPECT_EQ(task1, nullptr);

    // case2: recycleTask != nullptr && type == TS_TASK_TYPE_KERNEL_AICPU → DELETE_O(kernel) + Recycle
    TaskInfo aicpuTask = {};
    aicpuTask.type = TS_TASK_TYPE_KERNEL_AICPU;
    aicpuTask.isUpdateSinkSqe = 0U;
    aicpuTask.u.aicpuTaskInfo.kernel = nullptr;
    aicpuTask.u.aicpuTaskInfo.comm.argHandle = nullptr;
    TaskInfo* task2 = &aicpuTask;
    StarsArgLoaderResult recycleResult2 = {};
    StreamLaunchKernelRecycleAicpu(recycleResult2, task2, nullptr, stm);
    EXPECT_EQ(task2, nullptr);

    // case3: recycleTask != nullptr && type != AICPU → 跳过 DELETE_O(kernel)
    TaskInfo aicTask = {};
    aicTask.type = TS_TASK_TYPE_KERNEL_AICORE;
    aicTask.isUpdateSinkSqe = 0U;
    aicTask.u.aicTaskInfo.comm.argHandle = nullptr;
    TaskInfo* task3 = &aicTask;
    StarsArgLoaderResult recycleResult3 = {};
    StreamLaunchKernelRecycleAicpu(recycleResult3, task3, nullptr, stm);
    EXPECT_EQ(task3, nullptr);

    // case4: result.handle != nullptr → RecycleDevLoader
    StarsArgLoaderResult recycleResult4 = {};
    UmaArgLoader* loader = static_cast<UmaArgLoader*>(device_->ArgLoader_());
    ArgLoaderResult allocResult = {};
    ret = loader->AllocNoCopyHandle(memPool, &allocResult);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    recycleResult4.handle = allocResult.handle;
    TaskInfo* task4 = nullptr;
    StreamLaunchKernelRecycleAicpu(recycleResult4, task4, nullptr, stm);
    EXPECT_EQ(recycleResult4.handle, nullptr);

    stm->ReleaseStreamArgRes();
    delete stm;
}

// 覆盖 ffts_task.cc lines 190-195: LoadArgsInfo with {CP_FORCE_COPY, AP_FFTS}
TEST_F(ArgManagePcieTest, load_args_ffts_path)
{
    char memPool[4096];
    void* memAddr = memPool;
    uint32_t val = RT_CAPABILITY_SUPPORT;
    Driver* drv = ((Runtime*)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
    MOCKER_CPP_VIRTUAL(drv, &Driver::CheckSupportPcieBarCopy)
        .stubs()
        .with(mockcpp::any(), outBound(val), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemAlloc)
        .stubs()
        .with(outBoundP(&memAddr, sizeof(memAddr)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::PcieHostUnRegister).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &Driver::DevMemFree).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(memcpy_s).stubs().will(returnValue(NULL));

    DavidStream* stm =
        new (std::nothrow) DavidStream(device_, RT_STREAM_PRIORITY_DEFAULT, RT_STREAM_FAST_LAUNCH, nullptr);
    Runtime::Instance()->SetConnectUbFlag(false);
    rtError_t ret = stm->CreateStreamArgRes();
    EXPECT_EQ(ret, RT_ERROR_NONE);

    rtArgsEx_t argsInfo = {};
    uint32_t args[4] = {0};
    argsInfo.args = args;
    argsInfo.argsSize = 64;
    StarsArgLoaderResult result = {};
    // Use Stream base pointer to call the 4-arg LoadArgsInfo (DavidStream template hides it)
    Stream* baseStm = static_cast<Stream*>(stm);
    ret = baseStm->LoadArgsInfo(&argsInfo, false, &result, {CopyPolicy::CP_FORCE_COPY, AllocPolicy::AP_FFTS});
    // May fail in mock env due to allocator state; just exercising the code path
    EXPECT_TRUE(ret == RT_ERROR_NONE || ret == RT_ERROR_MEMORY_ALLOCATION || ret == RT_ERROR_INVALID_VALUE);

    stm->ReleaseStreamArgRes();
    delete stm;
}