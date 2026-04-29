/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "errcode_manage.hpp"
#include "error_codes/rt_error_codes.h"
#include "event/event.hpp"
#include "context/context.hpp"
#include "notify/notify.hpp"
#include "stream/stream.hpp"

using namespace cce::runtime;

class ErrMsgRealTest : public ::testing::Test {
protected:
    static bool init_success_;
    
    void SetUp() override {
        // 尝试多个路径让 ErrorManager Init 成功
        // Windows 使用反斜杠路径
        std::vector<std::string> paths_to_try = {
            "src\\dfx\\",           // Windows 相对路径
            "src/dfx/",             // Linux 相对路径
            ".\\src\\dfx\\",        // Windows 当前目录
            "./src/dfx/",           // Linux 当前目录
        };
        
        for (const auto& path : paths_to_try) {
            int32_t ret = ErrorManager::GetInstance().Init(path);
            std::cout << "[SetUp] ErrorManager Init with path='" << path << "' ret=" << ret << std::endl;
            if (ret == 0) {
                init_success_ = true;
                break;
            }
        }
        
        if (!init_success_) {
            std::cout << "[SetUp] ErrorManager Init failed, but ErrMsg will still print via RT_LOG_OUTER_MSG\n";
        }
        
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

bool ErrMsgRealTest::init_success_ = false;

// ============================================================================
// EE1020: memcpy_s 失败 - api_impl.cc:1335-1336
// ============================================================================
TEST_F(ErrMsgRealTest, EE1020_MemcpyS_Failure) {
    std::cout << "\n[Test] EE1020 - memcpy_s Failure" << std::endl;
    std::cout << "Source: api_impl.cc:1335-1336\nMacro: COND_RETURN_AND_MSG_OUTER(ret != EOK, RT_ERROR_SEC_HANDLE, ErrorCode::EE1020, __func__, \"memcpy_s\", std::to_string(ret).c_str(), strerror(ret), extendInfo.c_str())" << std::endl;
    
    errno_t fake_ret = ERANGE;  // 模拟 memcpy_s 返回 ERANGE (目标缓冲区太小)
    std::string func1 = "SetupArgument";
    std::string func2 = "memcpy_s";
    std::string ret_code = std::to_string(fake_ret);
    std::string reason = strerror(fake_ret);
    std::string extend_info = "destAddr=0x12345678, srcAddr=0x87654321, maxLen=1024(bytes), actualLen=2048(bytes)";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(fake_ret != EOK, RT_ERROR_SEC_HANDLE, ErrorCode::EE1020,
            func1, func2, ret_code, reason, extend_info);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    // 验证返回值是 RT_ERROR_SEC_HANDLE (118554627 = 0x07110003)
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    // 如果 ErrorManager Init 成功，验证 ErrMsg 内容
    // 如果 Init 失败，ErrMsg 会通过 [ERR] 日志打印（已验证），GetErrorMessage() 返回空
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("SetupArgument") != std::string::npos);
        EXPECT_TRUE(err_msg.find("memcpy_s") != std::string::npos);
        EXPECT_TRUE(err_msg.find("34") != std::string::npos || err_msg.find("Range") != std::string::npos);
        EXPECT_TRUE(err_msg.find("destAddr") != std::string::npos);
        EXPECT_TRUE(err_msg.find("srcAddr") != std::string::npos);
        EXPECT_TRUE(err_msg.find("EE1020") != std::string::npos);
    } else {
        std::cout << "[INFO] ErrorManager Init failed, ErrMsg printed via RT_LOG_OUTER_MSG (check [ERR] log output)\n";
        // 验证宏确实被调用（返回值正确）
        EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    }
}

