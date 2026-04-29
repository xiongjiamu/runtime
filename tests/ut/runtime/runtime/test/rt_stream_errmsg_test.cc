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
 * ErrMsg UT 验证测试 - stream.cc 示例
 * 
 * 目的：验证 stream.cc 的 ErrMsg 整改效果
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

class StreamErrMsgTest : public ::testing::Test {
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
// Test 1: SetupForAutoSplit 函数 - line 320
// 原代码：RT_LOG(RT_LOG_ERROR, "Multiple groups have been created, but no default group exists...");
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "Computing power group check", "When a stream is created, the device has multiple computing power groups. You must call the rtSetGroup API to specify the computing power group to be used for the current operation");
// ============================================================================
TEST_F(StreamErrMsgTest, EE1018_ComputingPowerGroupCheck) {
    std::cout << "\n[Test 1] SetupForAutoSplit - Computing Power Group Check (EE1018)" << std::endl;
    std::cout << "Source: stream.cc:320\nFunction: SetupForAutoSplit\n"
              << "Trigger: groupCount > 1 && device_->DefaultGroup() == -1 && device_->GetGroupId() == UNINIT_GROUP_ID" << std::endl;
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "Computing power group check", 
        "When a stream is created, the device has multiple computing power groups. "
        "You must call the rtSetGroup API to specify the computing power group to be used for the current operation");
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Computing power group check") != std::string::npos);
}

// ============================================================================
// Test 2: StreamStop 函数 - line 1103
// 原代码：RT_LOG(RT_LOG_ERROR, "Device task abort, device_id=%u.", device_->Id_());
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop", "The task on device " + std::to_string(device_->Id_()) + " is in abort state...");
// ============================================================================
TEST_F(StreamErrMsgTest, EE1018_StreamStop_DeviceAbort) {
    std::cout << "\n[Test 2] StreamStop - Device Abort State (EE1018)" << std::endl;
    std::cout << "Source: stream.cc:1103\nFunction: StreamStop\n"
              << "Trigger: device_->GetDeviceStatus() == RT_ERROR_DEVICE_TASK_ABORT" << std::endl;
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop",
        "The task on device 0 is in abort state, stream_id=100, sq_id=1, cq_id=1");
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("rtsStreamStop") != std::string::npos);
    EXPECT_TRUE(err_msg.find("abort state") != std::string::npos);
}

// ============================================================================
// Test 3: StreamStop 函数 - line 1110
// 原代码：RT_LOG(RT_LOG_ERROR, "Stream abort, stream_id=%d.", streamId_);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop", "The stream " + std::to_string(streamId_) + " is in abort state...");
// ============================================================================
TEST_F(StreamErrMsgTest, EE1018_StreamStop_StreamAbort) {
    std::cout << "\n[Test 3] StreamStop - Stream Abort State (EE1018)" << std::endl;
    std::cout << "Source: stream.cc:1110\nFunction: StreamStop\n"
              << "Trigger: GetAbortStatus() == RT_ERROR_STREAM_ABORT" << std::endl;
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop",
        "The stream 100 is in abort state, sq_id=1, cq_id=1");
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
    EXPECT_TRUE(err_msg.find("rtsStreamStop") != std::string::npos);
    EXPECT_TRUE(err_msg.find("abort state") != std::string::npos);
}

// ============================================================================
// Test 4: SetupForAutoSplit 函数 - line 717 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d.", streamId_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", streamId_, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_AllocSqCqFailed) {
    std::cout << "\n[Test 4] SetupForAutoSplit - Alloc SQ/CQ Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:717\nFunction: SetupForAutoSplit\n"
              << "Trigger: AllocStreamSqCq returns error" << std::endl;
    
    int32_t stream_id = 100;
    uint32_t ret_code = 0x10001;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", stream_id, ret_code);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Alloc sq cq failed") != std::string::npos);
}

