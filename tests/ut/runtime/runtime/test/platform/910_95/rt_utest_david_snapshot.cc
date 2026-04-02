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
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#include "config_define.hpp"
#define private public
#define protected public
#include "runtime.hpp"
#include "raw_device.hpp"
#include "thread_local_container.hpp"
#include "rts_snapshot.h"
#include "global_state_manager.hpp"
#include "api_decorator.hpp"
#include "device_snapshot.hpp"
#include "event_expanding.hpp"
#include "snapshot_process_helper.hpp"
#include "device_error_proc.hpp"
#include "stub_task.hpp"
#include "event_david.hpp"
#include "h2d_copy_mgr.hpp"
#include "stream_david.hpp"
#include "npu_driver.hpp"
#include "count_notify.hpp"
#undef private
#undef protected

using namespace testing;
using namespace cce::runtime;

static bool g_disableThread;
static rtChipType_t g_chipType;
extern int64_t g_device_driver_version_stub;

static drvError_t stubDavidGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_VERSION) {
            *value = PLATFORMCONFIG_DAVID_950PR_9599;
        } else if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_CORE_NUM) {
            *value = g_device_driver_version_stub;
        } else {
            *value = 0;
        }
    }
    return DRV_ERROR_NONE;
}

static drvError_t stubDavidGetDeviceInfoUbFlag(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_VERSION) {
            *value = PLATFORMCONFIG_DAVID_950PR_9599;
        } else if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_CORE_NUM) {
            *value = g_device_driver_version_stub;
        } else if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_HD_CONNECT_TYPE) {
            *value = 2;
        } else {
            *value = 0;
        }
    }
    return DRV_ERROR_NONE;
}

rtLogicCqReport_t g_cqReport1_snapshot;
static rtError_t Sub_LogicCqReportV2(NpuDriver *drv, const LogicCqWaitInfo &waitInfo, uint8_t *report,
                                      uint32_t reportCnt, uint32_t &realCnt)
{
    realCnt = 1;
    rtLogicCqReport_t *reportPtr = reinterpret_cast<rtLogicCqReport_t *>(report);
    g_cqReport1_snapshot.taskId = 1U;
    *reportPtr = g_cqReport1_snapshot;

    return RT_ERROR_NONE;
}

class DavidSnapshotTest : public testing::Test {

protected:
    static void SetUpTestCase()
    {
        std::cout << "DavidSnapshotTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "DavidSnapshotTest end" << std::endl;
    }

    virtual void SetUp()
    {
        MOCKER(halGetDeviceInfo).stubs().will(invoke(stubDavidGetDeviceInfo));
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        g_disableThread = rtInstance->GetDisableThread();
        g_chipType = rtInstance->GetChipType();
        rtInstance->SetDisableThread(true);
        rtInstance->SetChipType(CHIP_DAVID);
        GlobalContainer::SetRtChipType(CHIP_DAVID);
        rtSetDevice(0);
        (void)rtSetSocVersion("Ascend950PR_9599");
        dev_ = rtInstance->DeviceRetain(0, 0);
        dev_->SetPlatformType(PLATFORM_DAVID_950PR_9599);
        Driver *driver_ = ((Runtime *)Runtime::Instance())->driverFactory_.GetDriver(NPU_DRIVER);
        MOCKER_CPP_VIRTUAL((NpuDriver *)(driver_), &NpuDriver::GetRunMode)
            .stubs()
            .will(returnValue((uint32_t)RT_RUN_MODE_ONLINE));
        MOCKER_CPP_VIRTUAL((NpuDriver *)(driver_), &NpuDriver::LogicCqReportV2)
            .stubs()
            .will(invoke(Sub_LogicCqReportV2));

        deviceSnapshot_ = new (std::nothrow) DeviceSnapshot(dev_);
        ASSERT_NE(deviceSnapshot_, nullptr);

        eventPool_ = new (std::nothrow) EventExpandingPool(dev_);
        ASSERT_NE(eventPool_, nullptr);
    }

    virtual void TearDown()
    {
        DELETE_O(deviceSnapshot_);
        DELETE_O(eventPool_);
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->DeviceRelease(dev_);
        rtDeviceReset(0);
        rtInstance->SetDisableThread(g_disableThread);
        rtInstance->SetChipType(g_chipType);
        GlobalContainer::SetRtChipType(g_chipType);
        GlobalMockObject::verify();
    }

protected:
    Device* dev_{nullptr};
    DeviceSnapshot* deviceSnapshot_{nullptr};
    EventExpandingPool* eventPool_{nullptr};
};