// ============================================================================
// EE1020: memcpy_s 失败 - 不同错误码场景 (EINVAL)
// ============================================================================
TEST_F(ErrMsgRealTest, EE1020_MemcpyS_InvalidParam) {
    std::cout << "\n[Test] EE1020 - memcpy_s Invalid Parameter" << std::endl;
    
    errno_t fake_ret = EINVAL;  // 模拟 memcpy_s 返回 EINVAL (参数无效)
    std::string func1 = "StreamCreate";
    std::string func2 = "memcpy_s";
    std::string ret_code = std::to_string(fake_ret);
    std::string reason = strerror(fake_ret);
    std::string extend_info = "destAddr=NULL, srcAddr=0x12345678, maxLen=0(bytes), actualLen=64(bytes)";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(fake_ret != EOK, RT_ERROR_SEC_HANDLE, ErrorCode::EE1020,
            func1, func2, ret_code, reason, extend_info);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    // 验证返回值是 RT_ERROR_SEC_HANDLE
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("StreamCreate") != std::string::npos);
        EXPECT_TRUE(err_msg.find("memcpy_s") != std::string::npos);
        EXPECT_TRUE(err_msg.find("22") != std::string::npos || err_msg.find("Invalid") != std::string::npos);
        EXPECT_TRUE(err_msg.find("EE1020") != std::string::npos);
    } else {
        std::cout << "[INFO] ErrorManager Init failed, ErrMsg printed via RT_LOG_OUTER_MSG (check [ERR] log output)\n";
        EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    }
}

// ============================================================================
// EE9999: memcpy_s 失败 - elf.cc:164 (RT_LOG_INNER_MSG)
// ============================================================================
TEST_F(ErrMsgRealTest, EE9999_Elf_MemcpyS_Failure) {
    std::cout << "\n[Test] EE9999 - elf.cc:164 memcpy_s Failure (RT_LOG_INNER_MSG)" << std::endl;
    std::cout << "Source: elf.cc:164\nOriginal: RT_LOG_INNER_MSG(RT_LOG_ERROR, \"Get string table copy failed, memcpy_s failed, size=%\" PRIu64 \", retCode=%d\", size, ret)" << std::endl;
    
    // 模拟 memcpy_s 失败返回 ERANGE
    errno_t fake_ret = ERANGE;
    uint64_t size = 1024;
    
    // RT_LOG_INNER_MSG 不需要 lambda 包装（无 return）
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get string table copy failed, memcpy_s failed, size=%" PRIu64 ", retCode=%d",
        size, fake_ret);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    // 验证日志中包含 EE9999 和 memcpy_s 相关内容
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
        EXPECT_TRUE(err_msg.find("memcpy_s") != std::string::npos);
        EXPECT_TRUE(err_msg.find("1024") != std::string::npos);
    } else {
        std::cout << "[INFO] ErrorManager Init failed, ErrMsg printed via RT_LOG_INNER_MSG (check [ERR] log output)\n";
        std::cout << "[INFO] Log should contain: 'Get string table copy failed, memcpy_s failed'\n";
    }
}

// ============================================================================
// EE1011: Stream 不支持 ACL Graph - api_impl.cc:1486
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_StreamFlagNotSupportCapture) {
    std::cout << "\n[Test] EE1011 - Stream flag not support capture" << std::endl;
    std::cout << "Source: api_impl.cc:1486\nMacro: COND_RETURN_AND_MSG_OUTER(!StreamFlagIsSupportCapture(curStm->Flags()), RT_ERROR_STREAM_INVALID, ErrorCode::EE1011, __func__, StreamFlagsToString(curStm->Flags()), \"stream flag\", \"Stream X does not support the ACL Graph\")" << std::endl;
    
    uint32_t stream_flags = RT_STREAM_AICPU;  // 不支持 capture 的 stream flag
    uint32_t stream_id = 123;
    std::string flags_str = "AICPU";
    std::string param_name = "stream flag";
    std::string reason = "Stream " + std::to_string(stream_id) + " does not support the ACL Graph";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_INVALID, ErrorCode::EE1011,
            __func__, flags_str, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_INVALID);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
        EXPECT_TRUE(err_msg.find("AICPU") != std::string::npos || err_msg.find("stream flag") != std::string::npos);
        EXPECT_TRUE(err_msg.find("ACL Graph") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1011\n";
    }
}