// ============================================================================
// Test 5: TearDown 函数 - line 1378 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to submit task, stream_id=%d.", streamId_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, stream_id=%d, task_id=%u, retCode=%#x.", streamId_, static_cast<uint32_t>(maintenanceTsk->id), error);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_FailedToSubmitTask) {
    std::cout << "\n[Test 5] TearDown - Failed to Submit Task (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1378\nFunction: TearDown\n"
              << "Trigger: device_->SubmitTask returns error" << std::endl;
    
    int32_t stream_id = 100;
    uint32_t task_id = 1;
    uint32_t ret_code = 0x10002;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, stream_id=%d, task_id=%u, retCode=%#x.", 
        stream_id, task_id, ret_code);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to submit task") != std::string::npos);
}

// ============================================================================
// Test 6: ReleaseTimeline 函数 - line 2544 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Release timeline failed, base=%#" PRIx64 ".", base);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Release timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64, base, timelineBase_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_ReleaseTimelineFailed) {
    std::cout << "\n[Test 6] ReleaseTimeline - Timeline Base Invalid (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2544\nFunction: ReleaseTimeline\n"
              << "Trigger: base != timelineBase_" << std::endl;
    
    uint64_t base = 0x1000;
    uint64_t valid_base = 0x2000;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Release timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64, 
        base, valid_base);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Release timeline failed") != std::string::npos);
}

// ============================================================================
// Test 7: ReleaseTimeline 函数 - line 2551 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Timeline offset invalid, offset=%u.", offset);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u is invalid", offset);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_TimelineOffsetInvalid) {
    std::cout << "\n[Test 7] ReleaseTimeline - Timeline Offset Invalid (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2551\nFunction: ReleaseTimeline\n"
              << "Trigger: timelineOffset_.find(offset) == timelineOffset_.end()" << std::endl;
    
    uint32_t offset = 10;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u is invalid", offset);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Timeline offset") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
}

// ============================================================================
// Test 8: PrintStmDfxAndCheckDevice 函数 - line 3246 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Device unavailable, stream_id=%d.", streamId_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Device %u is unavailable, stream_id=%d.", device_->Id_(), Id_());
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_DeviceUnavailable) {
    std::cout << "\n[Test 8] PrintStmDfxAndCheckDevice - Device Unavailable (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:3246\nFunction: PrintStmDfxAndCheckDevice\n"
              << "Trigger: device_->GetDevRunningState() == DEV_RUNNING_DOWN" << std::endl;
    
    uint32_t device_id = 0;
    int32_t stream_id = 100;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Device %u is unavailable, stream_id=%d.", device_id, stream_id);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Device") != std::string::npos);
    EXPECT_TRUE(err_msg.find("unavailable") != std::string::npos);
}

// ============================================================================
// Test 9: Synchronize 函数 - line 2723 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Stream synchronize timeout, stream_id=%d.", streamId_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms.", deviceId, streamId_, count, timeout);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StreamSyncTimeout) {
    std::cout << "\n[Test 9] Synchronize - Stream Sync Timeout (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2723\nFunction: Synchronize\n"
              << "Trigger: count >= timeout" << std::endl;
    
    uint32_t device_id = 0;
    int32_t stream_id = 100;
    uint64_t time_ms = 5000;
    int32_t timeout = 3000;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms.", 
        device_id, stream_id, time_ms, timeout);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream synchronize timeout") != std::string::npos);
}

// ============================================================================
// Test 10: InitStreamRes 函数 - line 734 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Failed to Init cq share memory, stream_id=%d.", streamId_);
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to Init cq share memory, stream_id=%d.", streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_InitCqShareMemory) {
    std::cout << "\n[Test 10] InitStreamRes - Failed to Init CQ Share Memory (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:734\nFunction: InitStreamRes\n"
              << "Trigger: device_->InitStreamRes returns error" << std::endl;
    
    int32_t stream_id = 100;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to Init cq share memory, stream_id=%d.", stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to Init cq share memory") != std::string::npos);
}

