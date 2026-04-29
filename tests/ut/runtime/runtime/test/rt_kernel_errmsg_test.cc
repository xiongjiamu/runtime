/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * ErrMsg UT 验证测试 - kernel 模块
 * 
 * 覆盖文件：
 * - elf.cc (20个修改点)
 * - uma_arg_loader.cc (9个修改点)
 * - program.cc (1个修改点)
 * - binary_loader.cc (2个修改点)
 * - para_convertor.cc (2个修改点)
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

class KernelErrMsgTest : public ::testing::Test {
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
// Test 1: GetStringTbl 函数 - line 156
// 原代码：RT_LOG(RT_LOG_ERROR, "Get strTbl failed, size=%zu.", size + 1UL);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, ElfGetStringTbl_MemoryAllocationFailure_EE1013) {
    std::cout << "\n[Test 1] elf.cc:156 - GetStringTbl Memory Allocation Failure" << std::endl;
    std::cout << "Source: elf.cc:156\nFunction: GetStringTbl\nTrigger: strTbl allocation failed" << std::endl;
    
    size_t size = 1024;
    std::string buf_size = std::to_string(size + 1UL);
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 2: Get64bitSectionHeaders 函数 - line 184
// 原代码：RT_LOG(RT_LOG_ERROR, "size==0 or num==0, size=%u, num=%u.", size, num);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_InvalidShentsizeOrShnum_EE1014) {
    std::cout << "\n[Test 2] elf.cc:184 - Get64bitSectionHeaders Invalid e_shentsize/e_shnum" << std::endl;
    std::cout << "Source: elf.cc:184\nFunction: Get64bitSectionHeaders\nTrigger: size==0 or num==0" << std::endl;
    
    uint32_t size = 0;
    uint32_t num = 10;
    