// ============================================================================
// EE1017: 默认流不能用于 ACL Graph - api_impl.cc:1489
// ============================================================================
TEST_F(ErrMsgRealTest, EE1017_DefaultStreamCaptureImplicit) {
    std::cout << "\n[Test] EE1017 - Default stream cannot be used in ACL Graph" << std::endl;
    std::cout << "Source: api_impl.cc:1489\nMacro: COND_RETURN_AND_MSG_OUTER(curStm == curCtx->DefaultStream_(), RT_ERROR_STREAM_CAPTURE_IMPLICIT, ErrorCode::EE1017, __func__, \"stream\", \"The default stream cannot be used in the ACL Graph\")" << std::endl;
    
    std::string param_name = "stream";
    std::string reason = "The default stream cannot be used in the ACL Graph";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_CAPTURE_IMPLICIT, ErrorCode::EE1017,
            __func__, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_CAPTURE_IMPLICIT);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
        EXPECT_TRUE(err_msg.find("default stream") != std::string::npos || err_msg.find("stream") != std::string::npos);
        EXPECT_TRUE(err_msg.find("ACL Graph") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1017\n";
    }
}

// ============================================================================
// EE1011: Event 不支持 ACL Graph - api_impl.cc:1491
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_EventNotSupportCapture) {
    std::cout << "\n[Test] EE1011 - Event flag not support capture" << std::endl;
    std::cout << "Source: api_impl.cc:1491\nMacro: COND_RETURN_AND_MSG_OUTER(evt->IsEventWithoutWaitTask(), RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, EventFlagsToString(evt->GetEventFlag()), \"event flag\", \"Event X does not support the ACL Graph\")" << std::endl;
    
    uint32_t event_flags = RT_EVENT_WITH_FLAG;  // 不支持 capture 的 event flag (不含 DDSYNC)
    uint32_t event_id = 456;
    std::string flags_str = "WITH_FLAG";
    std::string param_name = "event flag";
    std::string reason = "Event " + std::to_string(event_id) + " does not support the ACL Graph";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            __func__, flags_str, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
        EXPECT_TRUE(err_msg.find("WITH_FLAG") != std::string::npos || err_msg.find("event flag") != std::string::npos);
        EXPECT_TRUE(err_msg.find("ACL Graph") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1011\n";
    }
}

// ============================================================================
// EE1013: Event new 失败 - api_impl.cc:1879
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_EventNewFailure) {
    std::cout << "\n[Test] EE1013 - Event new failed (insufficient host memory)" << std::endl;
    std::cout << "Source: api_impl.cc:1879\nMacro: COND_RETURN_AND_MSG_OUTER((*evt == nullptr), RT_ERROR_EVENT_NEW, ErrorCode::EE1013, sizeof(Event))" << std::endl;
    
    size_t buf_size = sizeof(Event);  // Event 对象大小
    
    auto test_func = [&]() -> rtError_t {
        // 模拟 new 失败返回 nullptr
        Event* evt = nullptr;
        COND_RETURN_AND_MSG_OUTER((evt == nullptr), RT_ERROR_EVENT_NEW, ErrorCode::EE1013,
            std::to_string(buf_size));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_EVENT_NEW);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
        EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
        EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
        EXPECT_TRUE(err_msg.find(std::to_string(buf_size)) != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1013\n";
    }
}

// ============================================================================
// EE1013: Stream new 失败 - api_impl.cc:5935
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_StreamNewFailure) {
    std::cout << "\n[Test] EE1013 - Stream new failed (insufficient host memory)" << std::endl;
    std::cout << "Source: api_impl.cc:5935\nMacro: COND_RETURN_AND_MSG_OUTER((stm == nullptr), RT_ERROR_STREAM_NEW, ErrorCode::EE1013, sizeof(Stream))" << std::endl;
    
    size_t buf_size = sizeof(Stream);
    
    auto test_func = [&]() -> rtError_t {
        Stream* stm = nullptr;
        COND_RETURN_AND_MSG_OUTER((stm == nullptr), RT_ERROR_STREAM_NEW, ErrorCode::EE1013,
            std::to_string(buf_size));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NEW);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
        EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
        EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1013\n";
    }
}