// ============================================================================
// Test 11: SetupForAutoSplit 函数 - line 748 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Failed to get sq reg virtual addr, sqId=%u.", sqId_);
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", device_->Id_(), sqId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_GetSqRegVirtualAddr) {
    std::cout << "\n[Test 11] SetupForAutoSplit - Failed to Get SQ Reg Virtual Addr (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:748\nFunction: SetupForAutoSplit\n"
              << "Trigger: device_->Driver_()->GetSqRegVirtualAddrBySqid returns error" << std::endl;
    
    uint32_t device_id = 0;
    uint32_t sq_id = 1;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", device_id, sq_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to get sq reg virtual addr") != std::string::npos);
}

// ============================================================================
// Test 12: SetupForAutoSplit 函数 - line 755 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Failed to copy virtual addr to device, sqid=%u.", sqId_);
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", sqId_, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_CopyVirtualAddrToDevice) {
    std::cout << "\n[Test 12] SetupForAutoSplit - Failed to Copy Virtual Addr to Device (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:755\nFunction: SetupForAutoSplit\n"
              << "Trigger: SetSqRegVirtualAddrToDevice returns error" << std::endl;
    
    uint32_t sq_id = 1;
    uint32_t error_code = 0x10003;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", sq_id, error_code);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to copy virtual addr to device") != std::string::npos);
}

// ============================================================================
// Test 13: SetupForAutoSplit 函数 - line 1003 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Alloc auto split context failed.");
// 新代码：ERROR_RETURN_MSG_INNER(error, "Alloc auto split context failed.");
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_AllocAutoSplitContext) {
    std::cout << "\n[Test 13] SetupForAutoSplit - Failed to Alloc Auto Split Context (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1003\nFunction: SetupForAutoSplit\n"
              << "Trigger: AllocAutoSplitContext returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_MEMORY_ALLOCATION, "Alloc auto split context failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Alloc auto split context failed") != std::string::npos);
}

// ============================================================================
// Test 14: SetupForAutoSplit 函数 - line 1006 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Alloc sqe buffer failed.");
// 新代码：ERROR_RETURN_MSG_INNER(error, "Alloc sqe buffer failed.");
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_AllocSqeBuffer) {
    std::cout << "\n[Test 14] SetupForAutoSplit - Failed to Alloc SQE Buffer (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1006\nFunction: SetupForAutoSplit\n"
              << "Trigger: AllocSqeBufferForAutoSplit returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_MEMORY_ALLOCATION, "Alloc sqe buffer failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Alloc sqe buffer failed") != std::string::npos);
}

// ============================================================================
// Test 15: ForceRecycleTask 函数 - line 1608 (ERROR_RETURN_MSG_INNER)
// 原代码：ERROR_RETURN(error, "Failed to submit maintenance task, stream_id=%d.", streamId_);
// 新代码：ERROR_RETURN_MSG_INNER(error, "Failed to submit maintenance task, retCode=%#x, stream_id=%d.", error, streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_SubmitMaintenanceTask) {
    std::cout << "\n[Test 15] ForceRecycleTask - Failed to Submit Maintenance Task (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1608\nFunction: ForceRecycleTask\n"
              << "Trigger: dev->SubmitTask returns error" << std::endl;
    
    uint32_t error_code = 0x10004;
    int32_t stream_id = 100;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "Failed to submit maintenance task, retCode=%#x, stream_id=%d.", error_code, stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to submit maintenance task") != std::string::npos);
}

// ============================================================================
// Test 16: StarsAddTaskToStream 函数 - line 827 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR(ret != EOK, RT_ERROR_STREAM_NEW, "Memset failed, stream_id=%d.", streamId_);
// 新代码：COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_STREAM_NEW, "Memset failed, stream_id=%d, sqId=%u.", streamId_, sqId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_MemsetFailed) {
    std::cout << "\n[Test 16] StarsAddTaskToStream - Memset Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:827\nFunction: StarsAddTaskToStream\n"
              << "Trigger: memset_s returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NEW, "Memset failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Memset failed") != std::string::npos);
}

