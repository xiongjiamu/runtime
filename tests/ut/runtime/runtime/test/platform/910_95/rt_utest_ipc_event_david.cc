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
#include "runtime/rt.h"
#include "runtime/event.h"
#define private public
#define protected public
#include "event.hpp"
#include "stars_engine.hpp"
#include "raw_device.hpp"
#include "engine.hpp"
#include "scheduler.hpp"
#include "task_info.hpp"
#include "runtime.hpp"
#include "context.hpp"
#include "npu_driver.hpp"
#include "ipc_event.hpp"
#undef protected
#undef private
#include "stream_sqcq_manage.hpp"
#include "thread_local_container.hpp"
#include "api_impl.hpp"
#include "memory_task.h"
#include "common/internal_error_define.hpp"

using namespace testing;
using namespace cce::runtime;

static TaskInfo g_mockTask;
static bool g_allocTaskSuccess = true;
static rtError_t g_allocTaskError = RT_ERROR_NONE;
static rtError_t g_davidSendTaskRet = RT_ERROR_NONE;
static rtError_t g_submitPostProcRet = RT_ERROR_NONE;
static rtError_t g_checkTaskCanSendRet = RT_ERROR_NONE;
static rtError_t g_getIpcRecordIndexRet = RT_ERROR_NONE;
static rtError_t g_memWriteValueInitRet = RT_ERROR_NONE;
static rtError_t g_memWaitValueInitRet = RT_ERROR_NONE;
static uint16_t g_mockCurIndex = 0;

rtError_t AllocTaskInfoMock(TaskInfo** tsk, Stream* stm, uint32_t& pos) {
    if (g_allocTaskSuccess) {
        *tsk = &g_mockTask;
        return RT_ERROR_NONE;
    }
    return g_allocTaskError;
}

void ResetIpcEventStarsV2Mocks() {
    g_allocTaskSuccess = true;
    g_allocTaskError = RT_ERROR_NONE;
    g_davidSendTaskRet = RT_ERROR_NONE;
    g_submitPostProcRet = RT_ERROR_NONE;
    g_checkTaskCanSendRet = RT_ERROR_NONE;
    g_getIpcRecordIndexRet = RT_ERROR_NONE;
    g_memWriteValueInitRet = RT_ERROR_NONE;
    g_memWaitValueInitRet = RT_ERROR_NONE;
    g_mockCurIndex = 0;
}

drvError_t halMemExportToShareableHandleStub(drv_mem_handle_t *handle, drv_mem_handle_type handle_type,
    uint64_t flags, uint64_t *shareable_handle) {
    *shareable_handle = 1;
    return DRV_ERROR_NONE;
}

drvError_t halMemAddressReserveStub(void **ptr, size_t size, size_t alignment, void *addr, uint64_t flag) {
    static IpcHandleVa dummyVa = {0, nullptr, {0}, 0};
    *ptr = &dummyVa;
    return DRV_ERROR_NONE;
}

drvError_t halMemCreateStub(drv_mem_handle_t **handle, size_t size, const struct drv_mem_prop *prop, uint64_t flag) {
    static drv_mem_handle_t dummyHandle;
    *handle = &dummyHandle;
    return DRV_ERROR_NONE;
}

void IpcVaLockStub() {}
void IpcVaUnLockStub() {}
void IpcVaLockInitStub() {}

class IpcEventStarsV2Test : public testing::Test {
public:
    Device *device_ = nullptr;
protected:
    static void SetUpTestCase() {}

    static void TearDownTestCase() {}

    virtual void SetUp() {
        (void)rtSetSocVersion("Ascend950PR_9599");
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        ((Runtime *)Runtime::Instance())->SetDisableThread(true);
        (void)rtSetDevice(0);
        device_ = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
    }

    virtual void TearDown() {
        RawDevice *rd = (RawDevice *)device_;
        while (rd->IsNeedFreeEventId()) { rd->PopNextPoolFreeEventId(); }
        rtDeviceReset(0);
        ((Runtime *)Runtime::Instance())->SetDisableThread(false);
        (void)rtSetSocVersion("");
        GlobalMockObject::verify();
    }
};

// ==================== IpcEventRecordStarsV2 测试 ====================