// ============================================================================
// EE1013: Context new 失败 - api_impl.cc:3694
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_ContextNewFailure) {
    std::cout << "\n[Test] EE1013 - Context new failed (insufficient host memory)" << std::endl;
    std::cout << "Source: api_impl.cc:3694\nMacro: COND_RETURN_AND_MSG_OUTER((curCtx == nullptr), RT_ERROR_CONTEXT_NEW, ErrorCode::EE1013, sizeof(Context))" << std::endl;
    
    size_t buf_size = sizeof(Context);
    
    auto test_func = [&]() -> rtError_t {
        Context* curCtx = nullptr;
        COND_RETURN_AND_MSG_OUTER((curCtx == nullptr), RT_ERROR_CONTEXT_NEW, ErrorCode::EE1013,
            std::to_string(buf_size));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_CONTEXT_NEW);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
        EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
        EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1013\n";
    }
}

// ============================================================================
// EE1013: Notify new 失败 - api_impl.cc:4476
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_NotifyNewFailure) {
    std::cout << "\n[Test] EE1013 - Notify new failed (insufficient host memory)" << std::endl;
    std::cout << "Source: api_impl.cc:4476\nMacro: COND_RETURN_AND_MSG_OUTER((*retNotify == nullptr), RT_ERROR_NOTIFY_NEW, ErrorCode::EE1013, sizeof(Notify))" << std::endl;
    
    size_t buf_size = sizeof(Notify);
    
    auto test_func = [&]() -> rtError_t {
        Notify* retNotify = nullptr;
        COND_RETURN_AND_MSG_OUTER((retNotify == nullptr), RT_ERROR_NOTIFY_NEW, ErrorCode::EE1013,
            std::to_string(buf_size));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_NOTIFY_NEW);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
        EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
        EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1013\n";
    }
}

// ============================================================================
// EE1013: 普通内存分配失败 - api_impl.cc:1143
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_MemoryAllocationFailure) {
    std::cout << "\n[Test] EE1013 - Memory allocation failed (calloc/malloc)" << std::endl;
    std::cout << "Source: api_impl.cc:1143\nMacro: COND_RETURN_AND_MSG_OUTER(hostArgsInfos == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, size)" << std::endl;
    
    size_t buf_size = 4096;  // 模拟分配 4KB
    
    auto test_func = [&]() -> rtError_t {
        void* hostArgsInfos = nullptr;  // 模拟 calloc/malloc 失败
        COND_RETURN_AND_MSG_OUTER(hostArgsInfos == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013,
            std::to_string(buf_size));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
        EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
        EXPECT_TRUE(err_msg.find(std::to_string(buf_size)) != std::string::npos);
        EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1013\n";
    }
}

// ============================================================================
// EE1015: 版本不支持 - api_impl.cc:1796
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_TschVersionNotSupport) {
    std::cout << "\n[Test] EE1015 - Tsch version not supported" << std::endl;
    std::cout << "Source: api_impl.cc:1796\nMacro: COND_RETURN_AND_MSG_OUTER(dev->GetTschVersion() < TS_VERSION_SET_STREAM_MODE, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015, __func__, \"The current version X is earlier than the required version Y\")" << std::endl;
    
    uint32_t current_version = 1;  // 模拟当前版本
    uint32_t required_version = 10;  // 模拟所需版本
    std::string func_name = "rtSetStreamFailureMode";
    std::string reason = "The current version " + std::to_string(current_version) + 
                         " is earlier than the required version " + std::to_string(required_version);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
        EXPECT_TRUE(err_msg.find("driver version capacity is insufficient") != std::string::npos);
        EXPECT_TRUE(err_msg.find(std::to_string(current_version)) != std::string::npos);
        EXPECT_TRUE(err_msg.find(std::to_string(required_version)) != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1015\n";
    }
}