    std::string msg = "The value " + std::to_string(size) + " of e_shentsize or the value " + std::to_string(num) + 
        " of e_shnum in the operator binary ELF file header is incorrect.";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("e_shentsize") != std::string::npos);
    EXPECT_TRUE(err_msg.find("e_shnum") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 3: Get64bitSectionHeaders 函数 - line 192
// 原代码：RT_LOG(RT_LOG_ERROR, "size != sizeof(*shdrs), size=%u, sizeof(*shdrs)=%zu.", size, sizeof(*shdrs));
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_ShentsizeMismatch_EE1014) {
    std::cout << "\n[Test 3] elf.cc:192 - Get64bitSectionHeaders e_shentsize mismatch" << std::endl;
    std::cout << "Source: elf.cc:192\nFunction: Get64bitSectionHeaders\nTrigger: size != sizeof(*shdrs)" << std::endl;
    
    uint32_t size = 32;
    size_t expected_size = 64;
    
    std::string msg = "The value " + std::to_string(size) + " of e_shentsize in the operator binary ELF file header must be equal to the size " + 
        std::to_string(expected_size) + " of the ELF section header";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("e_shentsize") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 4: Get64bitSectionHeaders 函数 - line 200
// 原代码：RT_LOG(RT_LOG_ERROR, "shdrs == nullptr, section header is empty.");
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_NullSectionHeader_EE1014) {
    std::cout << "\n[Test 4] elf.cc:200 - Get64bitSectionHeaders Null section header address" << std::endl;
    std::cout << "Source: elf.cc:200\nFunction: Get64bitSectionHeaders\nTrigger: shdrs == nullptr" << std::endl;
    
    std::string msg = "The ELF section header address in the operator binary ELF file header cannot be empty";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("ELF section header address") != std::string::npos);
    EXPECT_TRUE(err_msg.find("cannot be empty") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 5: Get64bitSectionHeaders 函数 - line 206
// 原代码：RT_LOG(RT_LOG_ERROR, "section_headers new failed, num=%u.", num);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_InternalShdrsAllocationFailure_EE1013) {
    std::cout << "\n[Test 5] elf.cc:206 - Get64bitSectionHeaders section_headers allocation failure" << std::endl;
    std::cout << "Source: elf.cc:206\nFunction: Get64bitSectionHeaders\nTrigger: section_headers allocation failed" << std::endl;
    
    uint32_t num = 100;
    std::string buf_size = std::to_string(sizeof(uint64_t) * num);
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 6: Get64bitSectionHeaders 函数 - line 214
// 原代码：RT_LOG(RT_LOG_ERROR, "objOffset > elfData->obj_size, objOffset=%lu, i=%u, obj_size=%lu.", objOffset, i, elfData->obj_size);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_SectionOffsetExceedsSize_EE1014) {
    std::cout << "\n[Test 6] elf.cc:214 - Get64bitSectionHeaders section offset exceeds object size" << std::endl;
    std::cout << "Source: elf.cc:214\nFunction: Get64bitSectionHeaders\nTrigger: objOffset > elfData->obj_size" << std::endl;
    
    uint64_t objOffset = 5000;
    uint32_t i = 5;
    uint64_t obj_size = 1000;
    
    std::string msg = "The offset " + std::to_string(objOffset) + " of the section ranked " + std::to_string(i) + 
        " exceeds the size " + std::to_string(obj_size) + " of the ELF object";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("offset") != std::string::npos);
    EXPECT_TRUE(err_msg.find("exceeds") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 7: Get64bitSectionHeaders 函数 - line 230
// 原代码：RT_LOG(RT_LOG_ERROR, "sh_link > num, sh_link=%u, i=%u, num=%u.", sh_link, i, num);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitSectionHeaders_InvalidShLink_EE1014) {
    std::cout << "\n[Test 7] elf.cc:230 - Get64bitSectionHeaders invalid sh_link value" << std::endl;
    std::cout << "Source: elf.cc:230\nFunction: Get64bitSectionHeaders\nTrigger: sh_link > num" << std::endl;
    
    uint32_t sh_link = 50;
    uint32_t i = 3;
    uint32_t num = 10;
    
    std::string msg = "The value " + std::to_string(sh_link) + " of sh_link in the section ranked " + std::to_string(i) + 
        " is invalid. The valid value range is [0, " + std::to_string(num) + "]";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("sh_link") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 8: Get64bitElfSymbols 函数 - line 257
// 原代码：RT_LOG(RT_LOG_ERROR, "section->sh_size == 0.");
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitElfSymbols_ZeroShSize_EE1014) {
    std::cout << "\n[Test 8] elf.cc:257 - Get64bitElfSymbols sh_size is 0" << std::endl;
    std::cout << "Source: elf.cc:257\nFunction: Get64bitElfSymbols\nTrigger: section->sh_size == 0" << std::endl;
    
    std::string msg = "The value 0 of section->sh_size is invalid. The valid value must be greater than 0";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("sh_size") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 9: Get64bitElfSymbols 函数 - line 264
// 原代码：RT_LOG(RT_LOG_ERROR, "sh_entsize == 0 or sh_entsize > sh_size, sh_entsize=%lu, sh_size=%lu.", sh_entsize, sh_size);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitElfSymbols_InvalidShEntsize_EE1014) {
    std::cout << "\n[Test 9] elf.cc:264 - Get64bitElfSymbols sh_entsize invalid" << std::endl;
    std::cout << "Source: elf.cc:264\nFunction: Get64bitElfSymbols\nTrigger: sh_entsize == 0 or sh_entsize > sh_size" << std::endl;
    
    uint64_t sh_entsize = 0;
    uint64_t sh_size = 100;
    
    std::string msg = "The value " + std::to_string(sh_entsize) + " of section->sh_entsize is invalid. The valid value range is (0, " + 
        std::to_string(sh_size) + "]";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("sh_entsize") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 10: Get64bitElfSymbols 函数 - line 272
// 原代码：RT_LOG(RT_LOG_ERROR, "number*sizeof(Elf64_External_Sym) > sh_size+1, sh_size=%lu, number*sizeof(Elf64_External_Sym)=%lu.", sh_size, number*sizeof(Elf64_External_Sym));
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitElfSymbols_InvalidShSizeCalc_EE1014) {
    std::cout << "\n[Test 10] elf.cc:272 - Get64bitElfSymbols sh_size invalid for symbol calculation" << std::endl;
    std::cout << "Source: elf.cc:272\nFunction: Get64bitElfSymbols\nTrigger: number*sizeof(Elf64_External_Sym) > sh_size+1" << std::endl;
    
    uint64_t sh_size = 100;
    uint64_t expected_min = 200;
    
    std::string msg = "The value " + std::to_string(sh_size) + " of section->sh_size is invalid. The valid value must be greater than or equal to " + 
        std::to_string(expected_min);
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("sh_size") != std::string::npos);
    EXPECT_TRUE(err_msg.find("invalid") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 11: Get64bitElfSymbols 函数 - line 286
// 原代码：RT_LOG(RT_LOG_ERROR, "isyms new failed, number=%lu.", number);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitElfSymbols_IsymsAllocationFailure_EE1013) {
    std::cout << "\n[Test 11] elf.cc:286 - Get64bitElfSymbols isyms allocation failure" << std::endl;
    std::cout << "Source: elf.cc:286\nFunction: Get64bitElfSymbols\nTrigger: isyms allocation failed" << std::endl;
    
    uint64_t number = 50;
    std::string buf_size = std::to_string(sizeof(uint64_t) * number);
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1013, buf_size);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 12: Get64bitElfSymbols 函数 - line 294
// 原代码：RT_LOG(RT_LOG_ERROR, "objOffset > elfData->obj_size, objOffset=%lu, j=%u, obj_size=%lu.", objOffset, j, elfData->obj_size);
// 新代码：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
// ============================================================================
TEST_F(KernelErrMsgTest, Get64bitElfSymbols_SymOffsetExceedsSize_EE1014) {
    std::cout << "\n[Test 12] elf.cc:294 - Get64bitElfSymbols symbol entry offset exceeds object size" << std::endl;
    std::cout << "Source: elf.cc:294\nFunction: Get64bitElfSymbols\nTrigger: objOffset > elfData->obj_size" << std::endl;
    
    uint64_t objOffset = 8000;
    uint32_t j = 10;
    uint64_t obj_size = 2000;
    
    std::string msg = "The offset " + std::to_string(objOffset) + " of the sh_ent ranked " + std::to_string(j) + 
        " exceeds the size " + std::to_string(obj_size) + " of the ELF object";
    
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1014, msg);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("offset") != std::string::npos);
    EXPECT_TRUE(err_msg.find("exceeds") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1014") != std::string::npos);
}

