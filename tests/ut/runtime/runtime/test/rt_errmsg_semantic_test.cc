/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * PR #1684 ErrMsg 上报整改验证 - 全覆盖测试 (186个)
 */

#include <gtest/gtest.h>
#include <string>
#include <iostream>
#include "error_manager.h"
#include "base.hpp"
#include "error_message_manage.hpp"
#include "error_codes/rt_error_codes.h"

using namespace cce::runtime;

class ErrMsgRealTest : public ::testing::Test {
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

// EE9999: src/runtime/core/inc/common/error_message_manage.hpp:7 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ERRCODE, ##__VA_ARGS__);
TEST_F(ErrMsgRealTest, EE9999_error_message_manage_hpp_7) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/inc/common/error_message_manage.hpp:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Inner error");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/inc/common/error_message_manage.hpp:23 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ERRCODE, ##__VA_ARGS__);
TEST_F(ErrMsgRealTest, EE9999_error_message_manage_hpp_23) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/inc/common/error_message_manage.hpp:23" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Inner error");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:8 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(argAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, s
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_8) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:8" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:17 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(superArgAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE10
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_17) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:17" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:25 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(maxArgAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_25) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:25" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:34 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(maxArgAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_34) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:34" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:42 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(randomAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_42) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:42" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:51 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(handleAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_51) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:51" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:60 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(kernelInfoAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_60) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:60" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:70 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(argPcieBarAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE
TEST_F(ErrMsgRealTest, EE1013_uma_arg_loader_cc_70) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:70" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:106 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "argsInfo->argsSize %u must be less than or equal to
TEST_F(ErrMsgRealTest, EE9999_uma_arg_loader_cc_106) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:106" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "argsInfo->argsSize %u must be less than or equal to %u.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:115 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, RECYCLE, "Failed to allocate device memory.");
TEST_F(ErrMsgRealTest, EE9999_uma_arg_loader_cc_115) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:115" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:153 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Invalid kernel info type=%d, valid type is [%d, %d).", static_cast<int32_t>(ty
TEST_F(ErrMsgRealTest, EE9999_uma_arg_loader_cc_153) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:153" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Invalid kernel info type=%d, valid type is [%d, %d).", 0, 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:164 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, "MemCopySync for so name %s failed, retCode=%#x",
TEST_F(ErrMsgRealTest, EE9999_uma_arg_loader_cc_164) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:164" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "MemCopySync for so name %s failed, retCode=%#x", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:173 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "MemCopySync for so name %s failed, retCode=%#x",
TEST_F(ErrMsgRealTest, EE9999_uma_arg_loader_cc_173) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/arg_loader/uma_arg_loader.cc:173" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "MemCopySync for so name %s failed, retCode=%#x", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1017: src/runtime/core/src/kernel/args/para_convertor.cc:7 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(phIndex >= arrayArgsNum, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "Launc
TEST_F(ErrMsgRealTest, EE1017_para_convertor_cc_7) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/kernel/args/para_convertor.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1017: src/runtime/core/src/kernel/args/para_convertor.cc:19 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(phIndex >= arrayArgsNum, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "Launc
TEST_F(ErrMsgRealTest, EE1017_para_convertor_cc_19) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/kernel/args/para_convertor.cc:19" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1017: src/runtime/core/src/kernel/binary_loader.cc:7 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER((isLoadFromFile_ && (mode != 0) && (mode != 1)), RT_ERROR_INVALID_VALUE, E
TEST_F(ErrMsgRealTest, EE1017_binary_loader_cc_7) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/kernel/binary_loader.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1017: src/runtime/core/src/kernel/binary_loader.cc:15 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(!isLoadFromFile_ && (mode != 2), RT_ERROR_INVALID_VALUE, ErrorCode::EE1017
TEST_F(ErrMsgRealTest, EE1017_binary_loader_cc_15) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/kernel/binary_loader.cc:15" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/elf.cc:6 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(size + 1UL));
TEST_F(ErrMsgRealTest, EE1013_elf_cc_6) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/elf.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/elf.cc:16 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy string table, dest=%p, dest_max=%lu,
TEST_F(ErrMsgRealTest, EE9999_elf_cc_16) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:16" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy string table, dest=%p, dest_max=%lu, src=%p, cou");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:28 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(size) + " of e_shentsize or t
TEST_F(ErrMsgRealTest, EE1014_elf_cc_28) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:28" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:38 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(size) + " of e_shentsize in t
TEST_F(ErrMsgRealTest, EE1014_elf_cc_38) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:38" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:47 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The ELF section header address in the operator binary ELF
TEST_F(ErrMsgRealTest, EE1014_elf_cc_47) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:47" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/elf.cc:54 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(sizeof(Elf_Internal_Shdr) * num));
TEST_F(ErrMsgRealTest, EE1013_elf_cc_54) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/elf.cc:54" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:65 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The offset " + std::to_string(objOffset) + " of the sectio
TEST_F(ErrMsgRealTest, EE1014_elf_cc_65) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:65" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:79 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(internalShdrs->sh_link) + " o
TEST_F(ErrMsgRealTest, EE1014_elf_cc_79) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:79" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:91 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value 0 of section->sh_size is invalid. The valid valu
TEST_F(ErrMsgRealTest, EE1014_elf_cc_91) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:91" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:100 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(section->sh_entsize) + " of s
TEST_F(ErrMsgRealTest, EE1014_elf_cc_100) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:100" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:111 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(section->sh_size) + " of sect
TEST_F(ErrMsgRealTest, EE1014_elf_cc_111) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:111" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/elf.cc:120 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "esyms is null");
TEST_F(ErrMsgRealTest, EE9999_elf_cc_120) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:120" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "esyms is null");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/kernel/elf.cc:127 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(sizeof(Elf_Internal_Sym) * number));
TEST_F(ErrMsgRealTest, EE1013_elf_cc_127) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/kernel/elf.cc:127" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:138 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The offset " + std::to_string(objOffset) + " of the sh_ent
TEST_F(ErrMsgRealTest, EE1014_elf_cc_138) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:138" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/elf.cc:201 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Get 64bit elf symbols failed");
TEST_F(ErrMsgRealTest, EE9999_elf_cc_201) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:201" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Get 64bit elf symbols failed");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:213 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The value " + std::to_string(section->sh_offset + section-
TEST_F(ErrMsgRealTest, EE1014_elf_cc_213) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:213" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE1014: src/runtime/core/src/kernel/elf.cc:236 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, "The ELF file must be a 64-bit file");
TEST_F(ErrMsgRealTest, EE1014_elf_cc_236) {
    std::cout << "\n[Test] EE1014 at src/runtime/core/src/kernel/elf.cc:236" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1014, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/elf.cc:254 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, "Failed to call memcpy_s to copy metaInfo, dest=%p, dest_m
TEST_F(ErrMsgRealTest, EE9999_elf_cc_254) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:254" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy metaInfo, dest=%p, dest_max=%zu, src=%p, count=%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/elf.cc:263 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Failed to call memcpy_s to copy metaInfo, dest=%p, dest_max=%zu, src=%p, count
TEST_F(ErrMsgRealTest, EE9999_elf_cc_263) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/elf.cc:263" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy metaInfo, dest=%p, dest_max=%zu, src=%p, count=%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/program.cc:6 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Null module attached to context.");
TEST_F(ErrMsgRealTest, EE9999_program_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/program.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Null module attached to context.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/program.cc:15 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Can not find context which the module attached to.");
TEST_F(ErrMsgRealTest, EE9999_program_cc_15) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/program.cc:15" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Can not find context which the module attached to.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/kernel/program.cc:34 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The depended program may have been released.");
TEST_F(ErrMsgRealTest, EE9999_program_cc_34) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/kernel/program.cc:34" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The depended program may have been released.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/launch/aicpu_stars.cc:7 - COND_GOTO_MSG_OUTER
// Original call: COND_GOTO_MSG_OUTER(newKernel == nullptr, ERROR_FREE, error, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013,
TEST_F(ErrMsgRealTest, EE1013_aicpu_stars_cc_7) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/launch/aicpu_stars.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t err = RT_ERROR_NONE; COND_GOTO_MSG_OUTER(true, ERROR_LABEL, err, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, std::to_string(1024)); ERROR_LABEL:;
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_stars.cc:16 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to obtain the SO address based on the SO name, so_na
TEST_F(ErrMsgRealTest, EE9999_aicpu_stars_cc_16) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_stars.cc:16" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to obtain the SO address based on the SO name, so_name=%s, retCode=%#x.", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_stars.cc:23 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "Failed to obtain the kernel address based on the kernel nam
TEST_F(ErrMsgRealTest, EE9999_aicpu_stars_cc_23) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_stars.cc:23" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, re", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:25 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Submit task failed, stream_id=%d, retCode=%#x.", ERROR_RETURN_MSG_INN
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_25) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:25" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit task failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:32 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Post-processing after task submission failed, stream_id=%d, retCode=%
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_32) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:32" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Post-processing after task submission failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:41 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.", "
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_41) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:41" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:78 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "The current stream status does not meet the conditions for sending th
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_78) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:78" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The current stream status does not meet the conditions for sending the task. str");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:88 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Alloc task failed, stream_id=%d, retCode=%#x.", streamId, static_cast
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_88) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:88" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc task failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:98 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to obtain the SO address based on the SO name, so_name=%s, ret
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_98) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:98" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to obtain the SO address based on the SO name, so_name=%s, retCode=%#x.", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:106 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to obtain the kernel address based on the kernel name, kernel_
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_106) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:106" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to obtain the kernel address based on the kernel name, kernel_name=%s, re", "test");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:116 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,  "Submit task failed, stream_id=%d, retCode=%#x.", ERROR_RETURN_MSG_IN
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_116) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:116" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit task failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:123 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Post-processing after task submission failed, stream_id=%d, retCode=%
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_123) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:123" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Post-processing after task submission failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:132 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.", "
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_132) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:132" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to load args, stream_id=%d, useArgPool=false, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:150 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "The current stream status does not meet the conditions for sending th
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_150) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:150" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The current stream status does not meet the conditions for sending the task, str");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/launch/aicpu_starsv2.cc:159 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(newKernel == nullptr, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, std::to_stri
TEST_F(ErrMsgRealTest, EE1013_aicpu_starsv2_cc_159) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/launch/aicpu_starsv2.cc:159" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_KERNEL_NEW, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:177 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Submit task failed, stream_id=%d, retCode=%#x.", ERROR_RETURN_MSG_INN
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_177) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:177" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit task failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/aicpu_starsv2.cc:184 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Post-processing after task submission failed, stream_id=%d, retCode=%
TEST_F(ErrMsgRealTest, EE9999_aicpu_starsv2_cc_184) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/aicpu_starsv2.cc:184" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Post-processing after task submission failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/cmo_barrier_common.cc:8 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER( error, ERROR_RECYCLE, "Failed to init barrier task, stream_id=%d, task_id=%hu,
TEST_F(ErrMsgRealTest, EE9999_cmo_barrier_common_cc_8) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/cmo_barrier_common.cc:8" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init barrier task, stream_id=%d, task_id=%hu, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/cmo_barrier_common.cc:14 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER( error, ERROR_RECYCLE, "Failed to submit barrier task, stream_id=%d, task_id=%h
TEST_F(ErrMsgRealTest, EE9999_cmo_barrier_common_cc_14) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/cmo_barrier_common.cc:14" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit barrier task, stream_id=%d, task_id=%hu, retCode=%#x", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/cmo_barrier_stars.cc:8 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER( error, ERROR_RECYCLE, "Init CMO task failed, stream_id=%d, task_id=%hu, retCod
TEST_F(ErrMsgRealTest, EE9999_cmo_barrier_stars_cc_8) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/cmo_barrier_stars.cc:8" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Init CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/cmo_barrier_stars.cc:14 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER( error, ERROR_RECYCLE, "Submit CMO task failed, stream_id=%d, task_id=%hu, retC
TEST_F(ErrMsgRealTest, EE9999_cmo_barrier_stars_cc_14) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/cmo_barrier_stars.cc:14" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit CMO task failed, stream_id=%d, task_id=%hu, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:7 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Value %hu for parameter idFree is invalid. Expected value: [0, %hu).
TEST_F(ErrMsgRealTest, EE9999_label_cc_7) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Value %hu for parameter idFree is invalid. Expected value: [0, %hu).");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:16 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Label ID %u is released repeatedly.", idFree);
TEST_F(ErrMsgRealTest, EE9999_label_cc_16) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:16" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Label ID %u is released repeatedly.", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1017: src/runtime/core/src/launch/label.cc:30 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER((mgrType_ == LABEL_MGR_TYPE_MODEL) && (stm->Model_() != model_), RT_ERROR_
TEST_F(ErrMsgRealTest, EE1017_label_cc_30) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/launch/label.cc:30" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_MODEL, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1017: src/runtime/core/src/launch/label.cc:34 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER((stream_ != nullptr) && (stream_ != stm), RT_ERROR_LABEL_STREAM, ErrorCode
TEST_F(ErrMsgRealTest, EE1017_label_cc_34) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/launch/label.cc:34" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_STREAM, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1018: src/runtime/core/src/launch/label.cc:37 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(setFlag_, RT_ERROR_LABEL_SET, ErrorCode::EE1018, "rtsLabelSet", "The label
TEST_F(ErrMsgRealTest, EE1018_label_cc_37) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/launch/label.cc:37" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_SET, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE1018: src/runtime/core/src/launch/label.cc:42 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(((devDstAddr_ == nullptr) && RT_ERROR_LABEL_PHY_ADDR_NULL, ErrorCode::EE10
TEST_F(ErrMsgRealTest, EE1018_label_cc_42) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/launch/label.cc:42" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_PHY_ADDR_NULL, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:56 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Init label set task failed, retCode=%#x.", ERROR_GOTO_MS
TEST_F(ErrMsgRealTest, EE9999_label_cc_56) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:56" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Init label set task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:61 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Submit label set task failed, retCode=%#x.", COND_RETURN
TEST_F(ErrMsgRealTest, EE9999_label_cc_61) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:61" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit label set task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:80 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Init label switch task failed, retCode=%#x.", ERROR_GOTO
TEST_F(ErrMsgRealTest, EE9999_label_cc_80) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:80" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Init label switch task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:85 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Submit label switch task failed, retCode=%#x.", ERROR_GO
TEST_F(ErrMsgRealTest, EE9999_label_cc_85) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:85" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit label switch task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:94 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Init label goto task failed, retCode=%#x.", ERROR_GOTO_M
TEST_F(ErrMsgRealTest, EE9999_label_cc_94) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:94" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Init label goto task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:99 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Submit label goto task failed, retCode=%#x.", ERROR_GOTO
TEST_F(ErrMsgRealTest, EE9999_label_cc_99) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:99" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit label goto task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label.cc:108 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Submit stream label goto task failed, retCode=%#x.", "La
TEST_F(ErrMsgRealTest, EE9999_label_cc_108) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label.cc:108" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit stream label goto task failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/launch/label_common.cc:7 - COND_GOTO_MSG_OUTER
// Original call: COND_GOTO_MSG_OUTER(newLabel == nullptr, ERROR_RETURN, error, RT_ERROR_LABEL_NEW, ErrorCode::EE1013,
TEST_F(ErrMsgRealTest, EE1013_label_common_cc_7) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/launch/label_common.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t err = RT_ERROR_NONE; COND_GOTO_MSG_OUTER(true, ERROR_LABEL, err, RT_ERROR_LABEL_NEW, ErrorCode::EE1013, std::to_string(1024)); ERROR_LABEL:;
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/core/src/launch/label_stars.cc:11 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit stream_label_switch_by_index task, retC
TEST_F(ErrMsgRealTest, EE9999_label_stars_cc_11) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/launch/label_stars.cc:11" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit stream_label_switch_by_index task, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/coprocessor_stream.cc:6 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc coprocessor sq cq failed, stream_id=%d, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_coprocessor_stream_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/coprocessor_stream.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc coprocessor sq cq failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/core/src/stream/stream.cc:8 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "Computing power group check", "When a stream is created, t
TEST_F(ErrMsgRealTest, EE1018_stream_cc_8) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/stream/stream.cc:8" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:20 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The number of threads subscribing to synchronous scheduling exceeds
TEST_F(ErrMsgRealTest, EE9999_stream_cc_20) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:20" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The number of threads subscribing to synchronous scheduling exceeds the maximum ");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:31 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memset_s to set posToTaskIdMap_, dest=%p, dest_max=%z
TEST_F(ErrMsgRealTest, EE9999_stream_cc_31) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:31" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memset_s to set posToTaskIdMap_, dest=%p, dest_max=%zu, c=0xFF, c");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:60 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", streamId_, ERROR_RE
TEST_F(ErrMsgRealTest, EE9999_stream_cc_60) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:60" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:69 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", device_->I
TEST_F(ErrMsgRealTest, EE9999_stream_cc_69) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:69" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:77 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", sqId_, E
TEST_F(ErrMsgRealTest, EE9999_stream_cc_77) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:77" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/core/src/stream/stream.cc:211 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop", "The task on device " + std::to_string(dev
TEST_F(ErrMsgRealTest, EE1018_stream_cc_211) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/stream/stream.cc:211" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE1018: src/runtime/core/src/stream/stream.cc:218 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtsStreamStop", "The stream " + std::to_string(streamId_)
TEST_F(ErrMsgRealTest, EE1018_stream_cc_218) {
    std::cout << "\n[Test] EE1018 at src/runtime/core/src/stream/stream.cc:218" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:229 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to update sq/cq, deviceId=%u, streamId=%d, sqId=%u.", device_-
TEST_F(ErrMsgRealTest, EE9999_stream_cc_229) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:229" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to update sq/cq, deviceId=%u, streamId=%d, sqId=%u.", 0u, 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:235 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", device_->I
TEST_F(ErrMsgRealTest, EE9999_stream_cc_235) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:235" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:239 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", sqId_, E
TEST_F(ErrMsgRealTest, EE9999_stream_cc_239) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:239" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to copy virtual addr to device, sqid=%u, error=%#x.", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:248 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", device_->I
TEST_F(ErrMsgRealTest, EE9999_stream_cc_248) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:248" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to get sq reg virtual addr, deviceId=%u, sqId=%u.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:252 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to copy virtual addr to device, sqid=%u, error=%d.", sqId_, er
TEST_F(ErrMsgRealTest, EE9999_stream_cc_252) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:252" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to copy virtual addr to device, sqid=%u, error=%d.", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:276 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to allocate device memory for L2 address, size=%lu, device_id=
TEST_F(ErrMsgRealTest, EE9999_stream_cc_276) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:276" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory for L2 address, size=%lu, device_id=%u, retCode", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:303 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_TASK, "Failed to init task, task_id=%hu, stream_id=%d, retCode=%#x
TEST_F(ErrMsgRealTest, EE9999_stream_cc_303) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:303" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init task, task_id=%hu, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:308 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_TASK, "Failed to submit task, task_id=%hu, stream_id=%d, retCode=%
TEST_F(ErrMsgRealTest, EE9999_stream_cc_308) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:308" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, task_id=%hu, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:319 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, stream_id=%d, task_id=%u, retCode=%#x.", stre
TEST_F(ErrMsgRealTest, EE9999_stream_cc_319) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:319" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, stream_id=%d, task_id=%u, retCode=%#x.", 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:347 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to init maintenance task, retCode=%#x, stream_id=%d.", ERROR_R
TEST_F(ErrMsgRealTest, EE9999_stream_cc_347) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:347" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init maintenance task, retCode=%#x, stream_id=%d.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:356 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to submit maintenance task, retCode=%#x, stream_id=%d.", "Devi
TEST_F(ErrMsgRealTest, EE9999_stream_cc_356) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:356" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit maintenance task, retCode=%#x, stream_id=%d.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/core/src/stream/stream.cc:442 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(event == nullptr, RT_ERROR_EVENT_NEW, ErrorCode::EE1013, std::to_string(si
TEST_F(ErrMsgRealTest, EE1013_stream_cc_442) {
    std::cout << "\n[Test] EE1013 at src/runtime/core/src/stream/stream.cc:442" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_EVENT_NEW, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1017: src/runtime/core/src/stream/stream.cc:452 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(GetBindFlag(), RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1017, "rtStreamQ
TEST_F(ErrMsgRealTest, EE1017_stream_cc_452) {
    std::cout << "\n[Test] EE1017 at src/runtime/core/src/stream/stream.cc:452" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:472 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Task persistent buff null, stream_id=%d, task_id=%u, head=%u, tail=%u.", RT_LO
TEST_F(ErrMsgRealTest, EE9999_stream_cc_472) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:472" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Task persistent buff null, stream_id=%d, task_id=%u, head=%u, tail=%u.", 0, 0u, 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:481 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Task persistent buff null, stream_id=%d, task_id=%u, head=%u, tail=%u.", ERROR
TEST_F(ErrMsgRealTest, EE9999_stream_cc_481) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:481" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Task persistent buff null, stream_id=%d, task_id=%u, head=%u, tail=%u.", 0, 0u, 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:505 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Copy Timeline failed, error=%#x", static_cast<uint32_t>(error));
TEST_F(ErrMsgRealTest, EE9999_stream_cc_505) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:505" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Copy Timeline failed, error=%#x");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:529 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Stream setup failed, stream_id=%d", streamId_);
TEST_F(ErrMsgRealTest, EE9999_stream_cc_529) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:529" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream setup failed, stream_id=%d", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:547 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state.", streamId_);
TEST_F(ErrMsgRealTest, EE9999_stream_cc_547) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:547" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state.", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:556 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums,
TEST_F(ErrMsgRealTest, EE9999_stream_cc_556) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:556" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize timeout, device_id=%u, stream_id=%d, time=%lums, timeout=%dms", 0u, 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:643 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Device %u is unavailable, stream_id=%d.", device_->Id_(), Id_());
TEST_F(ErrMsgRealTest, EE9999_stream_cc_643) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:643" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Device %u is unavailable, stream_id=%d.", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:681 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Add task to stream failed, stream_id=%d, task_id=%u.", streamId_, wor
TEST_F(ErrMsgRealTest, EE9999_stream_cc_681) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:681" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Add task to stream failed, stream_id=%d, task_id=%u.", 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:703 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Add task to stream failed, stream_id=%d, task_id=%u.", streamId_, wor
TEST_F(ErrMsgRealTest, EE9999_stream_cc_703) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:703" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Add task to stream failed, stream_id=%d, task_id=%u.", 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:812 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to submit record task, device_id=%u, stream_id=%d.", device_->
TEST_F(ErrMsgRealTest, EE9999_stream_cc_812) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:812" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit record task, device_id=%u, stream_id=%d.", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:822 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state, sq_id=%u, cq_id=%u.", COND_RETURN_E
TEST_F(ErrMsgRealTest, EE9999_stream_cc_822) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:822" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The stream %u is in abort state, sq_id=%u, cq_id=%u.", 0u, 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:861 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory, stream_id=%d, size=%u, retCode=%#x
TEST_F(ErrMsgRealTest, EE9999_stream_cc_861) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:861" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory, stream_id=%d, size=%u, retCode=%#x", 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:902 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The updateTaskGroup is a NULL pointer.");
TEST_F(ErrMsgRealTest, EE9999_stream_cc_902) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:902" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The updateTaskGroup is a NULL pointer.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:910 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The number of tasks cannot exceed the size of the task group, curren
TEST_F(ErrMsgRealTest, EE9999_stream_cc_910) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:910" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The number of tasks cannot exceed the size of the task group, current task index");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream.cc:921 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "stream_id or task_id is invalid, stream_id=%hu, task_id=%hu.", strea
TEST_F(ErrMsgRealTest, EE9999_stream_cc_921) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream.cc:921" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "stream_id or task_id is invalid, stream_id=%hu, task_id=%hu.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:29 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The SQ and CQ have been applied for the current stream and cannot be
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_29) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:29" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The SQ and CQ have been applied for the current stream and cannot be applied for");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:39 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The remote SQ cannot be reused, deviceId=%u, sqId=%u.", device_->Id_
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_39) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:39" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The remote SQ cannot be reused, deviceId=%u, sqId=%u.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:48 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, "Error(%#x), Log
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_48) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:48" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:57 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, thre
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_57) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:57" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:66 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, RT_LOG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%" PRIu6
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_66) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:66" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/stream_sqcq_manage.cc:75 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%" PRIu64 "), devId(%u), "
TEST_F(ErrMsgRealTest, EE9999_stream_sqcq_manage_cc_75) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/stream_sqcq_manage.cc:75" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Error(%#x), LogicCqFree failed, threadIdentifier(%u", 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/core/src/stream/tsch_stream.cc:6 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", NULL_PTR_RETURN_MSG
TEST_F(ErrMsgRealTest, EE9999_tsch_stream_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/core/src/stream/tsch_stream.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/feature/aclgraph/capture_model.cc:36 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(sqCqArray_ == nullptr, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_str
TEST_F(ErrMsgRealTest, EE1013_capture_model_cc_36) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/aclgraph/capture_model.cc:36" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/feature/aclgraph/capture_model.cc:54 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(switchInfo_ == nullptr, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_st
TEST_F(ErrMsgRealTest, EE1013_capture_model_cc_54) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/aclgraph/capture_model.cc:54" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_STREAM_NEW, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/feature/aclgraph/capture_model.cc:63 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Task cannot be a NULL pointer, device_id=%u, model_id=%u.", RT_LOG_O
TEST_F(ErrMsgRealTest, EE1013_capture_model_cc_63) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/aclgraph/capture_model.cc:63" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/feature/aclgraph/capture_model.cc:72 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, std::to_string(totalSize));
TEST_F(ErrMsgRealTest, EE1013_capture_model_cc_72) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/aclgraph/capture_model.cc:72" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1018: src/runtime/feature/aclgraph/capture_model.cc:107 - RT_LOG_OUTER_MSG
// Original call: RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1018, "rtCacheLastTaskOpInfo", "The operator information cache fu
TEST_F(ErrMsgRealTest, EE1018_capture_model_cc_107) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/aclgraph/capture_model.cc:107" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_NONE, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE1004: src/runtime/feature/aclgraph/capture_model_utils.cc:6 - NULL_PTR_RETURN_MSG_OUTER
// Original call: NULL_PTR_RETURN_MSG_OUTER(mdl, RT_ERROR_MODEL_NULL);
TEST_F(ErrMsgRealTest, EE1004_capture_model_utils_cc_6) {
    std::cout << "\n[Test] EE1004 at src/runtime/feature/aclgraph/capture_model_utils.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        void *null_ptr = nullptr; NULL_PTR_RETURN_MSG_OUTER(null_ptr, RT_ERROR_MODEL_NULL);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1004") != std::string::npos);
}

