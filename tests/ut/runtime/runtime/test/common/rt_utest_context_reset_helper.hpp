/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_
#define TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_

#include <cstring>

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "runtime/rt.h"
#include "context.hpp"
#include "device.hpp"
#include "raw_device.hpp"
#include "runtime.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
namespace ut {

inline void ClearCurrentDefaultStreamPending();

inline void ResetPrimaryDevice()
{
    rtError_t error = rtSetDevice(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    ClearCurrentDefaultStreamPending();
    error = rtDeviceResetForce(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

inline bool IsCurrentContextReadyForReset()
{
    Context * const curCtx = Runtime::Instance()->CurrentContext();
    return (curCtx != nullptr) && (curCtx->GetState() == ContextState::ACTIVE) &&
        (curCtx->Device_() != nullptr) && (curCtx->DefaultStream_() != nullptr);
}

inline void ClearCurrentDefaultStreamPending()
{
    Context * const curCtx = Runtime::Instance()->CurrentContext();
    if (!IsCurrentContextReadyForReset()) {
        return;
    }

    curCtx->DefaultStream_()->pendingNum_.Set(0U);
}

inline bool IsPrimaryDeviceActive()
{
    uint32_t flag = 0U;
    int32_t state = 0;
    const rtError_t error = rtsGetPrimaryCtxState(0, &flag, &state);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
    return (error == ACL_RT_SUCCESS) && (state != 0);
}

inline void ForceResetPrimaryDeviceIfActive()
{
    if (!IsPrimaryDeviceActive()) {
        return;
    }

    ClearCurrentDefaultStreamPending();
    rtError_t error = rtDeviceResetForce(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);
}

inline void ResetPrimaryDeviceIfActive()
{
    ForceResetPrimaryDeviceIfActive();
}

inline void ResetPrimaryDeviceIfActiveWithDeviceDown()
{
    // The fc0a59a4 refactor introduced Device::PrepareStop() in
    // PrimaryContextRelease's teardown path. PrepareStop calls
    // DeviceErrorProc::SendTaskToStopUseRingBuffer, which submits a task on
    // the ctrl stream and then synchronously waits via Stream::Synchronize().
    // In UT mock environment that synchronize never completes, so fixture
    // cleanup hangs (and gets aborted by jenkins after several minutes).
    //
    // PrepareStop has a single fast-path skip: if device running state is not
    // DEV_RUNNING_NORMAL, it returns immediately without submitting the
    // ringbuffer stop task. We exploit that here so that fixture cleanup can
    // make progress without taking a runtime production-path detour.
    //
    // After force reset completes, restore device running state to NORMAL so
    // the next case's SetUp(rtSetDevice) can reuse the same device object
    // without subsequent paths (e.g. ModelWaitForTask, stream submit) seeing
    // a stale DEV_RUNNING_DOWN. The primary context object is preserved across
    // reset (refactor design), but the underlying RawDevice instance is also
    // reused because device_ ref count is not zero after reset.
    //
    // Important: do NOT gate on the current TLS context being non-null. A
    // previous case may have destroyed an explicit context, which detaches
    // the TLS binding while leaving the primary refObj count > 0. Force
    // reset still needs to happen so that ref accounting does not bleed
    // across cases. If TLS is empty we do an rtSetDevice(0) here purely to
    // give the device pointer a stable handle to flip to DEV_RUNNING_DOWN
    // and back; the subsequent rtDeviceResetForce drains the entire refObj.
    //
    // This is a UT-only setup; tests that explicitly verify DEV_RUNNING_NORMAL
    // teardown behavior should opt out of this helper.
    if (!IsPrimaryDeviceActive()) {
        return;
    }

    if (Runtime::Instance()->CurrentContext() == nullptr) {
        rtError_t setDeviceError = rtSetDevice(0);
        EXPECT_EQ(setDeviceError, ACL_RT_SUCCESS);
    }

    ClearCurrentDefaultStreamPending();

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    RawDevice * rawDevice = nullptr;
    if (curCtx != nullptr) {
        rawDevice = dynamic_cast<RawDevice *>(curCtx->Device_());
    }
    if ((rawDevice != nullptr) && (rawDevice->Engine_() != nullptr)) {
        rawDevice->Engine_()->SetDevRunningState(DEV_RUNNING_DOWN, true);
    }

    rtError_t error = rtDeviceResetForce(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    if ((rawDevice != nullptr) && (rawDevice->Engine_() != nullptr)) {
        rawDevice->Engine_()->SetDevRunningState(DEV_RUNNING_NORMAL, true);
    }
}

inline bool IsRuntimeNeededForApiContextCase()
{
    const testing::TestInfo * const testInfo = testing::UnitTest::GetInstance()->current_test_info();
    return (testInfo == nullptr) || (std::strcmp(testInfo->name(), "TestRtsCtxDestroy") != 0);
}

inline void SetUpApiContextTest()
{
    if (!IsRuntimeNeededForApiContextCase()) {
        return;
    }
    (void)rtSetDevice(0);
}

inline void TearDownApiContextTest()
{
    if (!IsRuntimeNeededForApiContextCase()) {
        GlobalMockObject::verify();
        return;
    }
    GlobalMockObject::verify();
    ResetPrimaryDeviceIfActiveWithDeviceDown();
    GlobalMockObject::verify();
}

class ApiContextTestBase : public testing::Test {
protected:
    void SetUp() override
    {
        SetUpApiContextTest();
    }

    void TearDown() override
    {
        TearDownApiContextTest();
    }
};

} // namespace ut
} // namespace runtime
} // namespace cce

#endif // TESTS_UT_RUNTIME_RUNTIME_TEST_COMMON_RT_UTEST_CONTEXT_RESET_HELPER_HPP_