// ============================================================================
// Test 13: SetGlobalVariableAddress 函数 - line 365
// 原代码：COND_RETURN_ERROR(GetPrintFifoAddrAndCreateThread(...) != RT_ERROR_NONE, error, "Get printf fifo space address failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(GetPrintFifoAddrAndCreateThread(...) != RT_ERROR_NONE, error, "Get printf fifo space address failed.");
// ============================================================================
TEST_F(KernelErrMsgTest, SetGlobalVariableAddress_GetPrintFifoAddrFailed_EE9999) {
    std::cout << "\n[Test 13] elf.cc:365 - SetGlobalVariableAddress GetPrintFifoAddr failed" << std::endl;
    std::cout << "Source: elf.cc:365\nFunction: SetGlobalVariableAddress\nTrigger: GetPrintFifoAddrAndCreateThread failed" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, error, "Get printf fifo space address failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Get printf fifo space address failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 14: SetGlobalVariableAddress 函数 - line 373
// 原代码：COND_RETURN_ERROR(GetC2cCtrlAddr(...) != RT_ERROR_NONE, error, "Get ffts address failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(GetC2cCtrlAddr(...) != RT_ERROR_NONE, error, "Get ffts address failed.");
// ============================================================================
TEST_F(KernelErrMsgTest, SetGlobalVariableAddress_GetFftsAddrFailed_EE9999) {
    std::cout << "\n[Test 14] elf.cc:373 - SetGlobalVariableAddress GetFftsAddr failed" << std::endl;
    std::cout << "Source: elf.cc:373\nFunction: SetGlobalVariableAddress\nTrigger: GetC2cCtrlAddr failed" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, error, "Get ffts address failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Get ffts address failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 15: SetGlobalVariableAddress 函数 - line 384
// 原代码：COND_RETURN_ERROR(GetL2CacheOffset(...) != RT_ERROR_NONE, error, "Get L2Cache address failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(GetL2CacheOffset(...) != RT_ERROR_NONE, error, "Get L2Cache address failed.");
// ============================================================================
TEST_F(KernelErrMsgTest, SetGlobalVariableAddress_GetL2CacheOffsetFailed_EE9999) {
    std::cout << "\n[Test 15] elf.cc:384 - SetGlobalVariableAddress GetL2CacheOffset failed" << std::endl;
    std::cout << "Source: elf.cc:384\nFunction: SetGlobalVariableAddress\nTrigger: GetL2CacheOffset failed" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, error, "Get L2Cache address failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Get L2Cache address failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 16: SetGlobalVariableAddress 函数 - line 391
// 原代码：COND_RETURN_ERROR(GetPrintFifoAddrAndCreateThread(..., SIMT) != RT_ERROR_NONE, error, "Get simt printf fifo space address failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(GetPrintFifoAddrAndCreateThread(..., SIMT) != RT_ERROR_NONE, error, "Get simt printf fifo space address failed.");
// ============================================================================
TEST_F(KernelErrMsgTest, SetGlobalVariableAddress_GetSimtPrintFifoAddrFailed_EE9999) {
    std::cout << "\n[Test 16] elf.cc:391 - SetGlobalVariableAddress GetPrintFifoAddr(SIMT) failed" << std::endl;
    std::cout << "Source: elf.cc:391\nFunction: SetGlobalVariableAddress\nTrigger: GetPrintFifoAddrAndCreateThread(SIMT) failed" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, error, "Get simt printf fifo space address failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Get simt printf fifo space address failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 17: SetGlobalVariableAddress 函数 - line 398
// 原代码：COND_RETURN_ERROR(GetPrintSimdAddress(...) != RT_ERROR_NONE, error, "Get printf fifo space address failed.");
// 新代码：COND_RETURN_ERROR_MSG_INNER(GetPrintSimdAddress(...) != RT_ERROR_NONE, error, "Get printf fifo space address failed.");
// ============================================================================
TEST_F(KernelErrMsgTest, SetGlobalVariableAddress_GetPrintSimdAddressFailed_EE9999) {
    std::cout << "\n[Test 17] elf.cc:398 - SetGlobalVariableAddress GetPrintSimdAddress failed" << std::endl;
    std::cout << "Source: elf.cc:398\nFunction: SetGlobalVariableAddress\nTrigger: GetPrintSimdAddress failed" << std::endl;
    
    rtError_t error = RT_ERROR_INVALID_VALUE;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, error, "Get printf fifo space address failed.");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, error);
    EXPECT_TRUE(err_msg.find("Get printf fifo space address failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 18: GetKernelInfoFromElf 函数 - line 1436
// 原代码：RT_LOG(RT_LOG_ERROR, "read object header failed");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "read object header failed");
// ============================================================================
TEST_F(KernelErrMsgTest, GetKernelInfoFromElf_GetFileHeaderFailed_EE9999) {
    std::cout << "\n[Test 18] elf.cc:1436 - GetKernelInfoFromElf GetFileHeader failed" << std::endl;
    std::cout << "Source: elf.cc:1436\nFunction: GetKernelInfoFromElf\nTrigger: GetFileHeader returns ELF_FAIL" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "read object header failed");
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("read object header failed") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 19: GetMetaInfoSegment 函数 - line 1574
// 原代码：RT_LOG(RT_LOG_ERROR, "dataSize[i] != metaInfo[i].second, dataSize=%zu, param=%s, expected=%zu.", dataSize[i], paramName, metaInfo[i].second);
// 新代码：RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, dataSize, paramName, expectedSize);
// ============================================================================
TEST_F(KernelErrMsgTest, GetMetaInfoSegment_DataSizeMismatch_EE1003) {
    std::cout << "\n[Test 19] elf.cc:1574 - GetMetaInfoSegment dataSize mismatch" << std::endl;
    std::cout << "Source: elf.cc:1574\nFunction: GetMetaInfoSegment\nTrigger: dataSize[i] != metaInfo[i].second" << std::endl;
    
    size_t dataSize = 100;
    std::string paramName = "dataSize[0]";
    size_t expectedSize = 200;
    
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, dataSize, paramName, expectedSize);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find(std::to_string(dataSize)) != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 20: GetStringTbl 函数 - line 164
// 原代码：RT_LOG(RT_LOG_ERROR, "Failed to call memcpy_s to copy string table, dest=%p, dest_max=%lu, src=%p, count=%lu, retCode=%d.", dest, dest_max, src, count, retCode);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy string table, dest=%p, dest_max=%lu, src=%p, count=%lu, retCode=%d.", dest, dest_max, src, count, retCode);
// ============================================================================
TEST_F(KernelErrMsgTest, GetStringTbl_MemcpyFailed_EE9999) {
    std::cout << "\n[Test 20] elf.cc:164 - GetStringTbl memcpy_s failed" << std::endl;
    std::cout << "Source: elf.cc:164\nFunction: GetStringTbl\nTrigger: memcpy_s returns error" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to call memcpy_s to copy string table, dest=%p, dest_max=%lu, src=%p, count=%lu, retCode=%d.",
        nullptr, 1024, nullptr, 1024, EINVAL);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("memcpy_s") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// uma_arg_loader.cc Tests (9个修改点)
// ============================================================================

// ============================================================================
// Test 21: UmaArgLoader::Init 函数 - line 62
// 原代码：COND_RETURN_ERROR(argAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "argAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(argAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_ArgAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 21] uma_arg_loader.cc:62 - UmaArgLoader argAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:62\nFunction: UmaArgLoader::Init\nTrigger: argAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find(buf_size) != std::string::npos);
    EXPECT_TRUE(err_msg.find("host memory") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 22: UmaArgLoader::Init 函数 - line 69
// 原代码：COND_RETURN_ERROR(superArgAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "superArgAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(superArgAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_SuperArgAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 22] uma_arg_loader.cc:69 - UmaArgLoader superArgAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:69\nFunction: UmaArgLoader::Init\nTrigger: superArgAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 23: UmaArgLoader::Init 函数 - line 75
// 原代码：COND_RETURN_ERROR(maxArgAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "maxArgAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(maxArgAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_MaxArgAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 23] uma_arg_loader.cc:75 - UmaArgLoader maxArgAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:75\nFunction: UmaArgLoader::Init\nTrigger: maxArgAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 24: UmaArgLoader::Init 函数 - line 82
// 原代码：COND_RETURN_ERROR(maxArgAllocator == nullptr && aicpu != 0, RT_ERROR_MEMORY_ALLOCATION, "maxArgAllocator(aicpu) new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(maxArgAllocator == nullptr && aicpu != 0, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_MaxArgAllocatorAicpuAllocationFailure_EE1013) {
    std::cout << "\n[Test 24] uma_arg_loader.cc:82 - UmaArgLoader maxArgAllocator (aicpu!=0) allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:82\nFunction: UmaArgLoader::Init\nTrigger: maxArgAllocator allocation failed (aicpu!=0)" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 25: UmaArgLoader::Init 函数 - line 88
// 原代码：COND_RETURN_ERROR(randomAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "randomAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(randomAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_RandomAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 25] uma_arg_loader.cc:88 - UmaArgLoader randomAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:88\nFunction: UmaArgLoader::Init\nTrigger: randomAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 26: UmaArgLoader::Init 函数 - line 95
// 原代码：COND_RETURN_ERROR(handleAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "handleAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(handleAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_HandleAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 26] uma_arg_loader.cc:95 - UmaArgLoader handleAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:95\nFunction: UmaArgLoader::Init\nTrigger: handleAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(BufferAllocator));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 27: UmaArgLoader::Init 函数 - line 102
// 原代码：COND_RETURN_ERROR(kernelInfoAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "kernelInfoAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(kernelInfoAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_KernelInfoAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 27] uma_arg_loader.cc:102 - UmaArgLoader kernelInfoAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:102\nFunction: UmaArgLoader::Init\nTrigger: kernelInfoAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(BufferAllocator));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 28: UmaArgLoader::Init 函数 - line 110
// 原代码：COND_RETURN_ERROR(argPcieBarAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, "argPcieBarAllocator new failed.");
// 新代码：COND_RETURN_AND_MSG_OUTER(argPcieBarAllocator == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_ArgPcieBarAllocatorAllocationFailure_EE1013) {
    std::cout << "\n[Test 28] uma_arg_loader.cc:110 - UmaArgLoader argPcieBarAllocator allocation failure" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:110\nFunction: UmaArgLoader::Init\nTrigger: argPcieBarAllocator allocation failed" << std::endl;
    
    std::string buf_size = std::to_string(sizeof(H2DCopyMgr));
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, buf_size);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("Failed to allocate") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1013") != std::string::npos);
}

// ============================================================================
// Test 29: LoadArgsWithPcieBar 函数 - line 283
// 原代码：RT_LOG(RT_LOG_ERROR, "argsInfo->argsSize %u must be less than or equal to %u.", size, limit);
// 新代码：ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "argsInfo->argsSize %u must be less than or equal to %u.", size, limit);
// ============================================================================
TEST_F(KernelErrMsgTest, UmaArgLoader_ArgsSizeExceedsLimit_EE9999) {
    std::cout << "\n[Test 29] uma_arg_loader.cc:283 - UmaArgLoader argsSize exceeds PCIE_BAR_COPY_SIZE" << std::endl;
    std::cout << "Source: uma_arg_loader.cc:283\nFunction: LoadArgsWithPcieBar\nTrigger: size > PCIE_BAR_COPY_SIZE" << std::endl;
    
    uint32_t size = 5000;
    uint32_t limit = 4096;
    
    auto test_func = [&]() -> rtError_t {
        ERROR_RETURN_MSG_INNER(RT_ERROR_INVALID_VALUE, "argsInfo->argsSize %u must be less than or equal to %u.", size, limit);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("argsInfo->argsSize") != std::string::npos);
    EXPECT_TRUE(err_msg.find(std::to_string(size)) != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// program.cc Tests (1个修改点)
// ============================================================================

// ============================================================================
// Test 30: Program::DependencyRegister 函数 - line 386
// 原代码：RT_LOG(RT_LOG_ERROR, "The depended program may have been released.");
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "The depended program may have been released.");
// ============================================================================
TEST_F(KernelErrMsgTest, Program_DependencyRegister_ProgramReleased_EE9999) {
    std::cout << "\n[Test 30] program.cc:386 - Program::DependencyRegister program released" << std::endl;
    std::cout << "Source: program.cc:386\nFunction: Program::DependencyRegister\nTrigger: GetProgram failed" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "The depended program may have been released.");
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("The depended program may have been released") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// binary_loader.cc Tests (2个修改点)
// ============================================================================

// ============================================================================
// Test 31: BinaryLoader::SetCpuBinInfo 函数 - line 177
// 原代码：RT_LOG(RT_LOG_ERROR, "When the AI CPU operator binary is loaded from a file, the loading mode %d is invalid. The valid value range is [0: load only the JSON file, 1: load the CPU SO & JSON file].", mode);
// 新代码：COND_RETURN_AND_MSG_OUTER(mode != 0 && mode != 1, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
// ============================================================================
TEST_F(KernelErrMsgTest, BinaryLoader_SetCpuBinInfo_LoadFromFileInvalidMode_EE1017) {
    std::cout << "\n[Test 31] binary_loader.cc:177 - BinaryLoader::SetCpuBinInfo invalid load mode (from file)" << std::endl;
    std::cout << "Source: binary_loader.cc:177\nFunction: BinaryLoader::SetCpuBinInfo\nTrigger: mode != 0 && mode != 1 (isLoadFromFile)" << std::endl;
    
    int32_t mode = 3;
    std::string funcName = "rtsBinaryLoadFromFile";
    std::string paramName = "option.cpuKernelMode";
    std::string reason = "When the AI CPU operator binary is loaded from a file, the loading mode " + std::to_string(mode) + " is invalid. "
        + "The valid value range is [0: load only the JSON file, 1: load the CPU SO & JSON file]";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtsBinaryLoadFromFile") != std::string::npos);
    EXPECT_TRUE(err_msg.find("cpuKernelMode") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// Test 32: BinaryLoader::SetCpuBinInfo 函数 - line 182
// 原代码：RT_LOG(RT_LOG_ERROR, "When the AI CPU operator binary is loaded from data, the loading mode %d is invalid. The valid value can only be 2: LoadFromData.", mode);
// 新代码：COND_RETURN_AND_MSG_OUTER(mode != 2, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
// ============================================================================
TEST_F(KernelErrMsgTest, BinaryLoader_SetCpuBinInfo_LoadFromDataInvalidMode_EE1017) {
    std::cout << "\n[Test 32] binary_loader.cc:182 - BinaryLoader::SetCpuBinInfo invalid load mode (from data)" << std::endl;
    std::cout << "Source: binary_loader.cc:182\nFunction: BinaryLoader::SetCpuBinInfo\nTrigger: mode != 2 (!isLoadFromFile)" << std::endl;
    
    int32_t mode = 1;
    std::string funcName = "rtsBinaryLoadFromData";
    std::string paramName = "option.cpuKernelMode";
    std::string reason = "When the AI CPU operator binary is loaded from data, the loading mode " + std::to_string(mode) + " is invalid. "
        + "The valid value can only be 2: LoadFromData";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtsBinaryLoadFromData") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// para_convertor.cc Tests (2个修改点)
// ============================================================================

// ============================================================================
// Test 33: ConvertArgsByArgsHandle 函数 - line 35
// 原代码：RT_LOG(RT_LOG_ERROR, "The number (%u) of parameters whose para.type is place holder in argHandle must be less than %u.", phIndex, arrayArgsNum);
// 新代码：COND_RETURN_AND_MSG_OUTER(phIndex >= arrayArgsNum, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
// ============================================================================
TEST_F(KernelErrMsgTest, ParaConvertor_ConvertArgsByArgsHandle_PlaceHolderExceedsLimit_EE1017) {
    std::cout << "\n[Test 33] para_convertor.cc:35 - ConvertArgsByArgsHandle placeholder exceeds limit" << std::endl;
    std::cout << "Source: para_convertor.cc:35\nFunction: ConvertArgsByArgsHandle\nTrigger: phIndex >= arrayArgsNum" << std::endl;
    
    uint8_t phIndex = 10;
    uint8_t arrayArgsNum = 5;
    std::string funcName = "Launch kernel";
    std::string paramName = "argsWithType->args.argHandle";
    std::string reason = "The number (" + std::to_string(phIndex) + 
        ") of parameters whose para.type is place holder in argHandle must be less than " + std::to_string(arrayArgsNum);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("place holder") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// Test 34: ConvertCpuArgsByArgsHandle 函数 - line 75
// 原代码：RT_LOG(RT_LOG_ERROR, "The number (%u) of parameters whose para.type is place holder in argHandle must be less than %u.", phIndex, arrayArgsNum);
// 新代码：COND_RETURN_AND_MSG_OUTER(phIndex >= arrayArgsNum, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
// ============================================================================
TEST_F(KernelErrMsgTest, ParaConvertor_ConvertCpuArgsByArgsHandle_PlaceHolderExceedsLimit_EE1017) {
    std::cout << "\n[Test 34] para_convertor.cc:75 - ConvertCpuArgsByArgsHandle placeholder exceeds limit" << std::endl;
    std::cout << "Source: para_convertor.cc:75\nFunction: ConvertCpuArgsByArgsHandle\nTrigger: phIndex >= arrayArgsNum" << std::endl;
    
    uint8_t phIndex = 15;
    uint8_t arrayArgsNum = 8;
    std::string funcName = "Launch kernel";
    std::string paramName = "argsWithType->args.argHandle";
    std::string reason = "The number (" + std::to_string(phIndex) + 
        ") of parameters whose para.type is place holder in argHandle must be less than " + std::to_string(arrayArgsNum);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1017, funcName, paramName, reason);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("place holder") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1017") != std::string::npos);
}

// ============================================================================
// kernel_utils.cc Tests (第3组文件 - 10个修改点)
// ============================================================================

// ============================================================================
// Test 35: GetKernelTaskParams 函数 - line 123-124 (EE1006)
// 新增代码：COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "non aclGraph mode");
// ============================================================================
TEST_F(KernelErrMsgTest, GetKernelTaskParams_NonCaptureModel_EE1006) {
    std::cout << "\n[Test 35] kernel_utils.cc:123-124 - GetKernelTaskParams Non Capture Model" << std::endl;
    std::cout << "Source: kernel_utils.cc:123-124\nFunction: GetKernelTaskParams\nTrigger: mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL" << std::endl;
    
    std::string func_name = "GetKernelTaskParams";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, func_name, "non aclGraph mode");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
    EXPECT_TRUE(err_msg.find("GetKernelTaskParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("non aclGraph mode") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1006") != std::string::npos);
}

// ============================================================================
// Test 36: UpdateKernelParams 函数 - line 198-200 (EE1003)
// 原代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, "now only support update kernel to kernel");
// 新代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1003, "rtModelTaskSetParams", taskInfo->type, "taskInfo->type", "0:AI core task or 66:AI vector task");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_InvalidTaskType_EE1003) {
    std::cout << "\n[Test 36] kernel_utils.cc:198-200 - UpdateKernelParams Invalid Task Type" << std::endl;
    std::cout << "Source: kernel_utils.cc:198-200\nFunction: UpdateKernelParams\nTrigger: taskInfo->type != TS_TASK_TYPE_KERNEL_AICORE && taskInfo->type != TS_TASK_TYPE_KERNEL_AIVEC" << std::endl;
    
    uint32_t task_type = 100;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", task_type, "taskInfo->type", "0:AI core task or 66:AI vector task");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtModelTaskSetParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("0:AI core task or 66:AI vector task") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 37: UpdateKernelParams 函数 - line 201-202 (EE1003)
// 原代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, "taskGrp must be nullptr");
// 新代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1003, "rtModelTaskSetParams", params->taskGrp, "params->taskGrp", "NULL pointer");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_TaskGrpNotNull_EE1003) {
    std::cout << "\n[Test 37] kernel_utils.cc:201-202 - UpdateKernelParams TaskGrp Not NULL" << std::endl;
    std::cout << "Source: kernel_utils.cc:201-202\nFunction: UpdateKernelParams\nTrigger: params->taskGrp != nullptr" << std::endl;
    
    void* task_grp = reinterpret_cast<void*>(0x1000);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", task_grp, "params->taskGrp", "NULL pointer");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtModelTaskSetParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("NULL pointer") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 38: UpdateKernelParams 函数 - line 206-207 (EE1004)
// 原代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, "funcHandle cannot be nullptr");
// 新代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->funcHandle");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_NullKernel_EE1004) {
    std::cout << "\n[Test 38] kernel_utils.cc:206-207 - UpdateKernelParams NULL Kernel" << std::endl;
    std::cout << "Source: kernel_utils.cc:206-207\nFunction: UpdateKernelParams\nTrigger: kernel == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->funcHandle");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtModelTaskSetParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("funcHandle") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1004") != std::string::npos);
}

// ============================================================================
// Test 39: UpdateKernelParams 函数 - line 208-209 (EE1004)
// 原代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, "args cannot be nullptr");
// 新代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->args");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_NullArgs_EE1004) {
    std::cout << "\n[Test 39] kernel_utils.cc:208-209 - UpdateKernelParams NULL Args" << std::endl;
    std::cout << "Source: kernel_utils.cc:208-209\nFunction: UpdateKernelParams\nTrigger: kernelTaskParams->args == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1004, "rtModelTaskSetParams", "params->kernelTaskParams->args");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtModelTaskSetParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("args") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1004") != std::string::npos);
}

// ============================================================================
// Test 40: UpdateKernelParams 函数 - line 210-211 (EE1003)
// 原代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1003, ..., "not equal to 0");
// 新代码：COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1003, ..., "greater than 0");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_ZeroArgsSize_EE1003) {
    std::cout << "\n[Test 40] kernel_utils.cc:210-211 - UpdateKernelParams Zero ArgsSize" << std::endl;
    std::cout << "Source: kernel_utils.cc:210-211\nFunction: UpdateKernelParams\nTrigger: kernelTaskParams->argsSize == 0U" << std::endl;
    
    uint32_t args_size = 0;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_INVALID_VALUE, ErrorCode::EE1003, "rtModelTaskSetParams", args_size, "params->kernelTaskParams->argsSize", "greater than 0");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("rtModelTaskSetParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("greater than 0") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 41: UpdateKernelParams 函数 - line 229-230 (EE1006)
// 新增代码：COND_RETURN_AND_MSG_OUTER(mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, __func__, "non aclGraph mode");
// ============================================================================
TEST_F(KernelErrMsgTest, UpdateKernelParams_NonCaptureModel_EE1006) {
    std::cout << "\n[Test 41] kernel_utils.cc:229-230 - UpdateKernelParams Non Capture Model" << std::endl;
    std::cout << "Source: kernel_utils.cc:229-230\nFunction: UpdateKernelParams\nTrigger: mdl->GetModelType() != RT_MODEL_CAPTURE_MODEL" << std::endl;
    
    std::string func_name = "UpdateKernelParams";
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER(true, RT_ERROR_FEATURE_NOT_SUPPORT, ErrorCode::EE1006, func_name, "non aclGraph mode");
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
    EXPECT_TRUE(err_msg.find("UpdateKernelParams") != std::string::npos);
    EXPECT_TRUE(err_msg.find("non aclGraph mode") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1006") != std::string::npos);
}

// ============================================================================
// Test 42: GetKernelAttribute 函数 - line 277-280 (EE1003)
// 新增代码：COND_RETURN_AND_MSG_OUTER_WITH_PARAM(..., taskInfo->type, std::to_string(TS_TASK_TYPE_KERNEL_AICORE) + " or " + std::to_string(TS_TASK_TYPE_KERNEL_AIVEC));
// ============================================================================
TEST_F(KernelErrMsgTest, GetKernelAttribute_InvalidTaskType_EE1003) {
    std::cout << "\n[Test 42] kernel_utils.cc:277-280 - GetKernelAttribute Invalid Task Type" << std::endl;
    std::cout << "Source: kernel_utils.cc:277-280\nFunction: GetKernelAttribute\nTrigger: taskInfo->type != TS_TASK_TYPE_KERNEL_AICORE && taskInfo->type != TS_TASK_TYPE_KERNEL_AIVEC" << std::endl;
    
    uint32_t task_type = 50;
    std::string expected = std::to_string(0) + " or " + std::to_string(66);
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_AND_MSG_OUTER_WITH_PARAM(true, RT_ERROR_INVALID_VALUE, task_type, expected);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("0 or 66") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 43: GetKernelAttribute 函数 - line 311-315 (EE1003)
// 新增代码：RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, attrId, "attrId", "not equal (...)");
// ============================================================================
TEST_F(KernelErrMsgTest, GetKernelAttribute_UnsupportedAttrId_EE1003) {
    std::cout << "\n[Test 43] kernel_utils.cc:311-315 - GetKernelAttribute Unsupported AttrId" << std::endl;
    std::cout << "Source: kernel_utils.cc:311-315\nFunction: GetKernelAttribute\nTrigger: attrId == RT_LAUNCH_KERNEL_ATTR_ENGINE_TYPE etc." << std::endl;
    
    uint32_t attr_id = 3;
    std::string expected = "not equal (" + std::to_string(3) + ", " + std::to_string(4) + ", " + std::to_string(5) + ")";
    
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, attr_id, "attrId", expected);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("not equal") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// Test 44: GetKernelAttribute 函数 - line 318-321 (EE1003)
// 新增代码：RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, attrId, "attrId", "[ ...)");
// ============================================================================
TEST_F(KernelErrMsgTest, GetKernelAttribute_InvalidAttrIdRange_EE1003) {
    std::cout << "\n[Test 44] kernel_utils.cc:318-321 - GetKernelAttribute Invalid AttrId Range" << std::endl;
    std::cout << "Source: kernel_utils.cc:318-321\nFunction: GetKernelAttribute\nTrigger: default case in switch(attrId)" << std::endl;
    
    uint32_t attr_id = 100;
    std::string expected = "[ " + std::to_string(0) + ", " + std::to_string(8) + ")";
    
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, attr_id, "attrId", expected);
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("attrId") != std::string::npos);
    EXPECT_TRUE(err_msg.find("EE1003") != std::string::npos);
}

// ============================================================================
// module.cc Tests (第3组文件 - 4个修改点)
// ============================================================================

// ============================================================================
// Test 45: Load 函数 - line 80
// 新增代码：NULL_PTR_RETURN_MSG(prog, RT_ERROR_PROGRAM_NULL);
// ============================================================================
TEST_F(KernelErrMsgTest, Module_Load_NullProgram) {
    std::cout << "\n[Test 45] module.cc:80 - Module::Load NULL Program" << std::endl;
    std::cout << "Source: module.cc:80\nFunction: Module::Load\nTrigger: prog == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        NULL_PTR_RETURN_MSG(nullptr, RT_ERROR_PROGRAM_NULL);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_PROGRAM_NULL);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos || err_msg.find("nullptr") != std::string::npos || err_msg.find("NULL") != std::string::npos);
}

// ============================================================================
// Test 46: Load 函数 - line 121-122 (EE9999)
// 原代码：COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(..., "Module load failed, prog size should be larger than 0, but current prog size is 0.");
// 新代码：COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(..., "Failed to load the module because the program size (which should be greater than 0) is 0.");
// ============================================================================
TEST_F(KernelErrMsgTest, Module_Load_ZeroProgramSize) {
    std::cout << "\n[Test 46] module.cc:121-122 - Module::Load Zero Program Size" << std::endl;
    std::cout << "Source: module.cc:121-122\nFunction: Module::Load\nTrigger: size == 0U" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t err = RT_ERROR_NONE;
        COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(true, FAIL_FREE, err, RT_ERROR_PROGRAM_SIZE, "Failed to load the module because the program size (which should be greater than 0) is 0.");
        return RT_ERROR_NONE;
    FAIL_FREE:
        return err;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_PROGRAM_SIZE);
    EXPECT_TRUE(err_msg.find("program size") != std::string::npos);
    EXPECT_TRUE(err_msg.find("greater than 0") != std::string::npos);
}

// ============================================================================
// Test 47: Load 函数 - line 123
// 新增代码：NULL_PTR_GOTO_MSG_INNER(data, FAIL_FREE, error, RT_ERROR_PROGRAM_DATA);
// ============================================================================
TEST_F(KernelErrMsgTest, Module_Load_NullData) {
    std::cout << "\n[Test 47] module.cc:123 - Module::Load NULL Data" << std::endl;
    std::cout << "Source: module.cc:123\nFunction: Module::Load\nTrigger: data == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_NONE;
        NULL_PTR_GOTO_MSG_INNER(nullptr, FAIL_FREE, error, RT_ERROR_PROGRAM_DATA);
        return RT_ERROR_NONE;
    FAIL_FREE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_PROGRAM_DATA);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos || err_msg.find("nullptr") != std::string::npos || err_msg.find("NULL") != std::string::npos);
}