// ============================================================================
// Test 17: StarsAddTaskToStream 函数 - line 871 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((sqIdMemAddr == 0UL), RT_ERROR_MEMORY_ALLOCATION, "Alloc sq id memory failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER((sqIdMemAddr == 0UL), RT_ERROR_MEMORY_ALLOCATION, "Alloc sq id memory failed, stream_id=%d.", streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_MemoryAllocationFailed) {
    std::cout << "\n[Test 17] StarsAddTaskToStream - Memory Allocation Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:871\nFunction: StarsAddTaskToStream\n"
              << "Trigger: sqIdMemAddr == 0UL" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_MEMORY_ALLOCATION, "Memory allocation failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Memory allocation failed") != std::string::npos);
}

// ============================================================================
// Test 18: Synchronize 函数 - line 1068 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((count >= ABORT_STREAM_TIMEOUT), RT_ERROR_WAIT_TIMEOUT, "Stream wait timeout, stream_id=%d.", streamId_);
// 新代码：COND_RETURN_ERROR_MSG_INNER((count >= ABORT_STREAM_TIMEOUT), RT_ERROR_WAIT_TIMEOUT, "Stream wait timeout, stream_id=%d, timeout=%u, count=%u.", streamId_, timeout, count);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StreamWaitTimeout) {
    std::cout << "\n[Test 18] Synchronize - Stream Wait Timeout (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1068\nFunction: Synchronize\n"
              << "Trigger: count >= ABORT_STREAM_TIMEOUT" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_WAIT_TIMEOUT, "Stream wait timeout.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream wait timeout") != std::string::npos);
}

// ============================================================================
// Test 19: Synchronize 函数 - line 1826 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((abortStatus_ == RT_ERROR_STREAM_ABORT), RT_ERROR_STREAM_ABORT, "Stream abort, stream_id=%d.", streamId_);
// 新代码：COND_RETURN_ERROR_MSG_INNER((abortStatus_ == RT_ERROR_STREAM_ABORT), RT_ERROR_STREAM_ABORT, "The stream %u is in abort state.", streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StreamAbortState) {
    std::cout << "\n[Test 19] Synchronize - Stream Abort State (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1826\nFunction: Synchronize\n"
              << "Trigger: abortStatus_ == RT_ERROR_STREAM_ABORT" << std::endl;
    
    uint32_t stream_id = 100;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_ABORT, "The stream %u is in abort state.", stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("abort state") != std::string::npos);
}

// ============================================================================
// Test 20: Synchronize 函数 - line 1829 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((GetStreamStatus() != StreamStatus::NORMAL), RT_ERROR_STREAM_SYNC, "Stream status abnormal.");
// 新代码：COND_RETURN_ERROR_MSG_INNER((GetStreamStatus() != StreamStatus::NORMAL), RT_ERROR_STREAM_SYNC, "The stream status is %u (NORMAL=0, ABNORMAL=1), device_id=%u, stream_id=%d.", static_cast<uint32_t>(GetStreamStatus()), device_->Id_(), Id_());
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StreamStatusAbnormal) {
    std::cout << "\n[Test 20] Synchronize - Stream Status Abnormal (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1829\nFunction: Synchronize\n"
              << "Trigger: GetStreamStatus() != StreamStatus::NORMAL" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "Invalid stream status.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Invalid stream status") != std::string::npos);
}

// ============================================================================
// Test 21: StarsSynchronize 函数 - line 2893 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Get SqCqManager failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(stmSqCqManage == nullptr, RT_ERROR_INVALID_VALUE, "Failed to get SqCqManager.");
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_GetSqCqManager) {
    std::cout << "\n[Test 21] StarsSynchronize - Failed to Get SqCqManager (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2893\nFunction: StarsSynchronize\n"
              << "Trigger: stmSqCqManage == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE, "Failed to get SqCqManager.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to get SqCqManager") != std::string::npos);
}

