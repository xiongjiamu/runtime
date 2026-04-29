/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * ErrMsg UT 验证测试 - barrier/cond/dvpp/label launch 模块
 * 
 * 目的：验证 barrier、cond、dvpp、label launch 模块的 ErrMsg 整改效果
 * 方法：调用修改点使用的宏，触发错误条件，验证 ErrMsg 输出
 */

#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <iostream>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "errcode_manage.hpp"
#include "error_codes/rt_error_codes.h"

using namespace cce::runtime;

class BarrierLaunchErrMsgTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::string json_base_path = "/mnt/workspace/gitCode/cann-fork/runtime/src/dfx/";
        int32_t ret = ErrorManager::GetInstance().Init(json_base_path);
        std::cout << "[SetUp] ErrorManager Init ret=" << ret << std::endl;
        
        uint64_t work_stream_id = 0;
        ErrorManager::GetInstance().ClearErrorMsgContainer(work_stream_id);
    }
    
    void TearDown() override {
        uint64_t work_stream_id = 0;
        ErrorManager::GetInstance().ClearErrorMsgContainer(work_stream_id);
    }
    
    std::string GetAndPrintErrMsg() {
        std::string err_msg = ErrorManager::GetInstance().GetErrorMessage();
        std::cout << "\n========== ErrMsg Output ==========\n" << err_msg << "\n===================================\n" << std::endl;
        return err_msg;
    }
};

// ============================================================================
// cmo_barrier_common.cc 测试用例 (2个)
// ============================================================================

// ============================================================================
// Test 1: BarrierTaskLaunch 函数 - line 38
// 原代码：ERROR_GOTO(error, ERROR_RECYCLE, "Barrier task init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
//                  streamId, rtBarrierTask->id, error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Failed to init barrier task, stream_id=%d, task_id=%hu, retCode=%#x.",
//              streamId, rtBarrierTask->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, BarrierTaskLaunch_InitFailed) {
    std::cout << "\n[Test 1] BarrierTaskLaunch - Barrier Task Init Failed" << std::endl;
    std::cout << "Source: cmo_barrier_common.cc:38\nFunction: BarrierTaskLaunch\n"
              << "Trigger: BarrierTaskInit returns error" << std::endl;
    
    int32_t stream_id = 100;
    uint16_t task_id = 1;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Failed to init barrier task, stream_id=%d, task_id=%hu, retCode=%#x.",
            stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to init barrier task") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: BarrierTaskLaunch 函数 - line 43
// 原代码：ERROR_GOTO(error, ERROR_RECYCLE, "Barrier task submit failed, retCode=%#x", error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Failed to submit barrier task, stream_id=%d, task_id=%hu, retCode=%#x",
//              streamId, rtBarrierTask->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, BarrierTaskLaunch_SubmitFailed) {
    std::cout << "\n[Test 2] BarrierTaskLaunch - Barrier Task Submit Failed" << std::endl;
    std::cout << "Source: cmo_barrier_common.cc:43\nFunction: BarrierTaskLaunch\n"
              << "Trigger: SubmitTask returns error" << std::endl;
    
    int32_t stream_id = 200;
    uint16_t task_id = 2;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Failed to submit barrier task, stream_id=%d, task_id=%hu, retCode=%#x",
            stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to submit barrier task") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// cmo_barrier_stars.cc 测试用例 (2个)
// ============================================================================

// ============================================================================
// Test 3: CmoTaskLaunch 函数 - line 38
// 原代码：ERROR_GOTO(error, ERROR_RECYCLE,
//                  "CMO task init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
//                  streamId, rtCmoTask->id, error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Init CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
//              streamId, rtCmoTask->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CmoTaskLaunch_InitFailed) {
    std::cout << "\n[Test 3] CmoTaskLaunch - CMO Task Init Failed" << std::endl;
    std::cout << "Source: cmo_barrier_stars.cc:38\nFunction: CmoTaskLaunch\n"
              << "Trigger: CmoTaskInit returns error" << std::endl;
    
    int32_t stream_id = 300;
    uint16_t task_id = 3;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Init CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Init CMO task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 4: CmoTaskLaunch 函数 - line 43
