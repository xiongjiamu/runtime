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
    // RawDevice::Stop() 在 DEV_RUNNING_NORMAL 时会调
    // DeviceErrorProc::SendTaskToStopUseRingBuffer，向 ctrl stream 提交任务并
    // 同步等待。UT mock 环境下该同步永远不会完成，会导致 fixture cleanup 挂死。
    //
    // Stop() 对 device running state 有快捷分支：非 DEV_RUNNING_NORMAL 直接跳过
    // ringbuffer stop task。此处在 reset 前临时把 device 翻成 DOWN 让 cleanup 推进，
    // reset 完成后再翻回 NORMAL，便于下个用例复用同一 device 对象（多数 UT 场景下
    // device ref 未归零，DELETE_O(dev) 不会真销毁，对象会被复用）。
    //
    // 注意：不要以 TLS context 是否非空作为前置条件。前一个用例可能销毁了
    // explicit context、解绑了 TLS，但 primary refObj 仍 > 0，此时仍需要 force
    // reset 排空 ref，否则计数会跨用例泄漏。TLS 为空时先 rtSetDevice(0) 拿到
    // 稳定的 device 句柄翻转 running state，随后由 rtDeviceResetForce 排空 refObj。
    //
    // 注意：rtDeviceResetForce 触发 Runtime::DeviceRelease，device ref 归零时会
    // DELETE_O(dev) 真销毁 RawDevice 对象，因此 reset 之后不得再访问缓存的
    // rawDevice 指针；必须通过 Runtime::GetDevice 重新查询当前 refObj 指向的
    // device，若已销毁则返回 nullptr，跳过翻回 NORMAL。
    //
    // 仅 UT 使用；显式验证 DEV_RUNNING_NORMAL 销毁路径的用例应跳过该 helper。
    if (!IsPrimaryDeviceActive()) {
        return;
    }

    if (Runtime::Instance()->CurrentContext() == nullptr) {
        rtError_t setDeviceError = rtSetDevice(0);
        EXPECT_EQ(setDeviceError, ACL_RT_SUCCESS);
    }

    ClearCurrentDefaultStreamPending();

    Context * const curCtx = Runtime::Instance()->CurrentContext();
    if (curCtx != nullptr) {
        RawDevice * const rawDevice = dynamic_cast<RawDevice *>(curCtx->Device_());
        if ((rawDevice != nullptr) && (rawDevice->Engine_() != nullptr)) {
            rawDevice->Engine_()->SetDevRunningState(DEV_RUNNING_DOWN, true);
        }
    }

    rtError_t error = rtDeviceResetForce(0);
    EXPECT_EQ(error, ACL_RT_SUCCESS);

    // 重新通过 GetDevice 查询 device 指针，避免使用 reset 前缓存的悬挂指针。
    // GetDevice 不增 ref，纯查询；若 refObj 仍持有 device（多数 UT 场景），把它
    // 翻回 NORMAL 供下个用例复用；若已 DELETE_O 销毁，返回 nullptr 直接跳过。
    Device * const dev = Runtime::Instance()->GetDevice(0U, 0U, false);
    RawDevice * const rawDeviceAfter = dynamic_cast<RawDevice *>(dev);
    if ((rawDeviceAfter != nullptr) && (rawDeviceAfter->Engine_() != nullptr)) {
        rawDeviceAfter->Engine_()->SetDevRunningState(DEV_RUNNING_NORMAL, true);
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