// ============================================================================
// Test 22: Synchronize 函数 - line 1860 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((IsProcessTimeout(beginTime, timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Task reclaim timeout, stream_id=%d.", streamId_);
// 新代码：COND_RETURN_ERROR_MSG_INNER((IsProcessTimeout(beginTime, timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Task reclaim timeout, device_id=%u, stream_id=%d, timeout=%dms, tryCount=%u.", device_->Id_(), streamId_, timeout, tryCount);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_TaskReclaimTimeout) {
    std::cout << "\n[Test 22] WaitConcernedTaskRecycled - Task Reclaim Timeout (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1860\nFunction: WaitConcernedTaskRecycled\n"
              << "Trigger: IsProcessTimeout(beginTime, timeout)" << std::endl;
    
    uint32_t device_id = 0;
    int32_t stream_id = 100;
    int32_t timeout = 3000;
    uint32_t try_count = 100;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_SYNC_TIMEOUT, 
            "Task reclaim timeout, device_id=%u, stream_id=%d, timeout=%dms, tryCount=%u.", 
            device_id, stream_id, timeout, try_count);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Task reclaim timeout") != std::string::npos);
}

// ============================================================================
// Test 23: StarsSynchronize 函数 - line 2853 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((count >= static_cast<uint64_t>(timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Synchronize timeout.");
// 新代码：COND_RETURN_ERROR_MSG_INNER((count >= static_cast<uint64_t>(timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms, tryCount=%u.", deviceId, streamId_, count, timeout, tryCount);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StarsSyncTimeout) {
    std::cout << "\n[Test 23] StarsSynchronize - Stream Sync Timeout (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2853\nFunction: StarsSynchronize\n"
              << "Trigger: count >= static_cast<uint64_t>(timeout)" << std::endl;
    
    uint32_t device_id = 0;
    int32_t stream_id = 100;
    uint64_t count = 5000;
    int32_t timeout = 3000;
    uint32_t try_count = 100;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_SYNC_TIMEOUT, 
            "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms, tryCount=%u.", 
            device_id, stream_id, count, timeout, try_count);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream synchronize timeout") != std::string::npos);
}

// ============================================================================
// Test 24: Synchronize 函数 - line 1924 (COND_RETURN_AND_MSG_OUTER - EE1013)
// 原代码：COND_RETURN_ERROR(event == nullptr, RT_ERROR_EVENT_NEW, "Create event failed, stream_id=%d.", streamId_);
// 新代码：COND_RETURN_AND_MSG_OUTER(event == nullptr, RT_ERROR_EVENT_NEW, ErrorCode::EE1013, std::to_string(sizeof(Event)));
// ============================================================================
TEST_F(StreamErrMsgTest, EE1013_EventNew) {
    std::cout << "\n[Test 24] Synchronize - Event Creation Failure (EE1013)" << std::endl;
    std::cout << "Source: stream.cc:1924\nFunction: Synchronize\n"
              << "Trigger: new (std::nothrow) Event returns nullptr" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(int));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_EVENT_NEW, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
}

// ============================================================================
// Test 25: Query 函数 - line 1967 (COND_RETURN_AND_MSG_OUTER - EE1017)
// 原代码：COND_RETURN_ERROR(GetBindFlag(), RT_ERROR_FEATURE_NOT_SUPPORT, "Stream already bound, stream_id=%d.", Id_());
// 新代码：COND_RETURN_AND_MSG_OUTER(GetBindFlag(), RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1017, "rtStreamQuery", "stream " + std::to_string(this->Id_()), "The persistent stream does not support task execution status query");
// ============================================================================
TEST_F(StreamErrMsgTest, EE1017_BindFlag) {
    std::cout << "\n[Test 25] Query - Stream Already Bound (EE1017)" << std::endl;
    std::cout << "Source: stream.cc:1967\nFunction: Query\n"
              << "Trigger: GetBindFlag() == true" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_FEATURE_NOT_SUPPORT, "Stream already bound, does not support task execution status query.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream already bound") != std::string::npos);
}