TEST_F(DavidSnapshotTest, SnapShotProcessRestore_UbArgsPoolRestore)
{
    Runtime::Instance()->SetConnectUbFlag(true);

    MOCKER(halGetDeviceInfo).stubs().will(invoke(stubDavidGetDeviceInfoUbFlag));

    MOCKER(cce::runtime::SnapShotDeviceRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(cce::runtime::SnapShotResourceRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_, &Device::GetDeviceSnapShot).stubs().will(returnValue(deviceSnapshot_));
    MOCKER_CPP(&DeviceSnapshot::OpMemoryRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&DeviceSnapshot::ArgsPoolRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&DeviceSnapshot::ArgsPoolConvertAddr).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_, &Device::ArgLoader_).stubs().will(returnValue(nullptr));
    MOCKER_CPP(&ContextManage::ModelRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&ContextManage::AclGraphRestore).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&Runtime::RestoreModule).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = ContextManage::SnapShotProcessRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, RingBufferRestore_DeviceNull)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(nullptr);
    ASSERT_NE(errorProc, nullptr);

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_DEVICE_NULL);

    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_RingBufferAddrNull)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);

    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_WriteRuntimeCapabilityFailed)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);

    drv->DevMemFree(devMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_MemCopySyncFailed)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    drv->DevMemFree(devMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_ProcRingBufferTaskFailed)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(ProcRingBufferTaskDavid).stubs().will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    drv->DevMemFree(devMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_SetMemSharingFailed)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    void *fastDevMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    ret = drv->DevMemAlloc(&fastDevMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(fastDevMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;
    errorProc->fastRingBufferAddr_ = fastDevMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(ProcRingBufferTaskDavid).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NOT_SUPPORT));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    drv->DevMemFree(devMem, dev_->Id_());
    drv->DevMemFree(fastDevMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_Success)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(ProcRingBufferTaskDavid).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);

    drv->DevMemFree(devMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_SuccessWithFastRingBuffer)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    void *fastDevMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    ret = drv->DevMemAlloc(&fastDevMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(fastDevMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;
    errorProc->fastRingBufferAddr_ = fastDevMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(ProcRingBufferTaskDavid).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NONE));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);

    drv->DevMemFree(devMem, dev_->Id_());
    drv->DevMemFree(fastDevMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, RingBufferRestore_ProcRingBufferTask)
{
    DeviceErrorProc *errorProc = new DeviceErrorProc(dev_);
    ASSERT_NE(errorProc, nullptr);

    void *devMem = nullptr;
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);
    rtError_t ret = drv->DevMemAlloc(&devMem, 4096, RT_MEMORY_TS, dev_->Id_());
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(devMem, nullptr);

    errorProc->deviceRingBufferAddr_ = devMem;

    MOCKER_CPP(&DeviceErrorProc::WriteRuntimeCapability).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(drv, &NpuDriver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&DeviceErrorProc::ProcRingBufferTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_, &Device::IsSupportFeature).stubs().will(returnValue(false));

    rtError_t error = errorProc->RingBufferRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);

    drv->DevMemFree(devMem, dev_->Id_());
    delete errorProc;
}

TEST_F(DavidSnapshotTest, ResourceRestore_Support16kStack)
{
    RawDevice® rawDev = static_cast<RawDevice&>(*dev_);

    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::GetStarsVersion).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::TschStreamAllocDsaAddr).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::Alloc32kStackAddrForDcache).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::RegisterAndLaunchDcacheLockOp).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_, &Device::IsSupportFeature).stubs().will(returnValue(true));

    rtError_t error = rawDev.ResourceRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, ResourceRestore_NotSupport16kStack)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::GetStarsVersion).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::TschStreamAllocDsaAddr).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::AllocStackPhyBaseAddrForDcache).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(&rawDev, &RawDevice::RegisterAndLaunchDcacheLockOp).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_, &Device::IsSupportFeature).stubs().will(returnValue(false));

    rtError_t error = rawDev.ResourceRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, EventExpandingPoolRestore_NullPool)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    rtError_t error = rawDev.EventExpandingPoolRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, EventExpandingPoolRestore_ResetBufferFailed)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    MOCKER_CPP(eventPoolEventExpandingPool, &EventExpandingPool::ResetBufferForEvent).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t error = rawDev.EventExpandingPoolRestore();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}

