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
 * ErrMsg UT 验证测试 - launch 模块
 * 
 * 目的：验证 launch 模块的 ErrMsg 整改效果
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

class LaunchErrMsgTest : public ::testing::Test {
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
// aicpu_starsv2.cc 测试用例 (15个)
// ============================================================================

// ============================================================================
// Test 1: StreamLaunchKernelExForAicpuStream 函数 - line 68
// 原代码：RT_LOG_ERROR("ProcAicpuTask failed, stream_id=%d, retCode=%#x.",
//                     stream_id, static_cast<uint32_t>(error));
//         return error;
// 新代码：COND_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error,
//             "stream_id=%d process aicpu task fail.", stream_id);
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchKernelExForAicpuStream_ProcAicpuTaskFail) {
    std::cout << "\n[Test 1] StreamLaunchKernelExForAicpuStream - ProcAicpuTask Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:68\nFunction: StreamLaunchKernelExForAicpuStream\n"
              << "Trigger: error != RT_ERROR_NONE after ProcAicpuTask" << std::endl;
    
    int32_t stream_id = 100;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        COND_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error,
            "stream_id=%d process aicpu task fail.", stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("process aicpu task fail") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: StreamLaunchKernelEx 函数 - line 81
// 原代码：RT_LOG_ERROR("The current stream status does not meet the conditions for sending "
//                     "the task, stream_id=%d, retCode=%#x.", stream_id, error);
//         return error;
// 新代码：COND_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error,
//             "The current stream status does not meet the conditions for sending the task, "
//             "stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchKernelEx_CheckTaskCanSendFail) {
    std::cout << "\n[Test 2] StreamLaunchKernelEx - CheckTaskCanSend Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:81\nFunction: StreamLaunchKernelEx\n"
              << "Trigger: CheckTaskCanSend returns error" << std::endl;
    
    int32_t stream_id = 200;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        COND_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error,
            "The current stream status does not meet the conditions for sending the task, stream_id=%d, retCode=%#x.",
            stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("current stream status does not meet the conditions") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 3: StreamLaunchKernelEx 函数 - line 93
// 原代码：RT_LOG_ERROR("Alloc task failed, stream_id=%d, retCode=%#x.",
//                     stream_id, error);
// 新代码：ERROR_PROC_RETURN_MSG_INNER(error, ,
//             "Alloc task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchKernelEx_AllocTaskInfoForCaptureFail) {
    std::cout << "\n[Test 3] StreamLaunchKernelEx - AllocTaskInfoForCapture Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:93\nFunction: StreamLaunchKernelEx\n"
              << "Trigger: AllocTaskInfoForCapture returns error" << std::endl;
    
    int32_t stream_id = 300;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_PROC_RETURN_MSG_INNER(error, ,
            "Alloc task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Alloc task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 4: StreamLaunchKernelEx 函数 - line 106
// 原代码：RT_LOG_ERROR("Submit task failed, stream_id=%d, retCode=%#x.",
//                     stream_id, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Submit task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchKernelEx_DavidSendTaskFail) {
    std::cout << "\n[Test 4] StreamLaunchKernelEx - DavidSendTask Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:106\nFunction: StreamLaunchKernelEx\n"
              << "Trigger: DavidSendTask returns error" << std::endl;
    
    int32_t stream_id = 400;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Submit task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Submit task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 5: StreamLaunchKernelEx 函数 - line 112
// 原代码：RT_LOG_ERROR("Post-processing after task submission failed, stream_id=%d, "
//                     "retCode=%#x.", stream_id, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Post-processing after task submission failed, stream_id=%d, retCode=%#x.",
//             stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchKernelEx_SubmitTaskPostProcFail) {
    std::cout << "\n[Test 5] StreamLaunchKernelEx - SubmitTaskPostProc Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:112\nFunction: StreamLaunchKernelEx\n"
              << "Trigger: SubmitTaskPostProc returns error" << std::endl;
    
    int32_t stream_id = 500;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Post-processing after task submission failed, stream_id=%d, retCode=%#x.",
            stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Post-processing after task submission failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 6: StreamLaunchCpuKernelForAicpuStream 函数 - line 131
// 原代码：RT_LOG_ERROR("Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.",
//                     stream_id, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.",
//             stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernelForAicpuStream_LoadArgsInfoFail) {
    std::cout << "\n[Test 6] StreamLaunchCpuKernelForAicpuStream - LoadArgsInfo Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:131\nFunction: StreamLaunchCpuKernelForAicpuStream\n"
              << "Trigger: LoadArgsInfo returns error" << std::endl;
    
    int32_t stream_id = 600;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.",
            stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to load args") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 7: StreamLaunchCpuKernelForAicpuStream 函数 - line 144
// 原代码：RT_LOG_ERROR("Failed to obtain the SO address based on the SO name, so_name=%s, "
//                     "stream_id=%d, retCode=%#x.", so_name, stream_id, error);
// 新代码：ERROR_PROC_RETURN_MSG_INNER(error, ,
//             "Failed to obtain the SO address based on the SO name, so_name=%s, stream_id=%d, retCode=%#x.",
//             so_name.c_str(), stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernelForAicpuStream_GetSoNameAddrFail) {
    std::cout << "\n[Test 7] StreamLaunchCpuKernelForAicpuStream - GetKernelInfoDevAddr(SO) Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:144\nFunction: StreamLaunchCpuKernelForAicpuStream\n"
              << "Trigger: GetKernelInfoDevAddr returns error for soName" << std::endl;
    
    int32_t stream_id = 700;
    std::string so_name = "test_so.so";
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_PROC_RETURN_MSG_INNER(error, ,
            "Failed to obtain the SO address based on the SO name, so_name=%s, stream_id=%d, retCode=%#x.",
            so_name.c_str(), stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to obtain the SO address") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 8: StreamLaunchCpuKernelForAicpuStream 函数 - line 151
// 原代码：RT_LOG_ERROR("Failed to obtain the kernel address based on the kernel name, "
//                     "kernel_name=%s, stream_id=%d, retCode=%#x.", kernel_name, stream_id, error);
// 新代码：ERROR_PROC_RETURN_MSG_INNER(error, ,
//             "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, "
//             "stream_id=%d, retCode=%#x.", kernel_name.c_str(), stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernelForAicpuStream_GetKernelNameAddrFail) {
    std::cout << "\n[Test 8] StreamLaunchCpuKernelForAicpuStream - GetKernelInfoDevAddr(Kernel) Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:151\nFunction: StreamLaunchCpuKernelForAicpuStream\n"
              << "Trigger: GetKernelInfoDevAddr returns error for kernelName" << std::endl;
    
    int32_t stream_id = 800;
    std::string kernel_name = "test_kernel";
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_PROC_RETURN_MSG_INNER(error, ,
            "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, stream_id=%d, retCode=%#x.",
            kernel_name.c_str(), stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to obtain the kernel address") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 9: StreamLaunchCpuKernelForAicpuStream 函数 - line 165
// 原代码：RT_LOG_ERROR("process aicpu task failed, stream_id=%d.", stream_id);
//         return error;
// 新代码：COND_PROC_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error, ,
//             "process aicpu task failed, stream_id=%d.", stream_id);
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernelForAicpuStream_ProcAicpuTaskFail) {
    std::cout << "\n[Test 9] StreamLaunchCpuKernelForAicpuStream - ProcAicpuTask Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:165\nFunction: StreamLaunchCpuKernelForAicpuStream\n"
              << "Trigger: ProcAicpuTask returns error" << std::endl;
    
    int32_t stream_id = 900;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        COND_PROC_RETURN_ERROR_MSG_INNER((error != RT_ERROR_NONE), error, ,
            "process aicpu task failed, stream_id=%d.", stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("process aicpu task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 10: StreamLaunchCpuKernel 函数 - line 191
// 原代码：RT_LOG_ERROR("The current stream status does not meet the conditions for sending "
//                     "the task. stream_id=%d, retCode=%#x.", stream_id, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "The current stream status does not meet the conditions for sending the task. "
//             "stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernel_CheckTaskCanSendFail) {
    std::cout << "\n[Test 10] StreamLaunchCpuKernel - CheckTaskCanSend Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:191\nFunction: StreamLaunchCpuKernel\n"
              << "Trigger: CheckTaskCanSend returns error" << std::endl;
    
    int32_t stream_id = 1000;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "The current stream status does not meet the conditions for sending the task. stream_id=%d, retCode=%#x.",
            stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("current stream status does not meet the conditions") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 11: StreamLaunchCpuKernel 函数 - line 200
// 原代码：RT_LOG_ERROR("Alloc task failed, stream_id=%d, retCode=%#x.", stream_id, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Alloc task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernel_AllocTaskInfoForCaptureFail) {
    std::cout << "\n[Test 11] StreamLaunchCpuKernel - AllocTaskInfoForCapture Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:200\nFunction: StreamLaunchCpuKernel\n"
              << "Trigger: AllocTaskInfoForCapture returns error" << std::endl;
    
    int32_t stream_id = 1100;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Alloc task failed, stream_id=%d, retCode=%#x.", stream_id, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Alloc task failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 12: StreamLaunchCpuKernel 函数 - line 205
// 原代码：RT_LOG_ERROR("Failed to load args, stream_id=%d, useArgPool=%u, retCode=%#x.",
//                     stream_id, useArgPool, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Failed to load args, stream_id=%d, useArgPool=%u, retCode=%#x.",
//             stream_id, use_arg_pool, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernel_LoadArgsInfoFail) {
    std::cout << "\n[Test 12] StreamLaunchCpuKernel - LoadArgsInfo Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:205\nFunction: StreamLaunchCpuKernel\n"
              << "Trigger: LoadArgsInfo returns error" << std::endl;
    
    int32_t stream_id = 1200;
    uint32_t use_arg_pool = 1;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Failed to load args, stream_id=%d, useArgPool=%u, retCode=%#x.",
            stream_id, use_arg_pool, static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to load args") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 13: StreamLaunchCpuKernel 函数 - line 218
// 原代码：RT_LOG_ERROR("Failed to obtain the SO address based on the SO name, so_name=%s, "
//                     "retCode=%#x.", so_name, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Failed to obtain the SO address based on the SO name, so_name=%s, retCode=%#x.",
//             so_name.c_str(), static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernel_GetSoNameAddrFail) {
    std::cout << "\n[Test 13] StreamLaunchCpuKernel - GetKernelInfoDevAddr(SO) Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:218\nFunction: StreamLaunchCpuKernel\n"
              << "Trigger: GetKernelInfoDevAddr returns error for soName" << std::endl;
    
    std::string so_name = "kernel_so.so";
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Failed to obtain the SO address based on the SO name, so_name=%s, retCode=%#x.",
            so_name.c_str(), static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to obtain the SO address") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 14: StreamLaunchCpuKernel 函数 - line 224
// 原代码：RT_LOG_ERROR("Failed to obtain the kernel address based on the kernel name, "
//                     "kernel_name=%s, retCode=%#x.", kernel_name, error);
//         return error;
// 新代码：ERROR_RETURN_MSG_INNER(error,
//             "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, retCode=%#x.",
//             kernel_name.c_str(), static_cast<uint32_t>(error));
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernel_GetKernelNameAddrFail) {
    std::cout << "\n[Test 14] StreamLaunchCpuKernel - GetKernelInfoDevAddr(Kernel) Failed" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:224\nFunction: StreamLaunchCpuKernel\n"
              << "Trigger: GetKernelInfoDevAddr returns error for kernelName" << std::endl;
    
    std::string kernel_name = "custom_kernel";
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE;
        ERROR_RETURN_MSG_INNER(error,
            "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, retCode=%#x.",
            kernel_name.c_str(), static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Failed to obtain the kernel address") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 15: StreamLaunchCpuKernelExWithArgs 函数 - line 313
// 原代码：RT_LOG_ERROR("Failed to allocate host memory for Kernel, size=%zu, "
//                     "errCode=%#x.", sizeof(Kernel), RT_ERROR_KERNEL_NEW);
//         return RT_ERROR_KERNEL_NEW;
// 新代码：COND_RETURN_AND_MSG_OUTER(kernel == nullptr, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(LaunchErrMsgTest, StreamLaunchCpuKernelExWithArgs_NewKernelFail_EE1013) {
    std::cout << "\n[Test 15] StreamLaunchCpuKernelExWithArgs - New Kernel Failed (EE1013)" << std::endl;
    std::cout << "Source: aicpu_starsv2.cc:313\nFunction: StreamLaunchCpuKernelExWithArgs\n"
              << "Trigger: new (std::nothrow) Kernel returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(uint64_t));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_KERNEL_NEW);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// label.cc 测试用例 (7个)
// ============================================================================

// ============================================================================
// Test 16: LabelAllocator::LabelIdFree 函数 - line 65
// 原代码：RT_LOG_ERROR("Value %hu for parameter idFree is invalid. Expected value: [0, %hu).",
//                     idFree, labelMaxNum_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR,
//             "Value %hu for parameter idFree is invalid. Expected value: [0, %hu).",
//             id_free, label_max);
// ============================================================================
TEST_F(LaunchErrMsgTest, LabelAllocator_LabelIdFree_InvalidId) {
    std::cout << "\n[Test 16] LabelAllocator::LabelIdFree - Invalid Label ID" << std::endl;
    std::cout << "Source: label.cc:65\nFunction: LabelAllocator::LabelIdFree\n"
              << "Trigger: idFree >= labelMaxNum_" << std::endl;
    
    uint16_t id_free = 1000;
    uint16_t label_max = 64;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR,
        "Value %hu for parameter idFree is invalid. Expected value: [0, %hu).",
        id_free, label_max);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 17: LabelAllocator::LabelIdFree 函数 - line 73
// 原代码：RT_LOG_ERROR("Label ID %u is released repeatedly.", idFree);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Label ID %u is released repeatedly.", id_free);
// ============================================================================
TEST_F(LaunchErrMsgTest, LabelAllocator_LabelIdFree_RepeatedRelease) {
    std::cout << "\n[Test 17] LabelAllocator::LabelIdFree - Repeated Release" << std::endl;
    std::cout << "Source: label.cc:73\nFunction: LabelAllocator::LabelIdFree\n"
              << "Trigger: labelIds_[idFree] == LABEL_FREE (already freed)" << std::endl;
    
    uint16_t id_free = 10;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Label ID %u is released repeatedly.", id_free);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("released repeatedly") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 18: Label::Set 函数 - line 156
// 原代码：RT_LOG_ERROR("Model %u bound to the stream is inconsistent with model %u to which "
//                     "the label belongs.", stm->Model_(), model_);
//         return RT_ERROR_LABEL_MODEL;
// 新代码：COND_RETURN_AND_MSG_OUTER(stm->Model_() != model_, RT_ERROR_LABEL_MODEL, ErrorCode::EE1017,
//             func_name, param_name, reason);
// ============================================================================
TEST_F(LaunchErrMsgTest, Label_Set_ModelMismatch_EE1017) {
    std::cout << "\n[Test 18] Label::Set - Model Mismatch (EE1017)" << std::endl;
    std::cout << "Source: label.cc:156\nFunction: Label::Set\n"
              << "Trigger: stm->Model_() != model_" << std::endl;
    
    std::string func_name = "rtLabelSet";
    std::string param_name = "stream";
    uint32_t stream_model_id = 10;
    uint32_t label_model_id = 20;
    std::string reason = "Model " + std::to_string(stream_model_id) + " bound to the stream is inconsistent with model "
        + std::to_string(label_model_id) + " to which the label belongs";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_MODEL, ErrorCode::EE1017, func_name, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_MODEL);
    EXPECT_TRUE(err_msg.find("Model") != std::string::npos);
    EXPECT_TRUE(err_msg.find("inconsistent") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// Test 19: Label::Set 函数 - line 160
// 原代码：RT_LOG_ERROR("The current stream %d is inconsistent with the stream %d associated "
//                     "with the label.", current_stream_id, label_stream_id);
//         return RT_ERROR_LABEL_STREAM;
// 新代码：COND_RETURN_AND_MSG_OUTER(stream_ != nullptr && stream_ != stm, RT_ERROR_LABEL_STREAM,
//             ErrorCode::EE1017, func_name, param_name, reason);
// ============================================================================
TEST_F(LaunchErrMsgTest, Label_Set_StreamMismatch_EE1017) {
    std::cout << "\n[Test 19] Label::Set - Stream Mismatch (EE1017)" << std::endl;
    std::cout << "Source: label.cc:160\nFunction: Label::Set\n"
              << "Trigger: stream_ != nullptr && stream_ != stm" << std::endl;
    
    std::string func_name = "rtLabelSet";
    std::string param_name = "stream";
    int32_t current_stream_id = 5;
    int32_t label_stream_id = 10;
    std::string reason = "The current stream " + std::to_string(current_stream_id) +
        " is inconsistent with the stream " + std::to_string(label_stream_id) + " associated with the label";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_STREAM, ErrorCode::EE1017, func_name, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_STREAM);
    EXPECT_TRUE(err_msg.find("stream") != std::string::npos);
    EXPECT_TRUE(err_msg.find("inconsistent") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// Test 20: Label::Set 函数 - line 163
// 原代码：RT_LOG_ERROR("The label cannot be set repeatedly.");
//         return RT_ERROR_LABEL_SET;
// 新代码：COND_RETURN_AND_MSG_OUTER(setFlag_ == true, RT_ERROR_LABEL_SET, ErrorCode::EE1018,
//             func_name, reason);
// ============================================================================
TEST_F(LaunchErrMsgTest, Label_Set_AlreadySet_EE1018) {
    std::cout << "\n[Test 20] Label::Set - Label Already Set (EE1018)" << std::endl;
    std::cout << "Source: label.cc:163\nFunction: Label::Set\n"
              << "Trigger: setFlag_ == true" << std::endl;
    
    std::string func_name = "rtsLabelSet";
    std::string reason = "The label cannot be set repeatedly";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_SET, ErrorCode::EE1018, func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_SET);
    EXPECT_TRUE(err_msg.find("cannot be set repeatedly") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// ============================================================================
// Test 21: Label::Set 函数 - line 167
// 原代码：RT_LOG_ERROR("Before setting the label using aclrtSetLabel, you need to call "
//                     "aclrtCreateLabelList to create a label list.");
//         return RT_ERROR_LABEL_PHY_ADDR_NULL;
// 新代码：COND_RETURN_AND_MSG_OUTER(devDstAddr_ == nullptr && GetTschVersion() >= TS_VERSION_MORE_LABEL,
//             RT_ERROR_LABEL_PHY_ADDR_NULL, ErrorCode::EE1018, func_name, reason);
// ============================================================================
TEST_F(LaunchErrMsgTest, Label_Set_LabelPhyAddrNull_EE1018) {
    std::cout << "\n[Test 21] Label::Set - Label Physical Address Null (EE1018)" << std::endl;
    std::cout << "Source: label.cc:167\nFunction: Label::Set\n"
              << "Trigger: devDstAddr_ == nullptr && GetTschVersion() >= TS_VERSION_MORE_LABEL" << std::endl;
    
    std::string func_name = "aclrtSetLabel";
    std::string reason = "Before setting the label using aclrtSetLabel, you need to call aclrtCreateLabelList to create a label list";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_PHY_ADDR_NULL, ErrorCode::EE1018, func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_PHY_ADDR_NULL);
    EXPECT_TRUE(err_msg.find("aclrtCreateLabelList") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// ============================================================================
// Test 22: Label::SetStream 函数 - line 198
// 原代码：RT_LOG_ERROR("The current label has been set to another stream, label_id=%u, "
//                     "stream_id=%d.", label_id, stream_id);
//         return RT_ERROR_LABEL_STREAM;
// 新代码：COND_RETURN_ERROR_MSG_INNER(stream_ != nullptr, RT_ERROR_LABEL_STREAM,
//             "The current label has been set to another stream, label_id=%u, stream_id=%d.",
//             label_id, stream_id);
// ============================================================================
TEST_F(LaunchErrMsgTest, Label_SetStream_AlreadySet) {
    std::cout << "\n[Test 22] Label::SetStream - Stream Already Set" << std::endl;
    std::cout << "Source: label.cc:198\nFunction: Label::SetStream\n"
              << "Trigger: stream_ != nullptr" << std::endl;
    
    uint16_t label_id = 100;
    int32_t stream_id = 50;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_LABEL_STREAM,
            "The current label has been set to another stream, label_id=%u, stream_id=%d.", label_id, stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_STREAM);
    EXPECT_TRUE(err_msg.find("has been set to another stream") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// aicpu_stars.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 23: InternalLaunchWithKernelAndArgs 函数 - line 48
// 原代码：RT_LOG_ERROR("Failed to allocate host memory for Kernel, size=%zu, errCode=%#x.",
//                     sizeof(Kernel), RT_ERROR_KERNEL_NEW);
//         goto ERROR_FREE;
// 新代码：COND_GOTO_MSG_OUTER(kernel == nullptr, ERROR_FREE, error, RT_ERROR_KERNEL_NEW,
//             ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(LaunchErrMsgTest, InternalLaunchWithKernelAndArgs_NewKernelFail_EE1013) {
    std::cout << "\n[Test 23] InternalLaunchWithKernelAndArgs - New Kernel Failed (EE1013)" << std::endl;
    std::cout << "Source: aicpu_stars.cc:48\nFunction: InternalLaunchWithKernelAndArgs\n"
              << "Trigger: new (std::nothrow) Kernel returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(uint64_t));
    
    rtError_t error = RT_ERROR_NONE;
    auto test_func = [&]() -> rtError_t {
        COND_GOTO_MSG_OUTER(true, ERROR_FREE, error, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    ERROR_FREE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_KERNEL_NEW);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// label_common.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 24: CondLabelCreate 函数 - line 25
// 原代码：RT_LOG_ERROR("Failed to allocate host memory for Label, size=%zu, errCode=%#x.",
//                     sizeof(Label), RT_ERROR_LABEL_NEW);
//         goto ERROR_RETURN;
// 新代码：COND_GOTO_MSG_OUTER(label == nullptr, ERROR_RETURN, error, RT_ERROR_LABEL_NEW,
//             ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(LaunchErrMsgTest, CondLabelCreate_NewLabelFail_EE1013) {
    std::cout << "\n[Test 24] CondLabelCreate - New Label Failed (EE1013)" << std::endl;
    std::cout << "Source: label_common.cc:25\nFunction: CondLabelCreate\n"
              << "Trigger: new (std::nothrow) Label returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(uint64_t));
    
    rtError_t error = RT_ERROR_NONE;
    auto test_func = [&]() -> rtError_t {
        COND_GOTO_MSG_OUTER(true, ERROR_RETURN, error, RT_ERROR_LABEL_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    ERROR_RETURN:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_NEW);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(LaunchErrMsgTest, Summary) {
    std::cout << "\n========== Launch ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖的文件和修改点：" << std::endl;
    std::cout << "aicpu_starsv2.cc (15个):" << std::endl;
    std::cout << "  1. StreamLaunchKernelExForAicpuStream (line 68) - EE9999" << std::endl;
    std::cout << "  2. StreamLaunchKernelEx (line 81) - EE9999" << std::endl;
    std::cout << "  3. StreamLaunchKernelEx (line 93) - EE9999" << std::endl;
    std::cout << "  4. StreamLaunchKernelEx (line 106) - EE9999" << std::endl;
    std::cout << "  5. StreamLaunchKernelEx (line 112) - EE9999" << std::endl;
    std::cout << "  6. StreamLaunchCpuKernelForAicpuStream (line 131) - EE9999" << std::endl;
    std::cout << "  7. StreamLaunchCpuKernelForAicpuStream (line 144) - EE9999" << std::endl;
    std::cout << "  8. StreamLaunchCpuKernelForAicpuStream (line 151) - EE9999" << std::endl;
    std::cout << "  9. StreamLaunchCpuKernelForAicpuStream (line 165) - EE9999" << std::endl;
    std::cout << "  10. StreamLaunchCpuKernel (line 191) - EE9999" << std::endl;
    std::cout << "  11. StreamLaunchCpuKernel (line 200) - EE9999" << std::endl;
    std::cout << "  12. StreamLaunchCpuKernel (line 205) - EE9999" << std::endl;
    std::cout << "  13. StreamLaunchCpuKernel (line 218) - EE9999" << std::endl;
    std::cout << "  14. StreamLaunchCpuKernel (line 224) - EE9999" << std::endl;
    std::cout << "  15. StreamLaunchCpuKernelExWithArgs (line 313) - EE1013" << std::endl;
    std::cout << "label.cc (7个):" << std::endl;
    std::cout << "  16. LabelAllocator::LabelIdFree (line 65) - EE9999" << std::endl;
    std::cout << "  17. LabelAllocator::LabelIdFree (line 73) - EE9999" << std::endl;
    std::cout << "  18. Label::Set (line 156) - EE1017" << std::endl;
    std::cout << "  19. Label::Set (line 160) - EE1017" << std::endl;
    std::cout << "  20. Label::Set (line 163) - EE1018" << std::endl;
    std::cout << "  21. Label::Set (line 167) - EE1018" << std::endl;
    std::cout << "  22. Label::SetStream (line 198) - EE9999" << std::endl;
    std::cout << "aicpu_stars.cc (1个):" << std::endl;
    std::cout << "  23. InternalLaunchWithKernelAndArgs (line 48) - EE1013" << std::endl;
    std::cout << "label_common.cc (1个):" << std::endl;
    std::cout << "  24. CondLabelCreate (line 25) - EE1013" << std::endl;
    std::cout << "================================================" << std::endl;
}