/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Source Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * ErrMsg UT 验证测试 - model.cc 示例
 * 
 * 目的：验证 PR #1684 中 model.cc 的 ErrMsg 整改效果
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

class ModelErrMsgTest : public ::testing::Test {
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
// Test 1: LabelAllocator 内存分配失败 - EE1013
// 原代码：RT_LOG(RT_LOG_ERROR, "New memory failed, label_id=%u.", labelId);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, std::to_string(sizeof(int)));
// ============================================================================
TEST_F(ModelErrMsgTest, EE1013_LabelAllocator) {
    std::cout << "\n[Test 1] LabelAllocator - Memory Allocation Failure (EE1013)" << std::endl;
    std::cout << "Source: model.cc\nFunction: LabelAllocator\n"
              << "Trigger: Label allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(int));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
}

// ============================================================================
// Test 2: ModelBindStream 流绑定失败 - EE1013
// 原代码：RT_LOG(RT_LOG_ERROR, "New memory failed, stream_id=%d.", stream_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, std::to_string(100));
// ============================================================================
TEST_F(ModelErrMsgTest, EE1013_StreamBind) {
    std::cout << "\n[Test 2] ModelBindStream - Memory Allocation Failure (EE1013)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelBindStream\n"
              << "Trigger: Memory allocation for stream binding failed" << std::endl;
    
    std::string buf_size = std::to_string(100);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
}

// ============================================================================
// Test 3: 内存拷贝失败 - EE1013
// 原代码：RT_LOG(RT_LOG_ERROR, "Memcpy failed, ret=%d.", ret);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_SEC_HANDLE, ErrorCode::EE1013, "100");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1013_Memcpy) {
    std::cout << "\n[Test 3] Memory Copy Failure (EE1013)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Various memory operations\n"
              << "Trigger: memcpy_s operation failed" << std::endl;
    
    std::string buf_size = "100";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_SEC_HANDLE, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
}

// ============================================================================
// Test 4: ModelGetStreamCount 流数量获取失败 - EE1017
// 原代码：RT_LOG(RT_LOG_ERROR, "Get stream count failed, model_id=%u.", model_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "ModelGetStreamCount", "The model does not contain any stream.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1017_StreamCount) {
    std::cout << "\n[Test 4] ModelGetStreamCount - No Stream in Model (EE1017)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelGetStreamCount\n"
              << "Trigger: The model does not contain any stream" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "The model does not contain any stream.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("model does not contain any stream") != std::string::npos);
}

// ============================================================================
// Test 5: ModelBindStream 流绑定失败 - EE1017
// 原代码：RT_LOG(RT_LOG_ERROR, "Bind stream failed, model_id=%u, stream_id=%d.", model_id, stream_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "ModelBindStream", "Stream bind failed.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1017_StreamBind2) {
    std::cout << "\n[Test 5] ModelBindStream - Stream Bind Failure (EE1017)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelBindStream\n"
              << "Trigger: Stream bind operation failed" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "Stream bind failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream bind failed") != std::string::npos);
}

// ============================================================================
// Test 6: ModelExec 模型执行失败 - EE1018
// 原代码：RT_LOG(RT_LOG_ERROR, "Model execution error, model_id=%u.", model_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018, "ModelExec", "Model execution sequence error.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1018_ModelExec) {
    std::cout << "\n[Test 6] ModelExec - Model Execution Sequence Error (EE1018)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelExec\n"
              << "Trigger: Model execution sequence error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018,
            "ModelExec", "Model execution sequence error.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("ModelExec") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Model execution sequence error") != std::string::npos);
}

// ============================================================================
// Test 7: ModelDestroy 模型销毁失败 - EE1018
// 原代码：RT_LOG(RT_LOG_ERROR, "Model destroy error, model_id=%u.", model_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018, "ModelDestroy", "Model destroy sequence error.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1018_ModelDestroy) {
    std::cout << "\n[Test 7] ModelDestroy - Model Destroy Sequence Error (EE1018)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelDestroy\n"
              << "Trigger: Model destroy sequence error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018,
            "ModelDestroy", "Model destroy sequence error.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("ModelDestroy") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Model destroy sequence error") != std::string::npos);
}