TEST_F(DavidSnapshotTest, CntNotifiesReAllocId_Success)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    rtError_t error = rawDev.CntNotifiesReAllocId();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, AllocStackPhyBaseAddrForDcache_AllocAddrSuccess)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    MOCKER(AllocAddrForDcache).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = rawDev.AllocStackPhyBaseAddrForDcache();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, AllocStackPhyBaseAddrForDcache_DevMemAllocSuccess)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev_);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(AllocAddrForDcache).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));
    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::DevMemAlloc).stubs()
        .with(outBoundP(testAddr, sizeof(void*)), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_NONE));

    rtError_t error = rawDev.AllocStackPhyBaseAddrForDcache();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, AllocStackPhyBaseAddrForDcache_DevMemAllocFailed)
{
    RawDevice& rawDev = static_cast<RawDevice&>(*dev);

    MOCKER(AllocAddrForDcache).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));
    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::DevMemAlloc).stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = rawDev.AllocStackPhyBaseAddrForDcache();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);
}

TEST_F(DavidSnapshotTest, DavidEventReAllocId_EventWithoutWaitTask)
{
    DavidEvent* event = new (std::nothrow) DavidEvent(dev_, RT_EVENT_DDSYNC, nullptr);
    ASSERT_NE(event, nullptr);

    rtError_t error = event->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete event;
}

TEST_F(DavidSnapshotTest, DavidEventReAllocId_ReAllocSuccess)
{
    DavidEvent* event = new (std::nothrow) DavidEvent(dev_, RT_EVENT_DEFAULT, nullptr);
    ASSERT_NE(event, nullptr);

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::ReAllocResourceId).stubs()
        .will(returnValue(RT_ERROR_NONE));

    rtError_t error = event->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete event;
}

TEST_F(DavidSnapshotTest, DavidEventReAllocId_ReAllocFailed)
{
    DavidEvent* event = new (std::nothrow) DavidEvent(dev_, RT_EVENT_DEFAULT, nullptr);
    ASSERT_NE(event, nullptr);

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::ReAllocResourceId).stubs()
        .will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = event->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    delete event;
}

TEST_F(DavidSnapshotTest, H2DCopyMgrUbArgsPoolConvertAddr_EmptyPool)
{
    H2DCopyMgr *copyMgr = new (std::nothrow) H2DCopyMgr(dev_, COPY_POLICY_UB);
    ASSERT_NE(copyMgr, nullptr);

    rtError_t error = copyMgr->UbArgsPoolConvertAddr();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete copyMgr;
}

TEST_F(DavidSnapshotTest, H2DCopyMgrUbArgsPoolConvertAddr_Success)
{
    H2DCopyMgr *copyMgr = new (std::nothrow) H2DCopyMgr(dev_, COPY_POLICY_UB);
    ASSERT_NE(copyMgr, nullptr);

    copyMgr->cpyInfoUbMap_.cpyCount = 1;
    copyMgr->cpyInfoUbMap_.cpyItemSize = 1024;
    copyMgr->cpyInfoUbMap_.device = dev_;
    copyMgr->cpyInfoUbMap_.poolIndex = 1;

    CpyAddrUbMgr addrMgr;
    addrMgr.devBaseAddr = 0x1000;
    addrMgr.hostBaseAddr = 0x2000;
    addrMgr.poolIndex = 0;
    copyMgr->cpyInfoUbMap_.cpyUbMap[0x1000] = addrMgr;

    memTsegInfo *tsegInfo = new (std::nothrow) memTsegInfo();
    ASSERT_NE(tsegInfo, nullptr);
    copyMgr->cpyInfoUbMap_.memTsegInfoMap[0] = tsegInfo;

    MOCKER(GetMemTsegInfo).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = copyMgr->UbArgsPoolConvertAddr();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete tsegInfo;
    delete copyMgr;
}