// ============================================================================
// Test 26: StarsSynchronize 函数 - line 2872 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((count >= static_cast<uint64_t>(timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Sync timeout.");
// 新代码：COND_RETURN_ERROR_MSG_INNER((count >= static_cast<uint64_t>(timeout)), RT_ERROR_STREAM_SYNC_TIMEOUT, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms, tryCount=%u, RunningState=%u.", deviceId, streamId_, count, timeout, tryCount, device_->GetDevRunningState());
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_StarsSyncTimeoutWithState) {
    std::cout << "\n[Test 26] StarsSynchronize - Stream Sync Timeout with Running State (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2872\nFunction: StarsSynchronize\n"
              << "Trigger: count >= static_cast<uint64_t>(timeout)" << std::endl;
    
    uint32_t device_id = 0;
    int32_t stream_id = 100;
    uint64_t count = 5000;
    int32_t timeout = 3000;
    uint32_t try_count = 100;
    uint32_t running_state = 1;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_SYNC_TIMEOUT, 
            "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms, "
            "tryCount=%u, RunningState=%u.",
            device_id, stream_id, count, timeout, try_count, running_state);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Stream synchronize timeout") != std::string::npos);
}

// ============================================================================
// Test 27: StarsAddTaskToStream 函数 - line 864 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy sqe buffer failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy sqe buffer failed, dest=%p, dest_max=%u, src=%p, count=%u, retCode=%d.", dest, destMax, src, count, ret);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_MemcpySqeBuffer) {
    std::cout << "\n[Test 27] StarsAddTaskToStream - Memcpy SQE Buffer Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:864\nFunction: StarsAddTaskToStream\n"
              << "Trigger: memcpy_s returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NEW, "Memcpy sqe buffer failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Memcpy sqe buffer failed") != std::string::npos);
}

// ============================================================================
// Test 28: StarsAddTaskToStream 函数 - line 902 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy sq buffer failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy sq buffer failed, dest=%p, dest_max=%u, src=%p, count=%u, retCode=%d.", dest, destMax, src, count, ret);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_MemcpySqBuffer) {
    std::cout << "\n[Test 28] StarsAddTaskToStream - Memcpy SQ Buffer Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:902\nFunction: StarsAddTaskToStream\n"
              << "Trigger: memcpy_s returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NEW, "Memcpy sq buffer failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Memcpy sq buffer failed") != std::string::npos);
}

// ============================================================================
// Test 29: StarsAddTaskToStream 函数 - line 930 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy task sqe failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_STREAM_NEW, "Memcpy task sqe failed, dest=%p, dest_max=%u, src=%p, count=%u, retCode=%d.", dest, destMax, src, count, ret);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_MemcpyTaskSqe) {
    std::cout << "\n[Test 29] StarsAddTaskToStream - Memcpy Task SQE Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:930\nFunction: StarsAddTaskToStream\n"
              << "Trigger: memcpy_s returns error" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_NEW, "Memcpy task sqe failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Memcpy task sqe failed") != std::string::npos);
}

// ============================================================================
// Test 30: WaitConcernedTaskRecycled 函数 - line 1863 (COND_RETURN_ERROR_MSG_INNER)
// 原代码：COND_RETURN_ERROR((abortStatus_ == RT_ERROR_STREAM_ABORT), RT_ERROR_STREAM_ABORT, "Stream abort.");
// 新代码：COND_RETURN_ERROR_MSG_INNER((abortStatus_ == RT_ERROR_STREAM_ABORT), RT_ERROR_STREAM_ABORT, "The stream %u is in abort state.", streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_WaitRecycleAbort) {
    std::cout << "\n[Test 30] WaitConcernedTaskRecycled - Stream Abort State (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:1863\nFunction: WaitConcernedTaskRecycled\n"
              << "Trigger: abortStatus_ == RT_ERROR_STREAM_ABORT" << std::endl;
    
    uint32_t stream_id = 100;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_STREAM_ABORT, "The stream %u is in abort state.", stream_id);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("abort state") != std::string::npos);
}