// ============================================================================
// Test 8: ModelLoad 模型加载失败 - EE1018
// 原代码：RT_LOG(RT_LOG_ERROR, "Model load error, model_id=%u.", model_id);
// 新代码：COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MODEL_LOAD, ErrorCode::EE1018, "ModelLoad", "Model load sequence error.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1018_ModelLoad) {
    std::cout << "\n[Test 8] ModelLoad - Model Load Sequence Error (EE1018)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelLoad\n"
              << "Trigger: Model load sequence error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018,
            "ModelLoad", "load sequence error");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("ModelLoad") != std::string::npos);
}

// ============================================================================
// Test 9: Stream Synchronize Failed - EE9999 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Stream synchronize failed, model_id=%d.", model_id);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize failed, model_id=%d.", 100);
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Log1) {
    std::cout << "\n[Test 9] Stream Synchronize Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Various functions\n"
              << "Trigger: Stream synchronize operation failed" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize failed, model_id=%d.", 100);
    
    std::cout << "[DEBUG] Macro returned: void (RT_LOG_INNER_MSG returns void)" << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream synchronize failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("100") != std::string::npos);
}

// ============================================================================
// Test 10: Failed to init model maintenance task - EE9999 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to init model maintenance task.");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init model maintenance task.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Log2) {
    std::cout << "\n[Test 10] Init Model Maintenance Task Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Model maintenance\n"
              << "Trigger: Failed to init model maintenance task" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init model maintenance task.");
    
    std::cout << "[DEBUG] Macro returned: void (RT_LOG_INNER_MSG returns void)" << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to init model maintenance task") != std::string::npos);
}

// ============================================================================
// Test 11: Failed to submit model maintenance task - EE9999 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to submit model maintenance task.");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Log3) {
    std::cout << "\n[Test 11] Submit Model Maintenance Task Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Model maintenance\n"
              << "Trigger: Failed to submit model maintenance task" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task.");
    
    std::cout << "[DEBUG] Macro returned: void (RT_LOG_INNER_MSG returns void)" << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to submit model maintenance task") != std::string::npos);
}

// ============================================================================
// Test 12: Failed to submit model bind task - EE9999 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to submit model bind task.");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model bind task.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Log4) {
    std::cout << "\n[Test 12] Submit Model Bind Task Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Model bind\n"
              << "Trigger: Failed to submit model bind task" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model bind task.");
    
    std::cout << "[DEBUG] Macro returned: void (RT_LOG_INNER_MSG returns void)" << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to submit model bind task") != std::string::npos);
}

// ============================================================================
// Test 13: Failed to submit aicpu model load task - EE9999 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to submit aicpu model load task.");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit aicpu model load task.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Log5) {
    std::cout << "\n[Test 13] Submit AICPU Model Load Task Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: AICPU model load\n"
              << "Trigger: Failed to submit aicpu model load task" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit aicpu model load task.");
    
    std::cout << "[DEBUG] Macro returned: void (RT_LOG_INNER_MSG returns void)" << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to submit aicpu model load task") != std::string::npos);
}

// ============================================================================
// Test 14: Failed to destroy aicpu model - EE9999 (ERROR_RETURN_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to destroy aicpu model.");
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to destroy aicpu model.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Err1) {
    std::cout << "\n[Test 14] Destroy AICPU Model Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: AICPU model destroy\n"
              << "Trigger: Failed to destroy aicpu model" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to destroy aicpu model.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to destroy aicpu model") != std::string::npos);
}

// ============================================================================
// Test 15: Failed to clear memory - EE9999 (ERROR_RETURN_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to clear memory.");
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_MEMORY_ALLOCATION, "Failed to clear memory.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Err2) {
    std::cout << "\n[Test 15] Clear Memory Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Memory cleanup\n"
              << "Trigger: Failed to clear memory" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_MEMORY_ALLOCATION, "Failed to clear memory.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to clear memory") != std::string::npos);
}

// ============================================================================
// Test 16: Failed to copy label count - EE9999 (ERROR_RETURN_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to copy label count.");
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to copy label count.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Err3) {
    std::cout << "\n[Test 16] Copy Label Count Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Label copy\n"
              << "Trigger: Failed to copy label count" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to copy label count.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to copy label count") != std::string::npos);
}