TEST_F(DavidSnapshotTest, H2DCopyMgrUbArgsPoolConvertAddr_GetMemTsegInfoFailed)
{
    H2DCopyMgr *copyMgr = new (std::nothrow) H2DCopyMgr(dev_, COPY_POLICY_UB);
    ASSERT_NE(copyMgr, nullptr);

    copyMgr->cpyInfoUbMap_.cpyCount = 1;
    copyMgr->cpyInfoUbMap_.cpyItemSize = 1024;
    copyMgr->cpyInfoUbMap_.device = dev_;
    copyMgr->cpyInfoUbMap_.poolIndex = 1;

    CpyAddrUbMgr addrMgr;
    addrMgr.devBaseAddr = 0x1000;
    addrMgr.hostBaseAddr = 0x2000;
    addrMgr.poolIndex = 0;
    copyMgr->cpyInfoUbMap_.cpyUbMap[0x1000] = addrMgr;

    memTsegInfo *tsegInfo = new (std::nothrow) memTsegInfo();
    ASSERT_NE(tsegInfo, nullptr);
    copyMgr->cpyInfoUbMap_.memTsegInfoMap[0] = tsegInfo;

    MOCKER(GetMemTsegInfo).stubs().will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = copyMgr->UbArgsPoolConvertAddr();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    delete tsegInfo;
    delete copyMgr;
}

TEST_F(DavidSnapshotTest, H2DCopyMgrUbArgsPoolConvertAddr_TsegInfoNotFound)
{
    H2DCopyMgr *copyMgr = new (std::nothrow) H2DCopyMgr(dev_, COPY_POLICY_UB);
    ASSERT_NE(copyMgr, nullptr);

    copyMgr->cpyInfoUbMap_.cpyCount = 1;
    copyMgr->cpyInfoUbMap_.cpyItemSize = 1024;
    copyMgr->cpyInfoUbMap_.device = dev_;
    copyMgr->cpyInfoUbMap_.poolIndex = 1;

    CpyAddrUbMgr addrMgr;
    addrMgr.devBaseAddr = 0x1000;
    addrMgr.hostBaseAddr = 0x2000;
    addrMgr.poolIndex = 0;
    copyMgr->cpyInfoUbMap_.cpyUbMap[0x1000] = addrMgr;

    rtError_t error = copyMgr->UbArgsPoolConvertAddr();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete copyMgr;
}

TEST_F(DavidSnapshotTest, RuntimeRestoreModule_EmptyBackupList)
{
    Runtime *rt = Runtime::Instance();

    rtError_t error = rt->RestoreModule();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, RuntimeRestoreModule_MemCopySyncSuccess)
{
    Runtime *rt = Runtime::Instance();

    auto memInfo = std::make_unique<Runtime::ModuleMemInfo>();
    memInfo->devId = 0;
    memInfo->devAddr = reinterpret_cast<const void*>(0x1000);
    memInfo->hostAddr = new uint8_t[1024];
    memInfo->memSize = 1024;
    memInfo->readonly = false;
    rt->moduleBackupList_.push_back(std::move(memInfo));

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = rt->RestoreModule();
    EXPECT_EQ(error, RT_ERROR_NONE);

    rt->moduleBackupList_.clear();
}

TEST_F(DavidSnapshotTest, RuntimeRestoreModule_MemCopySyncFailed)
{
    Runtime *rt = Runtime::Instance();

    auto memInfo = std::make_unique<Runtime::ModuleMemInfo>();
    memInfo->devId = 0;
    memInfo->devAddr = reinterpret_cast<const void*>(0x1000);
    memInfo->hostAddr = new uint8_t[1024];
    memInfo->memSize = 1024;
    memInfo->readonly = false;
    rt->moduleBackupList_.push_back(std::move(memInfo));

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::MemCopySync).stubs().will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = rt->RestoreModule();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    rt->moduleBackupList_.clear();
}

TEST_F(DavidSnapshotTest, RuntimeRestoreModule_ReadonlySkip)
{
    Runtime *rt = Runtime::Instance();

    auto memInfo = std::make_unique<Runtime::ModuleMemInfo>();
    memInfo->devId = 0;
    memInfo->devAddr = reinterpret_cast<const void*>(0x1000);
    memInfo->hostAddr = new uint8_t[1024];
    memInfo->memSize = 1024;
    memInfo->readonly = true;
    rt->moduleBackupList_.push_back(std::move(memInfo));

    rtError_t error = rt->RestoreModule();
    EXPECT_EQ(error, RT_ERROR_NONE);

    rt->moduleBackupList_.clear();
}

