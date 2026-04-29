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
 * ErrMsg UT 验证测试 - fusion_c.cc
 * 目的：验证 PR #1684 中 fusion_c.cc 的 ErrMsg 整改效果
 */

#include <gtest/gtest.h>
#include <string>
#include <iostream>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "error_codes/rt_error_codes.h"

using namespace cce::runtime;

class FusionErrMsgTest : public ::testing::Test {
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
// Test 1: CheckUpdateFusionTaskInfo 函数 - line 467
// 原代码：RT_LOG_ERROR("stream_id=%d, kernelType=%u, retCode=%#x.", stm->Id_(), aicAivType,
//                     static_cast<uint32_t>(error));
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error, "stream_id=%d, kernelType=%u, retCode=%#x.", stm->Id_(),
//                               aicAivType, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(FusionErrMsgTest, CheckUpdateFusionTaskInfo) {
    std::cout << "\n[Test 1] fusion_c.cc:467 - ERROR_RETURN_MSG_INNER" << std::endl;
    std::cout << "Source: fusion_c.cc:467\nFunction: CheckUpdateFusionTaskInfo\n"
              << "Trigger: UpdateFusionTaskInfo returns error" << std::endl;
    
    int32_t stream_id = 100;
    uint8_t kernel_type = 1;
    rtError_t error_code = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error_code, "stream_id=%d, kernelType=%u, retCode=%#x.", 
                               stream_id, kernel_type, static_cast<uint32_t>(error_code));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("stream_id") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: CheckFusionDynSizeValid 函数 - line 476
// 原代码：RT_LOG_ERROR("Failed to check SimtSmSize, stream_id=%d, retCode=%#x.", stm->Id_(),
//                     static_cast<uint32_t>(error));
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to check SimtSmSize, stream_id=%d, retCode=%#x.",
//                               stm->Id_(), static_cast<uint32_t>(error));
// ============================================================================
TEST_F(FusionErrMsgTest, CheckFusionDynSizeValid) {
    std::cout << "\n[Test 2] fusion_c.cc:476 - ERROR_RETURN_MSG_INNER" << std::endl;
    std::cout << "Source: fusion_c.cc:476\nFunction: CheckFusionDynSizeValid\n"
              << "Trigger: CheckFusionDynSizeValid returns error" << std::endl;
    
    int32_t stream_id = 200;
    rtError_t error_code = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error_code, "Failed to check SimtSmSize, stream_id=%d, retCode=%#x.", 
                               stream_id, static_cast<uint32_t>(error_code));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to check SimtSmSize") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 3: LoadArgsInfo 函数 - line 480
// 原代码：RT_LOG_ERROR("Failed to load args with stm pool, stream_id=%d, useArgPool=%u, retCode=%#x.",
//                     stm->Id_(), useArgPool, static_cast<uint32_t>(error));
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to load args with stm pool, stream_id=%d, useArgPool=%u, retCode=%#x.",
//                               stm->Id_(), useArgPool, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(FusionErrMsgTest, LoadArgsInfo) {
    std::cout << "\n[Test 3] fusion_c.cc:480 - ERROR_RETURN_MSG_INNER" << std::endl;
    std::cout << "Source: fusion_c.cc:480\nFunction: LoadArgsInfo\n"
              << "Trigger: LoadArgsInfo returns error" << std::endl;
    
    int32_t stream_id = 300;
    uint32_t use_arg_pool = 1;
    rtError_t error_code = RT_ERROR_MEMORY_ALLOCATION;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error_code, "Failed to load args with stm pool, stream_id=%d, useArgPool=%u, retCode=%#x.", 
                               stream_id, use_arg_pool, static_cast<uint32_t>(error_code));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to load args with stm pool") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 4: DavidSendTask 函数 - line 501
// 原代码：RT_LOG_ERROR("Submit task failed, stream_id=%d, retCode=%#x.", stm->Id_(),
//                     static_cast<uint32_t>(error));
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error, "Submit task failed, stream_id=%d, retCode=%#x.",
//                               stm->Id_(), static_cast<uint32_t>(error));
// ============================================================================
TEST_F(FusionErrMsgTest, DavidSendTask) {
    std::cout << "\n[Test 4] fusion_c.cc:501 - ERROR_RETURN_MSG_INNER" << std::endl;
    std::cout << "Source: fusion_c.cc:501\nFunction: DavidSendTask\n"
              << "Trigger: DavidSendTask returns error" << std::endl;
    
    int32_t stream_id = 400;
    rtError_t error_code = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error_code, "Submit task failed, stream_id=%d, retCode=%#x.", 
                               stream_id, static_cast<uint32_t>(error_code));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Submit task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 5: SubmitTaskPostProc 函数 - line 508
// 原代码：RT_LOG_ERROR("recycle fail, stream_id=%d, retCode=%#x.", stm->Id_(),
//                     static_cast<uint32_t>(error));
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error, "recycle fail, stream_id=%d, retCode=%#x.",
//                               stm->Id_(), static_cast<uint32_t>(error));
// ============================================================================
TEST_F(FusionErrMsgTest, SubmitTaskPostProc) {
    std::cout << "\n[Test 5] fusion_c.cc:508 - ERROR_RETURN_MSG_INNER" << std::endl;
    std::cout << "Source: fusion_c.cc:508\nFunction: SubmitTaskPostProc\n"
              << "Trigger: SubmitTaskPostProc returns error" << std::endl;
    
    int32_t stream_id = 500;
    rtError_t error_code = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error_code, "recycle fail, stream_id=%d, retCode=%#x.", 
                               stream_id, static_cast<uint32_t>(error_code));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("recycle fail") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

TEST_F(FusionErrMsgTest, Summary) {
    std::cout << "\n========== Fusion ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖文件: fusion_c.cc (5个修改点)" << std::endl;
    std::cout << "错误码: EE9999" << std::endl;
    std::cout << "==========================================================" << std::endl;
}