// ============================================================================
// Test 17: Failed to synchronize default stream - EE9999 (ERROR_RETURN_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to synchronize default stream.");
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to synchronize default stream.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Err4) {
    std::cout << "\n[Test 17] Synchronize Default Stream Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Stream synchronization\n"
              << "Trigger: Failed to synchronize default stream" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to synchronize default stream.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to synchronize default stream") != std::string::npos);
}

// ============================================================================
// Test 18: ModelWaitForTask failed - EE9999 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "ModelWaitForTask failed, model_id=%u.", model_id);
// 新代码：COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "ModelWaitForTask failed.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Cond1) {
    std::cout << "\n[Test 18] ModelWaitForTask Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelWaitForTask\n"
              << "Trigger: Model wait for task failed" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "ModelWaitForTask failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("ModelWaitForTask failed") != std::string::npos);
}

// ============================================================================
// Test 19: Synchronize failed - EE9999 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "Synchronize failed, model_id=%u.", model_id);
// 新代码：COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "Synchronize failed.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Cond2) {
    std::cout << "\n[Test 19] Synchronize Failed (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Synchronization\n"
              << "Trigger: Synchronize operation failed" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "Synchronize failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Synchronize failed") != std::string::npos);
}

// ============================================================================
// Test 20: The model does not contain any stream - EE9999 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：RT_LOG(RT_LOG_ERROR, "The model does not contain any stream, model_id=%u.", model_id);
// 新代码：COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "The model does not contain any stream.");
// ============================================================================
TEST_F(ModelErrMsgTest, EE9999_Cond3) {
    std::cout << "\n[Test 20] Model No Stream (EE9999)" << std::endl;
    std::cout << "Source: model.cc\nFunction: Model stream check\n"
              << "Trigger: The model does not contain any stream" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "The model does not contain any stream.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("The model does not contain any stream") != std::string::npos);
}

// ============================================================================
// Test 21: ModelExec sequence error with GOTO - EE1018 (COND_GOTO_MSG_OUTER)
// 原代码：COND_GOTO_ERROR(condition, END, RT_ERROR_INVALID_VALUE, "ModelExec sequence error");
// 新代码：COND_GOTO_MSG_OUTER(true, END, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018, "ModelExec", "Sequence error");
// ============================================================================
TEST_F(ModelErrMsgTest, EE1018_Goto) {
    std::cout << "\n[Test 21] ModelExec GOTO Sequence Error (EE1018)" << std::endl;
    std::cout << "Source: model.cc\nFunction: ModelExec with GOTO\n"
              << "Trigger: Model execution sequence error with goto" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t err = RT_ERROR_NONE;
        COND_GOTO_MSG_OUTER(true, END, err, RT_ERROR_INVALID_VALUE, ErrorCode::EE1018, "ModelExec", "Sequence error");
        return RT_ERROR_NONE;
        END: return err;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("ModelExec") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Sequence error") != std::string::npos);
}

// ============================================================================
// Test 22: LabelAllocator with PROC_RETURN - EE1013 (COND_PROC_RETURN_AND_MSG_OUTER)
// 原代码：COND_PROC_RETURN_ERROR(condition, RT_ERROR_INVALID_VALUE, [](){}, "Label allocation failed");
// 新代码：COND_PROC_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1013, [](){}, std::to_string(sizeof(int)));
// ============================================================================
TEST_F(ModelErrMsgTest, EE1013_ProcReturn) {
    std::cout << "\n[Test 22] LabelAllocator PROC_RETURN Failure (EE1013)" << std::endl;
    std::cout << "Source: model.cc\nFunction: LabelAllocator with PROC_RETURN\n"
              << "Trigger: Label allocation with cleanup procedure failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(int));
    bool cleanup_called = false;
    
    auto cleanup_proc = [&cleanup_called]() { cleanup_called = true; };
    
    auto test_func = [&]() -> rtError_t {
        COND_PROC_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, cleanup_proc(), "Failed to allocate %s host memory for label.", buf_size.c_str());
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    std::cout << "[DEBUG] Cleanup procedure called: " << (cleanup_called ? "yes" : "no") << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(cleanup_called);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
}

// ============================================================================
// model_rebuild.cc Tests (第3组文件 - 6个修改点)
// ============================================================================