TEST_F(DavidSnapshotTest, RuntimeRestoreModule_MemAdviseFailed)
{
    Runtime *rt = Runtime::Instance();

    auto memInfo = std::make_unique<Runtime::ModuleMemInfo>();
    memInfo->devId = 0;
    memInfo->devAddr = reinterpret_cast<const void*>(0x1000);
    memInfo->hostAddr = new uint8_t[1024];
    memInfo->memSize = 1024;
    memInfo->readonly = false;
    rt->moduleBackupList_.push_back(std::move(memInfo));

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::MemCopySync).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::MemAdvise).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t error = rt->RestoreModule();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);

    rt->moduleBackupList_.clear();
}

TEST_F(DavidSnapshotTest, DavidStreamRestore_Success)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    rtError_t error = stream->Restore();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamIsNeedUpdateTask_MemcpyTask)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_MEMCPY;

    bool result = stream->IsNeedUpdateTask(&taskInfo);
    EXPECT_EQ(result, true);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamIsNeedUpdateTask_OtherTask)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_KERNEL;

    bool result = stream->IsNeedUpdateTask(&taskInfo);
    EXPECT_EQ(result, false);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamUpdateSnapShotSqe_NullTaskResMang)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    rtError_t error = stream->UpdateSnapShotSqe();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamUpdateTaskAndSqe_NonMemcpyTask)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_KERNEL;

    MOCKER(UpdateDavidKernelTaskSubmit).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = stream->UpdateTaskAndSqe(&taskInfo, dev_->PrimaryStream_());
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamUpdateTaskAndSqe_MemcpyTaskSuccess)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_MEMCPY;
    taskInfo.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_DEFAULT;
    taskInfo.u.memcpyAsyncTaskInfo.src = reinterpret_cast<void*>(0x1000);
    taskInfo.u.memcpyAsyncTaskInfo.desPtr = reinterpret_cast<void*>(0x2000);
    taskInfo.u.memcpyAsyncTaskInfo.size = 1024;

    MOCKER(UpdateDavidKernelTaskSubmit).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = stream->UpdateTaskAndSqe(&taskInfo, dev_->PrimaryStream_());
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamUpdateTaskAndSqe_MemcpyTaskConvertFailed)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_MEMCPY;
    taskInfo.u.memcpyAsyncTaskInfo.copyType = RT_MEMCPY_PCIE_TO_DEVICE;
    taskInfo.u.memcpyAsyncTaskInfo.src = reinterpret_cast<void*>(0x1000);
    taskInfo.u.memcpyAsyncTaskInfo.desPtr = reinterpret_cast<void*>(0x2000);
    taskInfo.u.memcpyAsyncTaskInfo.size = 1024;

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::MemConvertAddr).stubs()
        .will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = stream->UpdateTaskAndSqe(&taskInfo, dev_->PrimaryStream_());
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    delete stream;
}

TEST_F(DavidSnapshotTest, DavidStreamUpdateTaskAndSqe_UpdateKernelFailed)
{
    DavidStream* stream = new (std::nothrow) DavidStream(dev_, 0, 0);
    ASSERT_NE(stream, nullptr);

    TaskInfo taskInfo;
    taskInfo.type = TS_TASK_TYPE_KERNEL;

    MOCKER(UpdateDavidKernelTaskSubmit).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t error = stream->UpdateTaskAndSqe(&taskInfo, dev_->PrimaryStream_());
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);

    delete stream;
}

TEST_F(DavidSnapshotTest, NpuDriverAllocFastRingBufferAndDispatch_Success)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(halMemAlloc).stubs()
        .with(outBoundP(testAddr, sizeof(void*)), mockcpp::any(), mockcpp::any())
        .will(returnValue(DRV_ERROR_NONE));
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NONE));

    void *ptr = nullptr;
    rtError_t error = drv->AllocFastRingBufferAndDispatch(&ptr, 4096, 0, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, NpuDriverAllocFastRingBufferAndDispatch_MemAllocFailed)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    MOCKER(halMemAlloc).stubs()
        .with(mockcpp::any(), mockcpp::any(), mockcpp::any())
        .will(returnValue(DRV_ERROR_NOT_SUPPORT));

    void *ptr = nullptr;
    rtError_t error = drv->AllocFastRingBufferAndDispatch(&ptr, 4096, 0, 0);
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);
}