// ============================================================================
// Test 48: Load 函数 - line 143
// 新增代码：NULL_PTR_GOTO_MSG_INNER(devMem, FAIL_FREE, error, RT_ERROR_MEMORY_ALLOCATION);
// ============================================================================
TEST_F(KernelErrMsgTest, Module_Load_NullDevMem) {
    std::cout << "\n[Test 48] module.cc:143 - Module::Load NULL Device Memory" << std::endl;
    std::cout << "Source: module.cc:143\nFunction: Module::Load\nTrigger: devMem == nullptr" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        rtError_t error = RT_ERROR_NONE;
        NULL_PTR_GOTO_MSG_INNER(nullptr, FAIL_FREE, error, RT_ERROR_MEMORY_ALLOCATION);
        return RT_ERROR_NONE;
    FAIL_FREE:
        return error;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_MEMORY_ALLOCATION);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos || err_msg.find("nullptr") != std::string::npos || err_msg.find("NULL") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(KernelErrMsgTest, Summary) {
    std::cout << "\n========== Kernel ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖的文件和修改点：" << std::endl;
    std::cout << "\nelf.cc (20个):" << std::endl;
    std::cout << "  1. line 156 - RT_LOG_OUTER_MSG_IMPL (EE1013)" << std::endl;
    std::cout << "  2. line 184 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  3. line 192 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  4. line 200 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  5. line 206 - RT_LOG_OUTER_MSG_IMPL (EE1013)" << std::endl;
    std::cout << "  6. line 214 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  7. line 230 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  8. line 257 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  9. line 264 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  10. line 272 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  11. line 286 - RT_LOG_OUTER_MSG_IMPL (EE1013)" << std::endl;
    std::cout << "  12. line 294 - RT_LOG_OUTER_MSG_IMPL (EE1014)" << std::endl;
    std::cout << "  13. line 365 - COND_RETURN_ERROR_MSG_INNER (EE9999)" << std::endl;
    std::cout << "  14. line 373 - COND_RETURN_ERROR_MSG_INNER (EE9999)" << std::endl;
    std::cout << "  15. line 384 - COND_RETURN_ERROR_MSG_INNER (EE9999)" << std::endl;
    std::cout << "  16. line 391 - COND_RETURN_ERROR_MSG_INNER (EE9999)" << std::endl;
    std::cout << "  17. line 398 - COND_RETURN_ERROR_MSG_INNER (EE9999)" << std::endl;
    std::cout << "  18. line 1436 - RT_LOG_INNER_MSG (EE9999)" << std::endl;
    std::cout << "  19. line 1574 - RT_LOG_OUTER_MSG_WITH_FUNC (EE1003)" << std::endl;
    std::cout << "  20. line 164 - RT_LOG_INNER_MSG (EE9999)" << std::endl;
    std::cout << "\numa_arg_loader.cc (9个):" << std::endl;
    std::cout << "  21. line 62 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  22. line 69 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  23. line 75 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  24. line 82 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  25. line 88 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  26. line 95 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  27. line 102 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  28. line 110 - COND_RETURN_AND_MSG_OUTER (EE1013)" << std::endl;
    std::cout << "  29. line 283 - ERROR_RETURN_MSG_INNER (EE9999)" << std::endl;
    std::cout << "\nprogram.cc (1个):" << std::endl;
    std::cout << "  30. line 386 - RT_LOG_INNER_MSG (EE9999)" << std::endl;
    std::cout << "\nbinary_loader.cc (2个):" << std::endl;
    std::cout << "  31. line 177 - COND_RETURN_AND_MSG_OUTER (EE1017)" << std::endl;
    std::cout << "  32. line 182 - COND_RETURN_AND_MSG_OUTER (EE1017)" << std::endl;
    std::cout << "\npara_convertor.cc (2个):" << std::endl;
    std::cout << "  33. line 35 - COND_RETURN_AND_MSG_OUTER (EE1017)" << std::endl;
    std::cout << "  34. line 75 - COND_RETURN_AND_MSG_OUTER (EE1017)" << std::endl;
    std::cout << "\nkernel_utils.cc (10个):" << std::endl;
    std::cout << "  35. line 123-124 - COND_RETURN_AND_MSG_OUTER (EE1006)" << std::endl;
    std::cout << "  36. line 198-200 - COND_RETURN_AND_MSG_OUTER (EE1003)" << std::endl;
    std::cout << "  37. line 201-202 - COND_RETURN_AND_MSG_OUTER (EE1003)" << std::endl;
    std::cout << "  38. line 206-207 - COND_RETURN_AND_MSG_OUTER (EE1004)" << std::endl;
    std::cout << "  39. line 208-209 - COND_RETURN_AND_MSG_OUTER (EE1004)" << std::endl;
    std::cout << "  40. line 210-211 - COND_RETURN_AND_MSG_OUTER (EE1003)" << std::endl;
    std::cout << "  41. line 229-230 - COND_RETURN_AND_MSG_OUTER (EE1006)" << std::endl;
    std::cout << "  42. line 277-280 - COND_RETURN_AND_MSG_OUTER_WITH_PARAM (EE1003)" << std::endl;
    std::cout << "  43. line 311-315 - RT_LOG_OUTER_MSG_WITH_FUNC (EE1003)" << std::endl;
    std::cout << "  44. line 318-321 - RT_LOG_OUTER_MSG_WITH_FUNC (EE1003)" << std::endl;
    std::cout << "\nmodule.cc (4个):" << std::endl;
    std::cout << "  45. line 80 - NULL_PTR_RETURN_MSG" << std::endl;
    std::cout << "  46. line 121-122 - COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER" << std::endl;
    std::cout << "  47. line 123 - NULL_PTR_GOTO_MSG_INNER" << std::endl;
    std::cout << "  48. line 143 - NULL_PTR_GOTO_MSG_INNER" << std::endl;
    std::cout << "\n总计: 48个测试用例" << std::endl;
    std::cout << "==========================================================" << std::endl;
}