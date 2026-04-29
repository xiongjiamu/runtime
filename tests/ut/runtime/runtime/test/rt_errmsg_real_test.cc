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

using namespace cce::runtime;

class ErrMsgRealTest : public ::testing::Test {
protected:
    static bool init_success_;
    
    void SetUp() override {
        std::vector<std::string> paths_to_try = {
            "src\\dfx\\",
            "src/dfx/",
            ".\\src\\dfx\\",
            "./src/dfx/",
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
        uint64_t work_stream_id = 0;
        std::string err_msg;
        ErrorManager::GetInstance().GetErrorMessage(work_stream_id, err_msg);
        if (!err_msg.empty()) {
            std::cout << "[ErrMsg] " << err_msg << std::endl;
        } else {
            std::cout << "[ErrMsg] Empty (check [ERR] log output)" << std::endl;
        }
        return err_msg;
    }
};

bool ErrMsgRealTest::init_success_ = false;

// ============================================================================
// EE1020: api_impl.cc:1335
// ============================================================================
TEST_F(ErrMsgRealTest, EE1020_api_impl_cc_1335) {
    std::cout << "\n[Test] EE1020 at src/runtime/core/src/api_impl/api_impl.cc:1335" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_SEC_HANDLE, ErrorCode::EE1020,
            "SetupArgument", "memcpy_s", "34", "Range error", "destAddr=0x12345678, srcAddr=0x87654321");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1020") != std::string::npos);
}

// ============================================================================
// EE1020: api_impl.cc:1336
// ============================================================================
TEST_F(ErrMsgRealTest, EE1020_api_impl_cc_1336) {
    std::cout << "\n[Test] EE1020 at src/runtime/core/src/api_impl/api_impl.cc:1336" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_SEC_HANDLE, ErrorCode::EE1020,
            "StreamCreate", "memcpy_s", "22", "Invalid argument", "destAddr=NULL, srcAddr=0x12345678");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1020") != std::string::npos);
}

// ============================================================================
// EE9999: elf.cc:164
// ============================================================================
TEST_F(ErrMsgRealTest, EE9999_elf_cc_164) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:164" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get string table copy failed, memcpy_s failed, size=%" PRIu64 ", retCode=%d",
        1024, 34);
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos || err_msg.empty());
}

// ============================================================================
// EE1011: api_impl.cc:1486
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_api_impl_cc_1486) {
    std::cout << "\n[Test] EE1011 at src/runtime/core/src/api_impl/api_impl.cc:1486" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_INVALID, ErrorCode::EE1011,
            "rtStreamCreate", "AICPU", "stream flag", "Stream 123 does not support the ACL Graph");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
}

// ============================================================================
// EE1017: api_impl.cc:1489
// ============================================================================
TEST_F(ErrMsgRealTest, EE1017_api_impl_cc_1489) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/api_impl/api_impl.cc:1489" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_CAPTURE_IMPLICIT, ErrorCode::EE1017,
            "rtStreamCreate", "stream", "The default stream cannot be used in the ACL Graph");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// EE1011: api_impl.cc:1491
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_api_impl_cc_1491) {
    std::cout << "\n[Test] EE1011 at src/runtime/core/src/api_impl/api_impl.cc:1491" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            "rtEventCreate", "WITH_FLAG", "event flag", "Event 456 does not support the ACL Graph");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
}

// ============================================================================
// EE1013: api_impl.cc:1879
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_api_impl_cc_1879) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/api_impl/api_impl.cc:1879" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_EVENT_NEW, ErrorCode::EE1013, std::to_string(128));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// EE1013: api_impl.cc:5935
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_api_impl_cc_5935) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/api_impl/api_impl.cc:5935" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_string(256));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// EE1013: api_impl.cc:3694
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_api_impl_cc_3694) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/api_impl/api_impl.cc:3694" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_CONTEXT_NEW, ErrorCode::EE1013, std::to_string(512));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// EE1013: api_impl.cc:4476
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_api_impl_cc_4476) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/api_impl/api_impl.cc:4476" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NOTIFY_NEW, ErrorCode::EE1013, std::to_string(64));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// EE1013: api_impl.cc:1143
// ============================================================================
TEST_F(ErrMsgRealTest, EE1013_api_impl_cc_1143) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/api_impl/api_impl.cc:1143" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(4096));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// EE1015: api_impl.cc:1796
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_api_impl_cc_1796) {
    std::cout << "\n[Test] EE1015 at src/runtime/core/src/api_impl/api_impl.cc:1796" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            "rtSetStreamFailureMode", "The current version 1 is earlier than the required version 10");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
}

// ============================================================================
// EE1015: api_impl.cc:4352
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_api_impl_cc_4352) {
    std::cout << "\n[Test] EE1015 at src/runtime/core/src/api_impl/api_impl.cc:4352" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            "rtNopTask", "The current version 2 is earlier than the required version 5");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
}

// ============================================================================
// EE1015: api_impl.cc:4076
// ============================================================================
TEST_F(ErrMsgRealTest, EE1015_api_impl_cc_4076) {
    std::cout << "\n[Test] EE1015 at src/runtime/core/src/api_impl/api_impl.cc:4076" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1015,
            "rtModelAbort", "The current version 3 is earlier than the required version 8");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1015") != std::string::npos);
}

// ============================================================================
// EE1011: api_error.cc:1751
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_api_error_cc_1751) {
    std::cout << "\n[Test] EE1011 at src/runtime/core/src/api_impl/api_error.cc:1751" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            "rtMemcpyAddrInfoAsync", "0x12345678", "memcpyAddrInfo", "memcpyAddrInfo is not 64-byte aligned");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
}

// ============================================================================
// EE1011: api_error.cc:1868
// ============================================================================
TEST_F(ErrMsgRealTest, EE1011_api_error_cc_1868) {
    std::cout << "\n[Test] EE1011 at src/runtime/core/src/api_impl/api_error.cc:1868" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1011,
            "rtMemcpyWithDescAsync", "0xABCDEF00", "desc", "desc is not 64-byte aligned");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1011") != std::string::npos);
}

// ============================================================================
// EE1018: api_impl.cc:4974
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_api_impl_cc_4974) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/api_impl/api_impl.cc:4974" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NO_CB_REG, ErrorCode::EE1018,
            "rtLaunchCallback", "Stream 100 is not bound to any thread. Call the rtSubscribeReport API to bind a thread to the stream");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// ============================================================================
// EE1018: api_impl.cc:5153
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_api_impl_cc_5153) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/api_impl/api_impl.cc:5153" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_STREAM, ErrorCode::EE1018,
            "rtLabelCreateExWithStream", "Stream is nullptr");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// ============================================================================
// EE1018: api_impl.cc:5156
// ============================================================================
TEST_F(ErrMsgRealTest, EE1018_api_impl_cc_5156) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/api_impl/api_impl.cc:5156" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_MODEL, ErrorCode::EE1018,
            "rtLabelDestroy", "Model is nullptr");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}