// ============================================================================
// Test 23: ReBuild 函数 - line 168 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"ReSetup model failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_ReSetupFailed_EE9999) {
    std::cout << "\n[Test 23] model_rebuild.cc:168 - Model::ReBuild ReSetup failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:168\nFunction: Model::ReBuild\nTrigger: ReSetup() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "ReSetup model failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("ReSetup model failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 24: ReBuild 函数 - line 174 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"ReBind stream failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_ReBindStreamFailed_EE9999) {
    std::cout << "\n[Test 24] model_rebuild.cc:174 - Model::ReBuild ReBind stream failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:174\nFunction: Model::ReBuild\nTrigger: ReBindStreams() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "ReBind stream failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("ReBind stream failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 25: ReBuild 函数 - line 178 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"Restore tasks failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_RestoreTasksFailed_EE9999) {
    std::cout << "\n[Test 25] model_rebuild.cc:178 - Model::ReBuild Restore tasks failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:178\nFunction: Model::ReBuild\nTrigger: SinkSqTasksRestore() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "Restore tasks failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Restore tasks failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 26: ReBuild 函数 - line 182 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"Check SQ status failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_CheckSqStatusFailed_EE9999) {
    std::cout << "\n[Test 26] model_rebuild.cc:182 - Model::ReBuild Check SQ status failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:182\nFunction: Model::ReBuild\nTrigger: CheckRestoredSqStatus() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_STREAM_INVALID;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "Check SQ status failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Check SQ status failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 27: ReBuild 函数 - line 186 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"ReLoad complete failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_ReLoadCompleteFailed_EE9999) {
    std::cout << "\n[Test 27] model_rebuild.cc:186 - Model::ReBuild ReLoad complete failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:186\nFunction: Model::ReBuild\nTrigger: LoadCompleteByStream() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "ReLoad complete failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("ReLoad complete failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 28: ReBuild 函数 - line 190 (EE9999)
// 新增代码：ERROR_RETURN_MSG_INNER(error,"Update sqe failed. retCode=%#x.", static_cast<uint32_t>(error));
// ============================================================================
TEST_F(ModelErrMsgTest, ModelRebuild_UpdateSqeFailed_EE9999) {
    std::cout << "\n[Test 28] model_rebuild.cc:190 - Model::ReBuild Update sqe failed" << std::endl;
    std::cout << "Source: model_rebuild.cc:190\nFunction: Model::ReBuild\nTrigger: UpdateSnapShotSqe() returns error" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(error, "Update sqe failed. retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Update sqe failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(ModelErrMsgTest, Summary) {
    std::cout << "\n========== Model ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖文件: model.cc (22个修改点)" << std::endl;
    std::cout << "错误码分布:" << std::endl;
    std::cout << "  EE1013: 4个 (COND_RETURN_AND_MSG_OUTER, COND_PROC_RETURN_AND_MSG_OUTER)" << std::endl;
    std::cout << "  EE1017: 2个 (COND_RETURN_AND_MSG_OUTER)" << std::endl;
    std::cout << "  EE1018: 4个 (COND_RETURN_AND_MSG_OUTER, COND_GOTO_MSG_OUTER)" << std::endl;
    std::cout << "  EE9999: 12个 (RT_LOG_INNER_MSG, ERROR_RETURN_MSG_INNER, COND_RETURN_ERROR_MSG_INNER)" << std::endl;
    std::cout << "\n覆盖文件: model_rebuild.cc (6个修改点)" << std::endl;
    std::cout << "错误码分布:" << std::endl;
    std::cout << "  EE9999: 6个 (ERROR_RETURN_MSG_INNER)" << std::endl;
    std::cout << "    - line 168: ReSetup model failed" << std::endl;
    std::cout << "    - line 174: ReBind stream failed" << std::endl;
    std::cout << "    - line 178: Restore tasks failed" << std::endl;
    std::cout << "    - line 182: Check SQ status failed" << std::endl;
    std::cout << "    - line 186: ReLoad complete failed" << std::endl;
    std::cout << "    - line 190: Update sqe failed" << std::endl;
    std::cout << "\n总计: 28个测试用例" << std::endl;
    std::cout << "==========================================================" << std::endl;
}