TEST_F(IpcEventStarsV2Test, RecordStarsV2_NullStream) {
    rtEvent_t event;
    rtError_t error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_STREAM_NULL);

    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_CheckTaskCanSendFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_checkTaskCanSendRet = RT_ERROR_STREAM_CONTEXT;
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(g_checkTaskCanSendRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_STREAM_CONTEXT);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_AllocTaskInfoFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_allocTaskSuccess = false;
    g_allocTaskError = RT_ERROR_NO_MEMORY;
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoMock));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_NO_MEMORY);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_GetIpcRecordIndexFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_getIpcRecordIndexRet = RT_ERROR_CONTEXT_ABORT;
    MOCKER_CPP(&IpcEvent::GetIpcRecordIndex).stubs().will(returnValue(g_getIpcRecordIndexRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_CONTEXT_ABORT);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_MemWriteValueInitFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_memWriteValueInitRet = RT_ERROR_TASK_INIT_FAIL;
    MOCKER(MemWriteValueTaskInit).stubs().will(returnValue(g_memWriteValueInitRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_INIT_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_DavidSendTaskFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_davidSendTaskRet = RT_ERROR_TASK_SUBMIT_FAIL;
    MOCKER(DavidSendTask).stubs().will(returnValue(g_davidSendTaskRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_SUBMIT_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_SubmitPostProcFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_submitPostProcRet = RT_ERROR_TASK_RECYCLE_FAIL;
    MOCKER(SubmitTaskPostProc).stubs().will(returnValue(g_submitPostProcRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_RECYCLE_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, RecordStarsV2_Success) {
    ResetIpcEventStarsV2Mocks();
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoMock));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(SubmitTaskPostProc).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&IpcEvent::GetIpcRecordIndex).stubs().will(invoke([](IpcEvent* self, uint16_t* curIndex) {
        *curIndex = g_mockCurIndex;
        return RT_ERROR_NONE;
    }));
    MOCKER(MemWriteValueTaskInit).stubs().will(returnValue(RT_ERROR_NONE));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventRecordStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

// ==================== IpcEventWaitStarsV2 测试 ====================

TEST_F(IpcEventStarsV2Test, WaitStarsV2_NullStream) {
    rtEvent_t event;
    rtError_t error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventWaitStarsV2(nullptr);
    EXPECT_EQ(error, ACL_ERROR_RT_STREAM_NULL);

    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_CheckTaskCanSendFail) {
    ResetIpcEventStarsV2Mocks();
    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    g_checkTaskCanSendRet = RT_ERROR_STREAM_CONTEXT;
    MOCKER(CheckTaskCanSend).stubs().will(returnValue(g_checkTaskCanSendRet));

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_STREAM_CONTEXT);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_EarlyReturn) {
    ResetIpcEventStarsV2Mocks();
 
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 0;

    MOCKER_CPP(&IpcEvent::IpcVaLock).stubs().will(invoke(IpcVaLockStub));
    MOCKER_CPP(&IpcEvent::IpcVaUnLock).stubs().will(invoke(IpcVaUnLockStub));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_AllocTaskInfoFail) {
    ResetIpcEventStarsV2Mocks();
    
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 1;  

    g_allocTaskSuccess = false;
    g_allocTaskError = RT_ERROR_NO_MEMORY;
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoMock));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_NO_MEMORY);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_MemWaitValueInitFail) {
    ResetIpcEventStarsV2Mocks();
   
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 1;

    g_memWaitValueInitRet = RT_ERROR_TASK_INIT_FAIL;
    MOCKER(MemWaitValueTaskInit).stubs().will(returnValue(g_memWaitValueInitRet));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_INIT_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_DavidSendTaskFail) {
    ResetIpcEventStarsV2Mocks();

    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 1;

    g_davidSendTaskRet = RT_ERROR_TASK_SUBMIT_FAIL;
    MOCKER(DavidSendTask).stubs().will(returnValue(g_davidSendTaskRet));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_SUBMIT_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_SubmitPostProcFail) {
    ResetIpcEventStarsV2Mocks();
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 1;

    g_submitPostProcRet = RT_ERROR_TASK_RECYCLE_FAIL;
    MOCKER(SubmitTaskPostProc).stubs().will(returnValue(g_submitPostProcRet));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, RT_ERROR_TASK_RECYCLE_FAIL);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}

TEST_F(IpcEventStarsV2Test, WaitStarsV2_Success) {
    ResetIpcEventStarsV2Mocks();
    MOCKER(halMemExportToShareableHandle).stubs().will(invoke(halMemExportToShareableHandleStub));
    MOCKER(halMemAddressReserve).stubs().will(invoke(halMemAddressReserveStub));
    MOCKER(halMemCreate).stubs().will(invoke(halMemCreateStub));
    MOCKER_CPP(&IpcEvent::IpcVaLockInit).stubs().will(invoke(IpcVaLockInitStub));

    rtEvent_t event;
    rtStream_t stream;
    rtError_t error = rtStreamCreate(&stream, 0);
    ASSERT_EQ(error, ACL_RT_SUCCESS);
    error = rtEventCreateExWithFlag(&event, RT_EVENT_IPC);
    ASSERT_EQ(error, ACL_RT_SUCCESS);

    IpcEvent* ipcEvent = reinterpret_cast<IpcEvent*>(event);
    IpcHandleVa* handleVa = ipcEvent->ipcHandleVa_;
    handleVa->currentIndex = 0;
    handleVa->deviceMemRef[0] = 1;

    MOCKER(CheckTaskCanSend).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(AllocTaskInfo).stubs().will(invoke(AllocTaskInfoMock));
    MOCKER(DavidSendTask).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(SubmitTaskPostProc).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER(MemWaitValueTaskInit).stubs().will(returnValue(RT_ERROR_NONE));
    MOCKER_CPP(&IpcEvent::IpcVaLock).stubs().will(invoke(IpcVaLockStub));
    MOCKER_CPP(&IpcEvent::IpcVaUnLock).stubs().will(invoke(IpcVaUnLockStub));

    error = ipcEvent->IpcEventWaitStarsV2(reinterpret_cast<Stream*>(stream));
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    rtStreamDestroy(stream);
    rtEventDestroy(event);
}