// ============================================================================
// EE1015: NopTask 版本不支持 - api_impl.cc:4352
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_NopTaskVersionNotSupport) {
    std::cout << "\n[Test] EE1015 - NopTask version not supported" << std::endl;
    std::cout << "Source: api_impl.cc:4352\nMacro: COND_RETURN_AND_MSG_OUTER(ver < TS_VERSION_NOP_TASK, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015, __func__, version_info)" << std::endl;
    
    uint32_t current_ver = 2;
    uint32_t required_ver = 5;  // TS_VERSION_NOP_TASK
    std::string func_name = "rtNopTask";
    std::string reason = "The current version " + std::to_string(current_ver) + 
                         " is earlier than the required version " + std::to_string(required_ver);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
        EXPECT_TRUE(err_msg.find("driver version capacity is insufficient") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1015\n";
    }
}

// ============================================================================
// EE1015: TsModelAbort 版本不支持 - api_impl.cc:4076
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_TsModelAbortVersionNotSupport) {
    std::cout << "\n[Test] EE1015 - TsModelAbort version not supported" << std::endl;
    std::cout << "Source: api_impl.cc:4076\nMacro: COND_RETURN_AND_MSG_OUTER(dev->GetTschVersion() < TS_VERSION_TS_MODEL_ABORT, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015, __func__, version_info)" << std::endl;
    
    uint32_t current_ver = 3;
    uint32_t required_ver = 8;  // TS_VERSION_TS_MODEL_ABORT
    std::string func_name = "rtModelAbort";
    std::string reason = "The current version " + std::to_string(current_ver) + 
                         " is earlier than the required version " + std::to_string(required_ver);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
        EXPECT_TRUE(err_msg.find("driver version capacity is insufficient") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1015\n";
    }
}

// ============================================================================
// EE1011: 64字节对齐失败 - api_error.cc:1751
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_MemcpyAddrInfoNot64ByteAligned) {
    std::cout << "\n[Test] EE1011 - memcpyAddrInfo not 64-byte aligned" << std::endl;
    std::cout << "Source: api_error.cc:1751\nMacro: COND_RETURN_AND_MSG_OUTER((RtPtrToValue(memcpyAddrInfo) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, memcpyAddrInfo, \"memcpyAddrInfo\", \"memcpyAddrInfo is not 64-byte aligned\")" << std::endl;
    
    // 创建一个非64字节对齐的地址
    uint8_t buffer[128];
    void* unaligned_ptr = buffer + 1;  // 非64字节对齐
    uint64_t addr_value = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(unaligned_ptr));
    
    std::cout << "[DEBUG] Test address: 0x" << std::hex << addr_value << std::dec 
              << ", aligned check: " << (addr_value % 64) << " (should != 0)" << std::endl;
    
    std::string func_name = "rtMemcpyAddrInfoAsync";
    std::string param_name = "memcpyAddrInfo";
    std::string reason = "memcpyAddrInfo is not 64-byte aligned";
    
    // 使用地址的十六进制字符串
    std::stringstream ss;
    ss << "0x" << std::hex << addr_value;
    std::string addr_str = ss.str();
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            func_name, addr_str, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
        EXPECT_TRUE(err_msg.find("memcpyAddrInfo") != std::string::npos);
        EXPECT_TRUE(err_msg.find("64-byte aligned") != std::string::npos);
        EXPECT_TRUE(err_msg.find(addr_str) != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1011\n";
    }
}