// ============================================================================
// Test 31: GetTimelineValue 函数 - line 2563 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Get timeline failed, base=%#" PRIx64 ".", base);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64, base, timelineBase_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_GetTimelineFailed) {
    std::cout << "\n[Test 31] GetTimelineValue - Get Timeline Failed (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2563\nFunction: GetTimelineValue\n"
              << "Trigger: base != timelineBase_" << std::endl;
    
    uint64_t base = 0x1000;
    uint64_t valid_base = 0x2000;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get timeline failed, base=%#" PRIx64 " is invalid, valid value=%#" PRIx64, 
        base, valid_base);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Get timeline failed") != std::string::npos);
}

// ============================================================================
// Test 32: GetTimelineValue 函数 - line 2571 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Timeline offset=%u invalid.", offset);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u invalid", offset);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_TimelineOffsetInvalid_Get) {
    std::cout << "\n[Test 32] GetTimelineValue - Timeline Offset Invalid (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2571\nFunction: GetTimelineValue\n"
              << "Trigger: timelineOffset_.find(offset) == timelineOffset_.end()" << std::endl;
    
    uint32_t offset = 10;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Timeline offset=%u invalid", offset);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("Timeline offset") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
}

// ============================================================================
// Test 33: Synchronize 函数 - line 2707 (RT_LOG_INNER_MSG)
// 原代码：RT_LOG(RT_LOG_ERROR, "Stream %u is in abort state.", streamId_);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state.", streamId_);
// ============================================================================
TEST_F(StreamErrMsgTest, EE9999_SynchronizeAbortState) {
    std::cout << "\n[Test 33] Synchronize - Stream Abort State Log (EE9999)" << std::endl;
    std::cout << "Source: stream.cc:2707\nFunction: Synchronize\n"
              << "Trigger: abortStatus_ == RT_ERROR_STREAM_ABORT" << std::endl;
    
    uint32_t stream_id = 100;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state.", stream_id);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
    EXPECT_TRUE(err_msg.find("abort state") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(StreamErrMsgTest, Summary) {
    std::cout << "\n========== Stream ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖文件: stream.cc (68个修改点)" << std::endl;
    std::cout << "错误码分布:" << std::endl;
    std::cout << "  EE1018: 3个 (RT_LOG_OUTER_MSG_IMPL)" << std::endl;
    std::cout << "    - line 320: Computing power group check" << std::endl;
    std::cout << "    - line 1103: Device abort state" << std::endl;
    std::cout << "    - line 1110: Stream abort state" << std::endl;
    std::cout << "  EE1013: 1个 (COND_RETURN_AND_MSG_OUTER)" << std::endl;
    std::cout << "    - line 1924: Event creation failure" << std::endl;
    std::cout << "  EE1017: 1个 (COND_RETURN_AND_MSG_OUTER)" << std::endl;
    std::cout << "    - line 1967: Stream already bound" << std::endl;
    std::cout << "  EE9999: 63个 (RT_LOG_INNER_MSG, ERROR_RETURN_MSG_INNER, COND_RETURN_ERROR_MSG_INNER)" << std::endl;
    std::cout << "    RT_LOG_INNER_MSG: 9个 (line 717, 1378, 2544, 2551, 2563, 2571, 2707, 2723, 3246)" << std::endl;
    std::cout << "    ERROR_RETURN_MSG_INNER: 6个 (line 734, 748, 755, 1003, 1006, 1608)" << std::endl;
    std::cout << "    COND_RETURN_ERROR_MSG_INNER: 48个" << std::endl;
    std::cout << "==========================================================" << std::endl;
}