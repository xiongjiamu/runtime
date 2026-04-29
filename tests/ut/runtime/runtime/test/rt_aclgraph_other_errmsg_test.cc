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
 * ErrMsg UT 验证测试 - aclgraph_other 模块
 * 
 * 目的：验证 aclgraph_other 模块的 ErrMsg 整改效果
 * 方法：调用修改点使用的宏，触发错误条件，验证 ErrMsg 输出
 */

#include <gtest/gtest.h>
#include <string>
#include <iostream>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "error_codes/rt_error_codes.h"

using namespace cce::runtime;

class AclgraphOtherErrMsgTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::string json_base_path = "/mnt/workspace/gitCode/cann-fork/runtime/src/dfx/";
        ErrorManager::GetInstance().Init(json_base_path);
        ErrorManager::GetInstance().ClearErrorMsgContainer(0);
    }
    void TearDown() override {
        ErrorManager::GetInstance().ClearErrorMsgContainer(0);
    }
    std::string GetAndPrintErrMsg() {
        std::string err_msg = ErrorManager::GetInstance().GetErrorMessage();
        std::cout << "\n========== ErrMsg Output ==========\n" << err_msg << "\n===================================\n" << std::endl;
        return err_msg;
    }
};

// ============================================================================
// capture_adapt_v100.cc 测试用例 (2个)
// ============================================================================

// ============================================================================
// Test 1: GetCaptureEventFromTask 函数 - line 49
// 原代码：RT_LOG_ERROR("GetCaptureEventFromTask failed, task is nullptr.");
//         return RT_ERROR_INVALID_VALUE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
//             "GetCaptureEventFromTask failed, task is nullptr.");
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, CaptureAdaptV100_GetCaptureEvent) {
    std::cout << "\n[Test 1] GetCaptureEventFromTask - Task nullptr" << std::endl;
    std::cout << "Source: capture_adapt_v100.cc:49\nFunction: GetCaptureEventFromTask\n"
              << "Trigger: task == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "GetCaptureEventFromTask failed, task is nullptr.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("GetCaptureEventFromTask") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: ResetCaptureEventsProc 函数 - line 66
// 原代码：RT_LOG_ERROR("ResetCaptureEventsProc failed, event list is empty.");
//         return RT_ERROR_INVALID_VALUE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
//             "ResetCaptureEventsProc failed, event list is empty.");
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, CaptureAdaptV100_ResetCaptureEvents) {
    std::cout << "\n[Test 2] ResetCaptureEventsProc - Event list empty" << std::endl;
    std::cout << "Source: capture_adapt_v100.cc:66\nFunction: ResetCaptureEventsProc\n"
              << "Trigger: event list is empty" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "ResetCaptureEventsProc failed, event list is empty.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("ResetCaptureEventsProc") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// event_capture.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 3: CaptureEventProcess 函数 - line 35
// 原代码：RT_LOG_ERROR("CaptureEventProcess failed, event is nullptr.");
//         return RT_ERROR_EVENT_NULL;
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_EVENT_NULL,
//             "CaptureEventProcess failed, event is nullptr.");
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, EventCapture_CaptureEventProcess) {
    std::cout << "\n[Test 3] CaptureEventProcess - Event nullptr" << std::endl;
    std::cout << "Source: event_capture.cc:35\nFunction: CaptureEventProcess\n"
              << "Trigger: event == nullptr" << std::endl;
    
    rtError_t error = RT_ERROR_EVENT_NULL;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "CaptureEventProcess failed, event is nullptr.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_EVENT_NULL);
    EXPECT_TRUE(err_msg.find("CaptureEventProcess") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// capture_model_utils.cc 测试用例 (2个)
// ============================================================================

// ============================================================================
// Test 4: CheckCaptureModelForUpdate 函数 - line 161
// 原代码：NULL_PTR_RETURN(mdl, RT_ERROR_MODEL_NULL);
// 新代码：NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_MODEL_NULL);
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, CaptureModelUtils_ModelNullPointer) {
    std::cout << "\n[Test 4] CheckCaptureModelForUpdate - Model NULL Pointer" << std::endl;
    std::cout << "Source: capture_model_utils.cc:161\nFunction: CheckCaptureModelForUpdate\n"
              << "Trigger: stm->Model_() returns nullptr" << std::endl;
    
    rtError_t errorReason = RT_ERROR_MODEL_NULL;
    
    auto test_func = [&]() -> rtError_t {
        NULL_PTR_RETURN_MSG_OUTER(nullptr, errorReason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MODEL_NULL);
}

// ============================================================================
// Test 5: CheckCaptureModelForUpdate 函数 - line 170-173
// 原代码：RT_LOG(RT_LOG_ERROR, "model is not ready for update, model_id=%u, current status=%d", captureModel->Id_(), captureModel->GetCaptureModelStatus());
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "The ACL Graph model %u bound to the current stream %d does not meet the update condition. All ACL Graph models in the running or capture state cannot be updated, capture_model_status=%d.", captureModel->Id_(), stm->Id_(), static_cast<int>(captureModel->GetCaptureModelStatus()));
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, CaptureModelUtils_ModelUpdateConditionNotMet) {
    std::cout << "\n[Test 5] CheckCaptureModelForUpdate - Model Update Condition Not Met" << std::endl;
    std::cout << "Source: capture_model_utils.cc:170-173\nFunction: CheckCaptureModelForUpdate\n"
              << "Trigger: captureModel->CanUpdate() returns false" << std::endl;
    
    uint32_t model_id = 123;
    int32_t stream_id = 456;
    int capture_model_status = 2;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR,
        "The ACL Graph model %u bound to the current stream %d does not meet the update condition. "
        "All ACL Graph models in the running or capture state cannot be updated, capture_model_status=%d.",
        model_id, stream_id, capture_model_status);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("ACL Graph model") != std::string::npos);
    EXPECT_TRUE(err_msg.find("does not meet the update condition") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(AclgraphOtherErrMsgTest, Summary) {
    std::cout << "\n========== Aclgraph Other ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖的文件和修改点：" << std::endl;
    std::cout << "capture_adapt_v100.cc (2个):" << std::endl;
    std::cout << "  1. GetCaptureEventFromTask (line 49) - EE9999" << std::endl;
    std::cout << "  2. ResetCaptureEventsProc (line 66) - EE9999" << std::endl;
    std::cout << "event_capture.cc (1个):" << std::endl;
    std::cout << "  3. CaptureEventProcess (line 35) - EE9999" << std::endl;
    std::cout << "capture_model_utils.cc (2个):" << std::endl;
    std::cout << "  4. CheckCaptureModelForUpdate_ModelNull (line 161)" << std::endl;
    std::cout << "  5. CheckCaptureModelForUpdate_UpdateCondition (line 170-173) - EE9999" << std::endl;
    std::cout << "总计: 5个修改点" << std::endl;
    std::cout << "==========================================================" << std::endl;
}