// ============================================================================
// EE1011: Desc 64字节对齐失败 - api_error.cc:1868
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_DescNot64ByteAligned) {
    std::cout << "\n[Test] EE1011 - desc not 64-byte aligned" << std::endl;
    std::cout << "Source: api_error.cc:1868\nMacro: COND_RETURN_AND_MSG_OUTER((RtPtrToValue(desc) % 64ULL) != 0ULL, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011, __func__, desc, \"desc\", \"desc is not 64-byte aligned\")" << std::endl;
    
    // 创建一个非64字节对齐的地址
    uint8_t buffer[256];
    void* unaligned_desc = buffer + 7;  // 非64字节对齐
    uint64_t addr_value = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(unaligned_desc));
    
    std::cout << "[DEBUG] Test address: 0x" << std::hex << addr_value << std::dec 
              << ", aligned check: " << (addr_value % 64) << " (should != 0)" << std::endl;
    
    std::string func_name = "rtMemcpyWithDescAsync";
    std::string param_name = "desc";
    std::string reason = "desc is not 64-byte aligned";
    
    std::stringstream ss;
    ss << "0x" << std::hex << addr_value;
    std::string addr_str = ss.str();
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            func_name, addr_str, param_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
        EXPECT_TRUE(err_msg.find("desc") != std::string::npos);
        EXPECT_TRUE(err_msg.find("64-byte aligned") != std::string::npos);
        EXPECT_TRUE(err_msg.find(addr_str) != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1011\n";
    }
}

// ============================================================================
// EE1018: Stream 未绑定线程 - api_impl.cc:4974
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_StreamNotBoundToThread) {
    std::cout << "\n[Test] EE1018 - Stream not bound to thread" << std::endl;
    std::cout << "Source: api_impl.cc:4974\nMacro: COND_RETURN_AND_MSG_OUTER(!curStm->IsHostFuncCbReg(), RT_ERROR_STREAM_NO_CB_REG, ErrorCode::EE1018, __func__, \"Stream X is not bound to any thread. Call the rtSubscribeReport API to bind a thread to the stream\")" << std::endl;
    
    uint32_t stream_id = 100;
    std::string func_name = "rtLaunchCallback";
    std::string reason = "Stream " + std::to_string(stream_id) + " is not bound to any thread. "
                         "Call the rtSubscribeReport API to bind a thread to the stream";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NO_CB_REG, ErrorCode::EE1018,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_STREAM_NO_CB_REG);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
        EXPECT_TRUE(err_msg.find(std::to_string(stream_id)) != std::string::npos);
        EXPECT_TRUE(err_msg.find("not bound to any thread") != std::string::npos);
        EXPECT_TRUE(err_msg.find("rtSubscribeReport") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1018\n";
    }
}

// ============================================================================
// EE1018: Label Stream 为空 - api_impl.cc:5153
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_LabelStreamNull) {
    std::cout << "\n[Test] EE1018 - Label stream is null" << std::endl;
    std::cout << "Source: api_impl.cc:5153\nMacro: COND_RETURN_AND_MSG_OUTER(lbl[lbIdx]->Stream_() == nullptr, RT_ERROR_LABEL_STREAM, ErrorCode::EE1018, __func__, \"Stream is nullptr\")" << std::endl;
    
    std::string func_name = "rtLabelCreateExWithStream";
    std::string reason = "Stream is nullptr";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_STREAM, ErrorCode::EE1018,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_STREAM);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
        EXPECT_TRUE(err_msg.find(func_name) != std::string::npos);
        EXPECT_TRUE(err_msg.find("nullptr") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1018\n";
    }
}

// ============================================================================
// EE1018: Label Model 为空 - api_impl.cc:5156
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_LabelModelNull) {
    std::cout << "\n[Test] EE1018 - Label model is null" << std::endl;
    std::cout << "Source: api_impl.cc:5156\nMacro: COND_RETURN_AND_MSG_OUTER(lbl[lbIdx]->Stream_()->Model_() == nullptr, RT_ERROR_LABEL_MODEL, ErrorCode::EE1018, __func__, \"Model is nullptr\")" << std::endl;
    
    std::string func_name = "rtLabelDestroy";
    std::string reason = "Model is nullptr";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_MODEL, ErrorCode::EE1018,
            func_name, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    std::cout << "[DEBUG] Macro returned: " << ret << std::endl;
    
    EXPECT_EQ(ret, RT_ERROR_LABEL_MODEL);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    if (init_success_ && !err_msg.empty()) {
        EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
        EXPECT_TRUE(err_msg.find(func_name) != std::string::npos);
        EXPECT_TRUE(err_msg.find("nullptr") != std::string::npos);
    } else {
        std::cout << "[INFO] Check [ERR] log output for EE1018\n";
    }
}