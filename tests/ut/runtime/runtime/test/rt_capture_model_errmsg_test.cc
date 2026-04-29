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
 * ErrMsg UT 验证测试 - capture_model.cc 示例
 * 
 * 目的：验证 PR #1684 中 capture_model.cc 的 ErrMsg 整改效果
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

class CaptureModelErrMsgTest : public ::testing::Test {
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
// Test 1: UpdateNotifyId 函数 - line 458
// 原代码：COND_RETURN_ERROR((origCaptureStream == nullptr || ntf == nullptr), RT_ERROR_STREAM_NULL, "capture stream is null, model_id=%u.", Id_());
// 新代码：COND_RETURN_ERROR_MSG_INNER((origCaptureStream == nullptr || ntf == nullptr), RT_ERROR_STREAM_NULL, "Origin capture stream and end graph notify cannot be NULL pointers, model_id=%u.", Id_());
// ============================================================================
TEST_F(CaptureModelErrMsgTest, UpdateNotifyId_NullCaptureStream) {
    std::cout << "\n[Test 1] UpdateNotifyId - NULL Capture Stream" << std::endl;
    std::cout << "Source: capture_model.cc:458\nFunction: UpdateNotifyId\n"
              << "Trigger: origCaptureStream == nullptr || ntf == nullptr" << std::endl;
    
    uint32_t model_id = 123;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NULL,
            "Origin capture stream and end graph notify cannot be NULL pointers, model_id=%u.", model_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NULL);
    EXPECT_TRUE(err_msg.find("Origin capture stream and end graph notify cannot be NULL pointers") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: BuildSqCq 函数 - line 484
// 原代码：COND_RETURN_ERROR(streamNum == 0U, RT_ERROR_INVALID_VALUE, "stream num is 0, model_id=%u.", Id_());
// 新代码：COND_RETURN_ERROR_MSG_INNER(streamNum == 0U, RT_ERROR_INVALID_VALUE, "Stream number cannot be 0, model_id=%u.", Id_());
// ============================================================================
TEST_F(CaptureModelErrMsgTest, BuildSqCq_ZeroStreamNumber) {
    std::cout << "\n[Test 2] BuildSqCq - Stream Number = 0" << std::endl;
    std::cout << "Source: capture_model.cc:484\nFunction: BuildSqCq\n"
              << "Trigger: StreamList_().size() == 0" << std::endl;
    
    uint32_t model_id = 456;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "Stream number cannot be 0, model_id=%u.", model_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("Stream number cannot be 0") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 3: BuildSqCq 函数 - line 489
// 原代码：COND_RETURN_ERROR((origCaptureStream == nullptr), RT_ERROR_STREAM_NULL, "capture stream is null, model_id=%u.", Id_());
// 新代码：COND_RETURN_ERROR_MSG_INNER((origCaptureStream == nullptr), RT_ERROR_STREAM_NULL, "Original capture stream is a NULL pointer, model_id=%u.", Id_());
// ============================================================================
TEST_F(CaptureModelErrMsgTest, BuildSqCq_NullOriginalCaptureStream) {
    std::cout << "\n[Test 3] BuildSqCq - NULL Original Capture Stream" << std::endl;
    std::cout << "Source: capture_model.cc:489\nFunction: BuildSqCq\n"
              << "Trigger: GetOriginalCaptureStream() == nullptr" << std::endl;
    
    uint32_t model_id = 789;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NULL,
            "Original capture stream is a NULL pointer, model_id=%u.", model_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NULL);
    EXPECT_TRUE(err_msg.find("Original capture stream is a NULL pointer") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 4: BuildSqCq 函数 - line 511 (EE1013)
// 原代码：COND_RETURN_ERROR(sqCqArray_ == nullptr, RT_ERROR_STREAM_NEW, "new sq cq array failed, sqNum=%u", streamNum);
// 新代码：COND_RETURN_AND_MSG_OUTER(sqCqArray_ == nullptr, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_string(sizeof(rtDeviceSqCqInfo_t) * streamNum));
// ============================================================================
TEST_F(CaptureModelErrMsgTest, BuildSqCq_MemoryAllocationFailure_EE1013) {
    std::cout << "\n[Test 4] BuildSqCq - Memory Allocation Failure (EE1013)" << std::endl;
    std::cout << "Source: capture_model.cc:511\nFunction: BuildSqCq\n"
              << "Trigger: new (std::nothrow) rtDeviceSqCqInfo_t[streamNum] returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(uint64_t) * 10);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NEW);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 5: BindSqCq 函数 - line 626
// 原代码：COND_RETURN_ERROR((sqCqNum_ != streamNum), RT_ERROR_INVALID_VALUE, "sq num is not equal to stream num, sq num=%u, stream num=%u", sqCqNum_, streamNum);
// 新代码：COND_RETURN_ERROR_MSG_INNER((sqCqNum_ != streamNum), RT_ERROR_INVALID_VALUE, "SQ/CQ numbers must be equal to stream numbers, sq num=%u, stream num=%u.", sqCqNum_, streamNum);
// ============================================================================
TEST_F(CaptureModelErrMsgTest, BindSqCq_SqCqNumMismatch) {
    std::cout << "\n[Test 5] BindSqCq - SQ/CQ Number Mismatch" << std::endl;
    std::cout << "Source: capture_model.cc:626\nFunction: BindSqCq\n"
              << "Trigger: sqCqNum_ != StreamList_().size()" << std::endl;
    
    uint32_t sq_num = 5;
    uint32_t stream_num = 3;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER((sq_num != stream_num), RT_ERROR_INVALID_VALUE,
            "SQ/CQ numbers must be equal to stream numbers, sq num=%u, stream num=%u.", sq_num, stream_num);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("SQ/CQ numbers must be equal to stream numbers") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 6: BindSqCq 函数 - line 631 (EE1013)
// 原代码：COND_RETURN_ERROR(switchInfo_ == nullptr, RT_ERROR_STREAM_NEW, "new sq switch info failed, sqNum=%u", sqCqNum_);
// 新代码：COND_RETURN_AND_MSG_OUTER(switchInfo_ == nullptr, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_string(sizeof(sq_switch_stream_info) * sqCqNum_));
// ============================================================================
TEST_F(CaptureModelErrMsgTest, BindSqCq_SwitchInfoAllocationFailure_EE1013) {
    std::cout << "\n[Test 6] BindSqCq - Switch Info Allocation Failure (EE1013)" << std::endl;
    std::cout << "Source: capture_model.cc:631\nFunction: BindSqCq\n"
              << "Trigger: new (std::nothrow) sq_switch_stream_info[sqCqNum_] returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(uint64_t) * 20);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NEW);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 7: UpdateStreamActiveTaskFuncCallMem 函数 - line 719 (EE9999)
// 原代码：RT_LOG(RT_LOG_ERROR, "task is nullptr, device_id=%u, model_id=%u.", Context_()->Device_()->Id_(), Id_());
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Task cannot be a NULL pointer, device_id=%u, model_id=%u.", Context_()->Device_()->Id_(), Id_());
// ============================================================================
TEST_F(CaptureModelErrMsgTest, UpdateStreamActiveTaskFuncCallMem_NullTask) {
    std::cout << "\n[Test 7] UpdateStreamActiveTaskFuncCallMem - NULL Task (EE9999)" << std::endl;
    std::cout << "Source: capture_model.cc:719\nFunction: UpdateStreamActiveTaskFuncCallMem\n"
              << "Trigger: task == nullptr in streamActiveTaskList_" << std::endl;
    
    uint32_t device_id = 0;
    uint32_t model_id = 123;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Task cannot be a NULL pointer, device_id=%u, model_id=%u.", 
                     device_id, model_id);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Task cannot be a NULL pointer") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 8: SetShapeInfo 函数 - line 831 (EE1013)
// 原代码：RT_LOG(RT_LOG_ERROR, "New memory failed, stream_id=%d, task_id=%u.", stm->Id_(), taskId);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(totalSize));
// ============================================================================
TEST_F(CaptureModelErrMsgTest, SetShapeInfo_MemoryAllocationFailure_EE1013) {
    std::cout << "\n[Test 8] SetShapeInfo - Memory Allocation Failure (EE1013)" << std::endl;
    std::cout << "Source: capture_model.cc:831\nFunction: SetShapeInfo\n"
              << "Trigger: std::make_unique<uint8_t []>(totalSize) returns nullptr" << std::endl;
    
    size_t totalSize = 1024;
    std::string buf_size = std::to_string(totalSize);
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 9: SetShapeInfo 函数 - line 851 (memcpy_s 失败)
// 原代码：RT_LOG(RT_LOG_ERROR, "Memcpy header failed, err=%d", err);
// 新代码：COND_RETURN_ERROR_MSG_INNER(err != EOK, RT_ERROR_SEC_HANDLE, "Failed to call memcpy_s to copy header, dest=%p, dest_max=%u, src=%p, count=%u, retCode=%d.", ...);
// ============================================================================
TEST_F(CaptureModelErrMsgTest, SetShapeInfo_MemcpyHeaderFailure) {
    std::cout << "\n[Test 9] SetShapeInfo - Memcpy Header Failure" << std::endl;
    std::cout << "Source: capture_model.cc:851\nFunction: SetShapeInfo\n"
              << "Trigger: memcpy_s returns error" << std::endl;
    
    void *dest = nullptr;
    uint32_t dest_max = 64;
    void *src = nullptr;
    uint32_t count = 64;
    int errCode = EINVAL;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(errCode != EOK, RT_ERROR_SEC_HANDLE,
            "Failed to call memcpy_s to copy header, dest=%p, dest_max=%u, src=%p, count=%u, retCode=%d.",
            dest, dest_max, src, count, errCode);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("Failed to call memcpy_s to copy header") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 10: SetShapeInfo 函数 - line 857 (memcpy_s 失败)
// 原代码：RT_LOG(RT_LOG_ERROR, "Memcpy shapeInfo data failed, ...");
// 新代码：COND_RETURN_ERROR_MSG_INNER(err != EOK, RT_ERROR_SEC_HANDLE, "Failed to call memcpy_s to copy shapeInfo data, ...");
// ============================================================================
TEST_F(CaptureModelErrMsgTest, SetShapeInfo_MemcpyShapeInfoFailure) {
    std::cout << "\n[Test 10] SetShapeInfo - Memcpy ShapeInfo Failure" << std::endl;
    std::cout << "Source: capture_model.cc:857\nFunction: SetShapeInfo\n"
              << "Trigger: memcpy_s returns error" << std::endl;
    
    void *dest = nullptr;
    size_t dest_max = 100;
    void *src = nullptr;
    size_t count = 100;
    int errCode = ERANGE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(errCode != EOK, RT_ERROR_SEC_HANDLE,
            "Failed to call memcpy_s to copy shapeInfo data, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
            dest, dest_max, src, count, errCode);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("Failed to call memcpy_s to copy shapeInfo data") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 11: CacheLastTaskOpInfo 函数 - line 888 (EE1018)
// 原代码：RT_LOG(RT_LOG_ERROR, "Cache op info switch is off, model_id=%u, stream_id=%d.", Id_(), stm->Id_());
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtCacheLastTaskOpInfo", "The operator information cache function is not enabled...");
// ============================================================================
TEST_F(CaptureModelErrMsgTest, CacheLastTaskOpInfo_CacheNotEnabled_EE1018) {
    std::cout << "\n[Test 11] CacheLastTaskOpInfo - Cache Not Enabled (EE1018)" << std::endl;
    std::cout << "Source: capture_model.cc:888\nFunction: CacheLastTaskOpInfo\n"
              << "Trigger: GetModelCacheOpInfoSwitch() == 0U" << std::endl;
    
    std::string func_name = "rtCacheLastTaskOpInfo";
    std::string reason = "The operator information cache function is not enabled. "
                         "Call the rtSetStreamAttribute API to enable the operator information cache function first.";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, func_name, reason);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("rtCacheLastTaskOpInfo") != std::string::npos);
    EXPECT_TRUE(err_msg.find("operator information cache function") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(CaptureModelErrMsgTest, Summary) {
    std::cout << "\n========== Capture Model ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖的函数和修改点：" << std::endl;
    std::cout << "1. UpdateNotifyId (line 458) - EE9999" << std::endl;
    std::cout << "2. BuildSqCq (line 484) - EE9999" << std::endl;
    std::cout << "3. BuildSqCq (line 489) - EE9999" << std::endl;
    std::cout << "4. BuildSqCq (line 511) - EE1013" << std::endl;
    std::cout << "5. BindSqCq (line 626) - EE9999" << std::endl;
    std::cout << "6. BindSqCq (line 631) - EE1013" << std::endl;
    std::cout << "7. UpdateStreamActiveTaskFuncCallMem (line 719) - EE9999" << std::endl;
    std::cout << "8. SetShapeInfo (line 831) - EE1013" << std::endl;
    std::cout << "9. SetShapeInfo (line 851) - EE9999" << std::endl;
    std::cout << "10. SetShapeInfo (line 857) - EE9999" << std::endl;
    std::cout << "11. CacheLastTaskOpInfo (line 888) - EE1018" << std::endl;
    std::cout << "==========================================================" << std::endl;
}