TEST_F(DavidSnapshotTest, NpuDriverAllocFastRingBufferAndDispatch_SetMemSharingFailed)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(halMemAlloc).stubs()
        .with(outBoundP(testAddr, sizeof(void*)), mockcpp::any(), mockcpp::any())
        .will(returnValue(DRV_ERROR_NONE));
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NOT_SUPPORT));
    MOCKER(halMemFree).stubs().will(returnValue(DRV_ERROR_NONE));

    void *ptr = nullptr;
    rtError_t error = drv->AllocFastRingBufferAndDispatch(&ptr, 4096, 0, 0);
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);
}

TEST_F(DavidSnapshotTest, NpuDriverSetMemSharing_Success)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NONE));

    rtError_t error = drv->SetMemSharing(testAddr, 4096, 0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, NpuDriverSetMemSharing_Failed)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NOT_SUPPORT));

    rtError_t error = drv->SetMemSharing(testAddr, 4096, 0);
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);
}

TEST_F(DavidSnapshotTest, NpuDriverSetMemSharing_NotSupport)
{
    NpuDriver *drv = dynamic_cast<NpuDriver *>(dev_->Driver_());
    ASSERT_NE(drv, nullptr);

    void *testAddr = reinterpret_cast<void*>(0x1000);
    MOCKER(halSetMemSharing).stubs().will(returnValue(DRV_ERROR_NOT_SUPPORT));

    rtError_t error = drv->SetMemSharing(testAddr, 4096, 0);
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);
}

TEST_F(DavidSnapshotTest, CountNotifyReAllocId_Success)
{
    CountNotify *cntNotify = new (std::nothrow) CountNotify(0, 0);
    ASSERT_NE(cntNotify, nullptr);

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::ReAllocResourceId).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = cntNotify->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_NONE);

    delete cntNotify;
}

TEST_F(DavidSnapshotTest, CountNotifyReAllocId_ContextNull)
{
    Runtime *rt = Runtime::Instance();
    rt->SetCurrentContext(nullptr);

    CountNotify *cntNotify = new (std::nothrow) CountNotify(0, 0);
    ASSERT_NE(cntNotify, nullptr);

    rtError_t error = cntNotify->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_CONTEXT_NULL);

    delete cntNotify;
    rt->SetCurrentContext(dev_);
}

TEST_F(DavidSnapshotTest, CountNotifyReAllocId_ReAllocFailed)
{
    CountNotify *cntNotify = new (std::nothrow) CountNotify(0, 0);
    ASSERT_NE(cntNotify, nullptr);

    MOCKER_CPP_VIRTUAL(dev_->Driver_(), &Driver::ReAllocResourceId).stubs().will(returnValue(RT_ERROR_DRV_NOT_SUPPORT));

    rtError_t error = cntNotify->ReAllocId();
    EXPECT_EQ(error, RT_ERROR_DRV_NOT_SUPPORT);

    delete cntNotify;
}

TEST_F(DavidSnapshotTest, DeviceSnapshotUbArgsPoolRestore_NotConnectUb)
{
    Runtime *rt = Runtime::Instance();
    rt->SetConnectUbFlag(false);

    rtError_t error = deviceSnapshot_->UbArgsPoolRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);

    rt->SetConnectUbFlag(true);
}

TEST_F(DavidSnapshotTest, DeviceSnapshotUbArgsPoolRestore_Success)
{
    Runtime *rt = Runtime::Instance();
    rt->SetConnectUbFlag(true);

    MOCKER_CPP(&DeviceSnapshot::ArgsPoolConvertAddr).stubs().will(returnValue(RT_ERROR_NONE));

    rtError_t error = deviceSnapshot_->UbArgsPoolRestore();
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(DavidSnapshotTest, DeviceSnapshotUbArgsPoolRestore_ConvertAddrFailed)
{
    Runtime *rt = Runtime::Instance();
    rt->SetConnectUbFlag(true);

    MOCKER_CPP(&DeviceSnapshot::ArgsPoolConvertAddr).stubs().will(returnValue(RT_ERROR_INVALID_VALUE));

    rtError_t error = deviceSnapshot_->UbArgsPoolRestore();
    EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
}