// 原代码：ERROR_GOTO(error, ERROR_RECYCLE, "CMO task submit failed, retCode=%#x", error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Submit CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
//              streamId, rtCmoTask->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CmoTaskLaunch_SubmitFailed) {
    std::cout << "\n[Test 4] CmoTaskLaunch - CMO Task Submit Failed" << std::endl;
    std::cout << "Source: cmo_barrier_stars.cc:43\nFunction: CmoTaskLaunch\n"
              << "Trigger: SubmitTask returns error" << std::endl;
    
    int32_t stream_id = 400;
    uint16_t task_id = 4;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Submit CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.",
            stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Submit CMO task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// cond_stars.cc 测试用例 (3个)
// ============================================================================

// ============================================================================
// Test 5: CondStreamActive 函数 - line 136
// 原代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Active task malloc device value failed, retCode=%#x.", error);
// 新代码：ERROR_GOTO(error, ERROR_RECYCLE, "Active task malloc device value failed, retCode=%#x.", error);
// 注意：这是反向修改，从MSG_INNER改为普通ERROR_GOTO（不生成ErrMsg）
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CondStreamActive_MallocDevValueFailed) {
    std::cout << "\n[Test 5] CondStreamActive - Malloc Dev Value Failed" << std::endl;
    std::cout << "Source: cond_stars.cc:136\nFunction: CondStreamActive\n"
              << "Trigger: MallocDevValue returns error" << std::endl;
    
    rtError_t error = RT_ERROR_MEMORY_ALLOCATION;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO(error, ERROR_RECYCLE, "Active task malloc device value failed, retCode=%#x.", error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    // 注意：ERROR_GOTO不生成ErrMsg，所以不应该找到错误消息文本
    std::cout << "[NOTE] ERROR_GOTO does not generate ErrMsg, only ERROR_GOTO_MSG_INNER does." << std::endl;
}

// ============================================================================
// Test 6: CondStreamActive 函数 - line 148
// 原代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Active task init failed, stream_id=%d, task_id=%hu, retCode=%#x", streamId, tsk->id, error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Stream activation task init failed, stream_id=%d, task_id=%hu, retCode=%#x", streamId, tsk->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CondStreamActive_StreamActiveTaskInitFailed) {
    std::cout << "\n[Test 6] CondStreamActive - StreamActiveTaskInit Failed" << std::endl;
    std::cout << "Source: cond_stars.cc:148\nFunction: CondStreamActive\n"
              << "Trigger: StreamActiveTaskInit returns error" << std::endl;
    
    int32_t stream_id = 500;
    uint16_t task_id = 5;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Stream activation task init failed, stream_id=%d, task_id=%hu, retCode=%#x", stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Stream activation task init failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 7: CondStreamActive 函数 - line 153
// 原代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Active task submit ActiveAicpuStreamTask or StreamActiveTask failed, retCode=%#x.", error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Submit task failed, stream_id=%d, task_id=%hu, retCode=%#x.", streamId, tsk->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CondStreamActive_SubmitTaskFailed) {
    std::cout << "\n[Test 7] CondStreamActive - Submit Task Failed" << std::endl;
    std::cout << "Source: cond_stars.cc:153\nFunction: CondStreamActive\n"
              << "Trigger: SubmitTask returns error" << std::endl;
    
    int32_t stream_id = 600;
    uint16_t task_id = 6;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Submit task failed, stream_id=%d, task_id=%hu, retCode=%#x.", stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Submit task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// dvpp_stars.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 8: LaunchMultipleTaskInfo 函数 - line 114
// 原代码：ERROR_PROC_RETURN_MSG_INNER(error, (void)dev->GetTaskFactory()->Recycle(multipleTask);,
//              "DavinciMultipleTaskInit fail, stream_id=%d, retCode=%x", streamId, error);
// 新代码：ERROR_PROC_RETURN_MSG_INNER(error, (void)dev->GetTaskFactory()->Recycle(multipleTask);,
//              "Multiple task init failed, stream_id=%d, retCode=%x.", streamId, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, LaunchMultipleTaskInfo_DavinciMultipleTaskInitFailed) {
    std::cout << "\n[Test 8] LaunchMultipleTaskInfo - DavinciMultipleTaskInit Failed" << std::endl;
    std::cout << "Source: dvpp_stars.cc:114\nFunction: LaunchMultipleTaskInfo\n"
              << "Trigger: DavinciMultipleTaskInit returns error" << std::endl;
    
    int32_t stream_id = 700;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_PROC_RETURN_MSG_INNER(error, ,
            "Multiple task init failed, stream_id=%d, retCode=%x.", stream_id, error);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Multiple task init failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// label_stars.cc 测试用例 (2个)
// ============================================================================

// ============================================================================
// Test 9: CondLabelSwitchByIndex 函数 - line 37
// 原代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Stream label switch by index task init failed, stream_id=%d, task_id=%hu, retCode=%#x.",
//              streamId, rtStreamLabelSwitchIndexTask->id, error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Failed to init stream_label_switch_by_index task, stream_id=%d, task_id=%hu, retCode=%#x.",
//              streamId, rtStreamLabelSwitchIndexTask->id, error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CondLabelSwitchByIndex_TaskInitFailed) {
    std::cout << "\n[Test 9] CondLabelSwitchByIndex - Task Init Failed" << std::endl;
    std::cout << "Source: label_stars.cc:37\nFunction: CondLabelSwitchByIndex\n"
              << "Trigger: StreamLabelSwitchByIndexTaskInit returns error" << std::endl;
    
    int32_t stream_id = 800;
    uint16_t task_id = 7;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Failed to init stream_label_switch_by_index task, stream_id=%d, task_id=%hu, retCode=%#x.",
            stream_id, task_id, error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to init stream_label_switch_by_index task") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 10: CondLabelSwitchByIndex 函数 - line 41
// 原代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Stream label switch by index task submit failed, retCode=%#x", error);
// 新代码：ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
//              "Failed to submit stream_label_switch_by_index task, retCode=%#x.", error);
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, CondLabelSwitchByIndex_TaskSubmitFailed) {
    std::cout << "\n[Test 10] CondLabelSwitchByIndex - Task Submit Failed" << std::endl;
    std::cout << "Source: label_stars.cc:41\nFunction: CondLabelSwitchByIndex\n"
              << "Trigger: SubmitTask returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    auto test_func = [&]() -> rtError_t {
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
            "Failed to submit stream_label_switch_by_index task, retCode=%#x.", error);
        return RT_ERROR_NONE;
    ERROR_RECYCLE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to submit stream_label_switch_by_index task") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(BarrierLaunchErrMsgTest, Summary) {
    std::cout << "\n========== Barrier Launch ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖的文件和修改点：" << std::endl;
    std::cout << "cmo_barrier_common.cc (2个):" << std::endl;
    std::cout << "  1. BarrierTaskLaunch (line 38) - EE9999" << std::endl;
    std::cout << "  2. BarrierTaskLaunch (line 43) - EE9999" << std::endl;
    std::cout << "cmo_barrier_stars.cc (2个):" << std::endl;
    std::cout << "  3. CmoTaskLaunch (line 38) - EE9999" << std::endl;
    std::cout << "  4. CmoTaskLaunch (line 43) - EE9999" << std::endl;
    std::cout << "cond_stars.cc (3个):" << std::endl;
    std::cout << "  5. CondStreamActive (line 136) - ERROR_GOTO (反向修改，不生成ErrMsg)" << std::endl;
    std::cout << "  6. CondStreamActive (line 148) - EE9999" << std::endl;
    std::cout << "  7. CondStreamActive (line 153) - EE9999" << std::endl;
    std::cout << "dvpp_stars.cc (1个):" << std::endl;
    std::cout << "  8. LaunchMultipleTaskInfo (line 114) - EE9999" << std::endl;
    std::cout << "label_stars.cc (2个):" << std::endl;
    std::cout << "  9. CondLabelSwitchByIndex (line 37) - EE9999" << std::endl;
    std::cout << "  10. CondLabelSwitchByIndex (line 41) - EE9999" << std::endl;
    std::cout << "==========================================================" << std::endl;
}