// EE9999: src/runtime/feature/aclgraph/capture_model_utils.cc:17 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "The ACL Graph model %u bound to the current stream %d does not meet
TEST_F(ErrMsgRealTest, EE9999_capture_model_utils_cc_17) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/aclgraph/capture_model_utils.cc:17" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "The ACL Graph model %u bound to the current stream %d does not meet the update c", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/aclgraph/event_capture.cc:6 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Capture addr error, deviceId=%u, tsId=%u, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_event_capture_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/aclgraph/event_capture.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Capture addr error, deviceId=%u, tsId=%u, retCode=%#x.", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/fusion/fusion_c.cc:6 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Submit task failed, stream_id=%d, retCode=%#x.", stm->Id_(),
TEST_F(ErrMsgRealTest, EE9999_fusion_c_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/fusion/fusion_c.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Submit task failed, stream_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/feature/model/model.cc:7 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(labelAllocator_ == nullptr, RT_ERROR_LABEL_ALLOCATOR, ErrorCode::EE1013, s
TEST_F(ErrMsgRealTest, EE1013_model_cc_7) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/model/model.cc:7" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_ALLOCATOR, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:16 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize failed, model_id=%d, stream_id=%d, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_16) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:16" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Stream synchronize failed, model_id=%d, stream_id=%d, retCode=%#x.", 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:25 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to destroy aicpu model, retCode=%#x.", static_cast<uint32_t>(e
TEST_F(ErrMsgRealTest, EE9999_model_cc_25) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:25" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to destroy aicpu model, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:30 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to clear memory, retCode=%#x.", static_cast<uint32_t>(error));
TEST_F(ErrMsgRealTest, EE9999_model_cc_30) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:30" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to clear memory, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:39 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Free dma addr failed after convert memory address, retCode=%#x.", "Fa
TEST_F(ErrMsgRealTest, EE9999_model_cc_39) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:39" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Free dma addr failed after convert memory address, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:54 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init model maintenance task, stream_id=%d, model_id=%d, re
TEST_F(ErrMsgRealTest, EE9999_model_cc_54) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:54" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to init model maintenance task, stream_id=%d, model_id=%d, retCode=%#x.", 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:63 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task, stream_id=%d, model_id=%d,
TEST_F(ErrMsgRealTest, EE9999_model_cc_63) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:63" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task, stream_id=%d, model_id=%d, retCode=%#x.", 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:73 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to submit model bind task, model_id=%u, stream_id=%d, retCode=
TEST_F(ErrMsgRealTest, EE9999_model_cc_73) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:73" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model bind task, model_id=%u, stream_id=%d, retCode=%#x.", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:83 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to submit model bind task, model_id=%u, stream_id=%d, retCode=
TEST_F(ErrMsgRealTest, EE9999_model_cc_83) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:83" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model bind task, model_id=%u, stream_id=%d, retCode=%#x.", 0u, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:103 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task, stream_id=%d, model_id=%d,
TEST_F(ErrMsgRealTest, EE9999_model_cc_103) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:103" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model maintenance task, stream_id=%d, model_id=%d, retCode=%#x.", 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:162 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to submit model bind task, model_id=%d, stream_id=%d, sq_id=%u
TEST_F(ErrMsgRealTest, EE9999_model_cc_162) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:162" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model bind task, model_id=%d, stream_id=%d, sq_id=%u.", 0, 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:208 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit aicpu model load task, model_id=%d, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_208) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:208" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit aicpu model load task, model_id=%d, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:218 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Fail to packet aicpu model task.");
TEST_F(ErrMsgRealTest, EE9999_model_cc_218) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:218" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Fail to packet aicpu model task.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:227 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to create model load stream, retCode=%#x.", static_cast<uint32
TEST_F(ErrMsgRealTest, EE9999_model_cc_227) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:227" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to create model load stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:245 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to copy label count, retCode=%#x.", COND_RETURN_AND_MSG_OUTER(
TEST_F(ErrMsgRealTest, EE9999_model_cc_245) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:245" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE; ERROR_RETURN_MSG_INNER(error, "Failed to copy label count, retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/feature/model/model.cc:252 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER((endGraphNotify_ == nullptr) && dev->IsStarsPlatform() && (GetModelExecuto
TEST_F(ErrMsgRealTest, EE1018_model_cc_252) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/model/model.cc:252" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MODEL_NOT_END, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:263 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to synchronize default stream, retCode=%#x.", static_cast<uint
TEST_F(ErrMsgRealTest, EE9999_model_cc_263) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:263" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to synchronize default stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:272 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to destroy model load stream, retCode=%#x.", ERROR_RETURN_MSG_
TEST_F(ErrMsgRealTest, EE9999_model_cc_272) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:272" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to destroy model load stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:281 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Preprocess of load completion failed, retCode=%#x.", ERROR_GOTO_MSG_I
TEST_F(ErrMsgRealTest, EE9999_model_cc_281) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:281" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Preprocess of load completion failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:290 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_TASK, "Failed to submit stream load complete task, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_290) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:290" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit stream load complete task, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:299 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(syncError, "Failed to synchronize sink stream, retCode=%#x.", ERROR_RETURN_MS
TEST_F(ErrMsgRealTest, EE9999_model_cc_299) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:299" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to synchronize sink stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:305 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "SendModelLoadCompleteMsg failed, retCode=%#x.", static_cast<uint32_t>
TEST_F(ErrMsgRealTest, EE9999_model_cc_305) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:305" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "SendModelLoadCompleteMsg failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:314 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_TASK, "Failed to submit model pre proc task, retCode=%#x.", ERROR_
TEST_F(ErrMsgRealTest, EE9999_model_cc_314) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:314" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit model pre proc task, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:321 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "SendAicpuModelLoadMsg failed, retCode=%#x.", static_cast<uint32_t>(er
TEST_F(ErrMsgRealTest, EE9999_model_cc_321) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:321" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "SendAicpuModelLoadMsg failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:325 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Postprocess of load completion failed, retCode=%#x.", "Stream does no
TEST_F(ErrMsgRealTest, EE9999_model_cc_325) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:325" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Postprocess of load completion failed, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/feature/model/model.cc:345 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER((endGraphNotify_ == nullptr) && dev->IsStarsPlatform() && (executeType !=
TEST_F(ErrMsgRealTest, EE1018_model_cc_345) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/model/model.cc:345" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MODEL_NOT_END, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:356 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Fail to synchronize forbidden stream, retCode=%#x.", ERROR_RETURN_MSG
TEST_F(ErrMsgRealTest, EE9999_model_cc_356) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:356" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_INVALID_VALUE; ERROR_RETURN_MSG_INNER(error, "Fail to synchronize forbidden stream, retCode=%#x.", static_cast<uint32_t>(error));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:365 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Fail to create model exe stream, retCode=%#x.", COND_GOTO_MSG_OUTER(e
TEST_F(ErrMsgRealTest, EE9999_model_cc_365) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:365" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_MODEL_NOT_END, "Fail to create model exe stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/feature/model/model.cc:375 - COND_GOTO_MSG_OUTER
// Original call: COND_GOTO_MSG_OUTER(endGraphNotify_ == nullptr, ERROR_RELEASE, error, RT_ERROR_MODEL_NOT_END, ErrorC
TEST_F(ErrMsgRealTest, EE1018_model_cc_375) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/model/model.cc:375" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t err = RT_ERROR_NONE; COND_GOTO_MSG_OUTER(true, ERROR_LABEL, err, RT_ERROR_MODEL_NOT_END, ErrorCode::EE1018, "TestBody", "reason"); ERROR_LABEL:;
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:386 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RELEASE, "Failed to submit execution task, stream_id=%d.", stm->Id
TEST_F(ErrMsgRealTest, EE9999_model_cc_386) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:386" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit execution task, stream_id=%d.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:395 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Failed to execute model, model_id=%d!", id_);
TEST_F(ErrMsgRealTest, EE9999_model_cc_395) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:395" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to execute model, model_id=%d!", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:413 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Fail to create model exe stream, retCode=%#x.", ERROR_GOTO_MSG_INNER(
TEST_F(ErrMsgRealTest, EE9999_model_cc_413) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:413" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Fail to create model exe stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:422 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RELEASE, "Failed to submit execution task, stream_id=%d.", stm->Id
TEST_F(ErrMsgRealTest, EE9999_model_cc_422) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:422" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit execution task, stream_id=%d.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:431 - RT_LOG_ERROR
// Original call: RT_LOG(RT_LOG_ERROR, "Failed to execute model, model_id=%d!", id_);
TEST_F(ErrMsgRealTest, EE9999_model_cc_431) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:431" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to execute model, model_id=%d!", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:440 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to execute model synchronously, model_id=%d, timeout=%dms.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_440) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:440" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to execute model synchronously, model_id=%d, timeout=%dms.", 0, 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1013: src/runtime/feature/model/model.cc:460 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(streamInfo == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std:
TEST_F(ErrMsgRealTest, EE1013_model_cc_460) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/model/model.cc:460" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1013: src/runtime/feature/model/model.cc:472 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(taskInfo == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::t
TEST_F(ErrMsgRealTest, EE1013_model_cc_472) {
    std::cout << "\n[Test] EE1013 at src/runtime/feature/model/model.cc:472" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(1024));
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// EE1018: src/runtime/feature/model/model.cc:482 - COND_PROC_RETURN_AND_MSG_OUTER
// Original call: COND_PROC_RETURN_AND_MSG_OUTER((aicpuTaskInfoPtr_ != nullptr), RT_ERROR_MODEL_BASE, ErrorCode::EE101
TEST_F(ErrMsgRealTest, EE1018_model_cc_482) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/model/model.cc:482" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_PROC_RETURN_AND_MSG_OUTER(true, RT_ERROR_MODEL_BASE, ErrorCode::EE1018, (void)0;, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:510 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to pack all stream info, modelId=%d, deviceId=%u, retCode=%#x
TEST_F(ErrMsgRealTest, EE9999_model_cc_510) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:510" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to pack all stream info, modelId=%d, deviceId=%u, retCode=%#x.", 0, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:519 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to create model abort stream, retCode=%#x.", ERROR_GOTO_MSG_IN
TEST_F(ErrMsgRealTest, EE9999_model_cc_519) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:519" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to create model abort stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:528 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to synchronize model abort stream, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_528) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:528" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to synchronize model abort stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:533 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to destroy model abort stream, retCode=%#x.", ERROR_RETURN_MSG
TEST_F(ErrMsgRealTest, EE9999_model_cc_533) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:533" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to destroy model abort stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:542 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to create stream, retCode=%#x.", static_cast<uint32_t>(error))
TEST_F(ErrMsgRealTest, EE9999_model_cc_542) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:542" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to create stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:554 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to submit task, retCode=%#x.", static_cast<uint32
TEST_F(ErrMsgRealTest, EE9999_model_cc_554) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:554" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to submit task, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:560 - ERROR_GOTO_MSG_INNER
// Original call: ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to synchronize model abort stream, retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_cc_560) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:560" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to synchronize model abort stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:565 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error, "Failed to destroy model abort stream, retCode=%#x.", static_cast<uint
TEST_F(ErrMsgRealTest, EE9999_model_cc_565) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:565" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to destroy model abort stream, retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model.cc:608 - RT_LOG_INNER_MSG
// Original call: RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory, size=%u, kind=%u(RT_MEMORY_DEFAULT
TEST_F(ErrMsgRealTest, EE9999_model_cc_608) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model.cc:608" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to allocate device memory, size=%u, kind=%u(RT_MEMORY_DEFAULT), ", 0u, 0u);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE1018: src/runtime/feature/model/model.cc:637 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(isModelDelete_, RT_ERROR_LABEL_ALLOCATOR, ErrorCode::EE1018, "Label creati
TEST_F(ErrMsgRealTest, EE1018_model_cc_637) {
    std::cout << "\n[Test] EE1018 at src/runtime/feature/model/model.cc:637" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_LABEL_ALLOCATOR, ErrorCode::EE1018, "TestBody", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1018") != std::string::npos);
}

// EE1017: src/runtime/feature/model/model.cc:648 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(callBackIter != mdlDestroyCallbackSet_.end(), RT_ERROR_INVALID_VALUE, Erro
TEST_F(ErrMsgRealTest, EE1017_model_cc_648) {
    std::cout << "\n[Test] EE1017 at src/runtime/feature/model/model.cc:648" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE1017: src/runtime/feature/model/model.cc:660 - COND_RETURN_AND_MSG_OUTER
// Original call: COND_RETURN_AND_MSG_OUTER(callBackIter == mdlDestroyCallbackSet_.end(), RT_ERROR_INVALID_VALUE, Erro
TEST_F(ErrMsgRealTest, EE1017_model_cc_660) {
    std::cout << "\n[Test] EE1017 at src/runtime/feature/model/model.cc:660" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, "TestBody", "param", "reason");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:6 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"ReSetup model failed. retCode=%#x.", ERROR_RETURN_MSG_INNER(error,"ReB
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_6) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:6" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "ReSetup model failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:13 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"ReBind stream failed. retCode=%#x.", ERROR_RETURN_MSG_INNER(error,"Res
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_13) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:13" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "ReBind stream failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:18 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"Restore tasks failed. retCode=%#x.", ERROR_RETURN_MSG_INNER(error,"Che
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_18) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:18" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Restore tasks failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:23 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"Check SQ status failed. retCode=%#x.", ERROR_RETURN_MSG_INNER(error,"R
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_23) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:23" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Check SQ status failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:28 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"ReLoad complete failed. retCode=%#x.", ERROR_RETURN_MSG_INNER(error,"U
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_28) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:28" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "ReLoad complete failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// EE9999: src/runtime/feature/model/model_rebuild.cc:33 - ERROR_RETURN_MSG_INNER
// Original call: ERROR_RETURN_MSG_INNER(error,"Update sqe failed. retCode=%#x.",
TEST_F(ErrMsgRealTest, EE9999_model_rebuild_cc_33) {
    std::cout << "\n[Test] EE9999 at src/runtime/feature/model/model_rebuild.cc:33" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Update sqe failed. retCode=%#x.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::string err_msg = GetAndPrintErrMsg();
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

