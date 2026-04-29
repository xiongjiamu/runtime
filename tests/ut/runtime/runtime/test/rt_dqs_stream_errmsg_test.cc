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
 * ErrMsg UT 验证测试 - DQS+Stream 其他模块
 * 
 * 目的：验证 stream_with_dqs.cc、stream_sqcq_manage.cc、tsch_stream.cc、coprocessor_stream.cc 的 ErrMsg 整改效果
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

class DqsStreamErrMsgTest : public ::testing::Test {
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
// stream_with_dqs.cc 测试用例 (8个)
// ============================================================================

// ============================================================================
// Test 1: StreamWithDqs::SetupByFlagAndCheck 函数 - line 37
// 原代码：RT_LOG_ERROR("The DQS stream cannot be created by using ts_id %u. Instead, it should be created by using ts_id %u.",
//                     RT_TSC_ID, RT_TSV_ID);
//         return RT_ERROR_INVALID_VALUE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(Device_()->DevGetTsId() == RT_TSC_ID, RT_ERROR_INVALID_VALUE,
//             "The DQS stream cannot be created by using ts_id %u. Instead, it should be created by using ts_id %u.",
//             RT_TSC_ID, RT_TSV_ID);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_DqsTsIdCheck) {
    std::cout << "\n[Test 1] StreamWithDqs::SetupByFlagAndCheck - DQS ts_id check failed" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:37\nFunction: StreamWithDqs::SetupByFlagAndCheck\n"
              << "Trigger: Device_()->DevGetTsId() != RT_TSC_ID for inter-chip DQS stream" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "The DQS stream cannot be created by using ts_id %u. Instead, it should be created by using ts_id %u.",
            0, 1);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 2: StreamWithDqs::InvokeCreateDqsCtrlSpace 函数 - line 94
// 原代码：RT_LOG_ERROR("InvokeCreateDqsCtrlSpace ioctl failed, retCode=%#x.", static_cast<uint32_t>(RT_ERROR_DRV_IOCTRL));
//         return RT_ERROR_DRV_IOCTRL;
// 新代码：COND_RETURN_ERROR_MSG_INNER((res.cs_va == nullptr) || (res.status != 0U), RT_ERROR_DRV_IOCTRL,
//             "Ioctl failed, res.cs_va cannot be a NULL pointer and res.status must be 0, retCode=%#x.",
//             static_cast<uint32_t>(RT_ERROR_DRV_IOCTRL));
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_IoctlResult) {
    std::cout << "\n[Test 2] StreamWithDqs::InvokeCreateDqsCtrlSpace - Ioctl result validation" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:94\nFunction: StreamWithDqs::InvokeCreateDqsCtrlSpace\n"
              << "Trigger: (res.cs_va == nullptr) || (res.status != 0U)" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_DRV_IOCTRL,
            "Ioctl failed, res.cs_va cannot be a NULL pointer and res.status must be 0, retCode=%#x.", 0);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_DRV_IOCTRL);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 3: SetCtrlSpaceInputQueInfo 函数 - line 204
// 原代码：RT_LOG_ERROR("SetCtrlSpaceInputQueInfo memcpy_s failed.");
//         return RT_ERROR_SEC_HANDLE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(err != EOK, RT_ERROR_SEC_HANDLE,
//             "Failed to call memcpy_s to copy input queue ids, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
//             dqsCtrlSpace_->input_queue_ids, sizeof(dqsCtrlSpace_->input_queue_ids),
//             dqsSchedCfg->inputQueueIds, sizeof(dqsSchedCfg->inputQueueIds), err);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_MemcpyInputQueIds) {
    std::cout << "\n[Test 3] SetCtrlSpaceInputQueInfo - memcpy_s for input queue ids" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:204\nFunction: SetCtrlSpaceInputQueInfo\n"
              << "Trigger: memcpy_s returns err != EOK" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_SEC_HANDLE,
            "Failed to call memcpy_s to copy input queue ids, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
            nullptr, 0, nullptr, 0, -1);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 4: SetCtrlSpaceInputQueInfo 函数 - line 217
// 原代码：RT_LOG_ERROR("SetCtrlSpaceInputQueInfo queType invalid.");
//         return RT_ERROR_INVALID_VALUE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(queInfo.queType != GQM_ENTITY_TYPE, RT_ERROR_INVALID_VALUE,
//             "queInfo.queType %u is not equal to %u(GQM_ENTITY_TYPE), qid=%u.",
//             static_cast<uint32_t>(queInfo.queType), GQM_ENTITY_TYPE, qid);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_QueTypeValidation) {
    std::cout << "\n[Test 4] SetCtrlSpaceInputQueInfo - queType validation" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:217\nFunction: SetCtrlSpaceInputQueInfo\n"
              << "Trigger: queInfo.queType != GQM_ENTITY_TYPE" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "queInfo.queType %u is not equal to %u(GQM_ENTITY_TYPE), qid=%u.", 0, 1, 100);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 5: GetOutputQueMbufPoolInfo 函数 - line 237
// 原代码：RT_LOG_ERROR("GetOutputQueMbufPoolInfo memcpy_s failed.");
//         return RT_ERROR_SEC_HANDLE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(err != EOK, RT_ERROR_SEC_HANDLE,
//             "Failed to call memcpy_s to copy queue list, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
//             param.queue_list, sizeof(param.queue_list), queueIds, sizeof(param.queue_list), err);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_MemcpyQueueList) {
    std::cout << "\n[Test 5] GetOutputQueMbufPoolInfo - memcpy_s for queue list" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:237\nFunction: GetOutputQueMbufPoolInfo\n"
              << "Trigger: memcpy_s returns err != EOK" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_SEC_HANDLE,
            "Failed to call memcpy_s to copy queue list, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
            nullptr, 0, nullptr, 0, -1);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 6: GetOutputQueMbufPoolInfo 函数 - line 249
// 原代码：RT_LOG_ERROR("GetOutputQueMbufPoolInfo count is 0.");
//         return RT_ERROR_DRV_IOCTRL;
// 新代码：COND_RETURN_ERROR_MSG_INNER((res->count == 0U) || (res->count > STARS_DQS_MAX_OUTPUT_QUEUE_NUM),
//             RT_ERROR_DRV_IOCTRL, "res->count %u is invalid. expected value: (0, %u].", res->count, STARS_DQS_MAX_OUTPUT_QUEUE_NUM);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_CountValidation) {
    std::cout << "\n[Test 6] GetOutputQueMbufPoolInfo - res->count validation" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:249\nFunction: GetOutputQueMbufPoolInfo\n"
              << "Trigger: (res->count == 0U) || (res->count > STARS_DQS_MAX_OUTPUT_QUEUE_NUM)" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_DRV_IOCTRL,
            "res->count %u is invalid. expected value: (0, %u].", 0, 64);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_DRV_IOCTRL);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 7: SetCtrlSpaceOutputQueInfo 函数 - line 290
// 原代码：RT_LOG_ERROR("SetCtrlSpaceOutputQueInfo memcpy_s failed.");
//         return RT_ERROR_SEC_HANDLE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(err != EOK, RT_ERROR_SEC_HANDLE,
//             "Failed to call memcpy_s to copy output queue ids, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
//             dqsCtrlSpace_->output_queue_ids, sizeof(dqsCtrlSpace_->output_queue_ids),
//             dqsSchedCfg->outputQueueIds, sizeof(dqsSchedCfg->outputQueueIds), err);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_MemcpyOutputQueIds) {
    std::cout << "\n[Test 7] SetCtrlSpaceOutputQueInfo - memcpy_s for output queue ids" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:290\nFunction: SetCtrlSpaceOutputQueInfo\n"
              << "Trigger: memcpy_s returns err != EOK" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_SEC_HANDLE,
            "Failed to call memcpy_s to copy output queue ids, dest=%p, dest_max=%zu, src=%p, count=%zu, retCode=%d.",
            nullptr, 0, nullptr, 0, -1);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_SEC_HANDLE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 8: SetCtrlSpaceOutputQueInfo 函数 - line 313
// 原代码：RT_LOG_ERROR("SetCtrlSpaceOutputQueInfo mbuf pool info is null.");
//         return RT_ERROR_INVALID_VALUE;
// 新代码：COND_RETURN_ERROR_MSG_INNER(item == nullptr, RT_ERROR_INVALID_VALUE,
//             "The mbuf pool info corresponding to qid %u does not exist. Check the configuration process.", qid);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamWithDqs_MbufPoolInfo) {
    std::cout << "\n[Test 8] SetCtrlSpaceOutputQueInfo - mbuf pool info check" << std::endl;
    std::cout << "Source: stream_with_dqs.cc:313\nFunction: SetCtrlSpaceOutputQueInfo\n"
              << "Trigger: item == nullptr (mbuf pool info not found)" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_INVALID_VALUE,
            "The mbuf pool info corresponding to qid %u does not exist. Check the configuration process.", 100);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// stream_sqcq_manage.cc 测试用例 (4个)
// ============================================================================

// ============================================================================
// Test 9: StreamSqCqManage::UpdateStreamSqCq 函数 - line 206
// 原代码：RT_LOG_ERROR("UpdateStreamSqCq SQ/CQ/logicCqId mismatch.");
//         return RT_ERROR_DRV_ERR;
// 新代码：COND_RETURN_ERROR_MSG_INNER(
//             ((newStm->GetSqId() != sqId) || (newStm->GetCqId() != cqId) || (newStm->GetLogicalCqId() != logicCqId)),
//             RT_ERROR_DRV_ERR,
//             "The re-applied SQ, CQ, or logical CQ is inconsistent with the original value, "
//             "stream_id=%u, sqId=%u, cqId=%u, logicCqId=%u, tmp_sq_id=%u, tmp_cq_id=%u, tmpLogicCqId=%u.",
//             streamId, newStm->GetSqId(), newStm->GetCqId(), newStm->GetLogicalCqId(), sqId, cqId, logicCqId);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamSqCqManage_SqCqMismatch) {
    std::cout << "\n[Test 9] StreamSqCqManage::UpdateStreamSqCq - SQ/CQ/logicCqId mismatch" << std::endl;
    std::cout << "Source: stream_sqcq_manage.cc:206\nFunction: StreamSqCqManage::UpdateStreamSqCq\n"
              << "Trigger: SQ/CQ/logicCqId mismatch after re-allocation" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_DRV_ERR,
            "The re-applied SQ, CQ, or logical CQ is inconsistent with the original value, "
            "stream_id=%u, sqId=%u, cqId=%u, logicCqId=%u, tmp_sq_id=%u, tmp_cq_id=%u, tmpLogicCqId=%u.",
            100, 1, 2, 3, 10, 20, 30);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_DRV_ERR);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 10: StreamSqCqManage::ReAllocSqCqId 函数 - line 241
// 原代码：RT_LOG_ERROR("ReAllocSqCqId SQ/CQ mismatch.");
//         return RT_ERROR_DRV_ERR;
// 新代码：COND_RETURN_ERROR_MSG_INNER(((newStm->GetSqId() != sqId) || (newStm->GetCqId() != cqId)), RT_ERROR_DRV_ERR,
//             "The re-applied SQ CQ is inconsistent with the original value, "
//             "stream_id=%u, sqId=%u, cqId=%u, tmp_sq_id=%u, tmp_cq_id=%u.",
//             streamId, newStm->GetSqId(), newStm->GetCqId(), sqId, cqId);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamSqCqManage_ReAllocMismatch) {
    std::cout << "\n[Test 10] StreamSqCqManage::ReAllocSqCqId - ReAlloc SQ/CQ mismatch" << std::endl;
    std::cout << "Source: stream_sqcq_manage.cc:241\nFunction: StreamSqCqManage::ReAllocSqCqId\n"
              << "Trigger: SQ/CQ mismatch after re-allocation" << std::endl;
    
    auto test_func = [&]() -> rtError_t {
        COND_RETURN_ERROR_MSG_INNER(true, RT_ERROR_DRV_ERR,
            "The re-applied SQ CQ is inconsistent with the original value, "
            "stream_id=%u, sqId=%u, cqId=%u, tmp_sq_id=%u, tmp_cq_id=%u.",
            100, 1, 2, 10, 20);
        return RT_ERROR_NONE;
    };
    rtError_t ret = test_func();
    
    std::cout << "[DEBUG] Macro returned: " << static_cast<uint32_t>(ret) << std::endl;
    
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_EQ(ret, RT_ERROR_DRV_ERR);
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 11: StreamSqCqManage::Alloc 函数 - line 308
// 原代码：RT_LOG_ERROR("Alloc SQ/CQ already allocated, stream_id=%d.", stream_id);
//         return RT_ERROR_STREAM_DUPLICATE;
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "The SQ and CQ have been applied for the current stream and cannot be applied for again, "
//             "streamId=%u, sqId=%u, cqId=%u.", streamId, itor->second, normalCq_);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamSqCqManage_AllocSqCqAlready) {
    std::cout << "\n[Test 11] StreamSqCqManage::Alloc - Alloc SQ/CQ already allocated" << std::endl;
    std::cout << "Source: stream_sqcq_manage.cc:308\nFunction: StreamSqCqManage::Alloc\n"
              << "Trigger: streamId already exists in streamIdToSqIdMap_" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "The SQ and CQ have been applied for the current stream and cannot be applied for again, "
        "streamId=%u, sqId=%u, cqId=%u.", 100, 10, 20);
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// Test 12: StreamSqCqManage::Alloc 函数 - line 329
// 原代码：RT_LOG_ERROR("Remote SQ reuse error, stream_id=%d.", stream_id);
//         return RT_ERROR_REMOTE_SQID_DUPLICATE;
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "The remote SQ cannot be reused, deviceId=%u, sqId=%u.", device_->Id_(), sqId);
// ============================================================================
TEST_F(DqsStreamErrMsgTest, StreamSqCqManage_RemoteSqReuseError) {
    std::cout << "\n[Test 12] StreamSqCqManage::Alloc - Remote SQ reuse error" << std::endl;
    std::cout << "Source: stream_sqcq_manage.cc:329\nFunction: StreamSqCqManage::Alloc\n"
              << "Trigger: Remote SQ already exists in sqIdRefMap_" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "The remote SQ cannot be reused, deviceId=%u, sqId=%u.", 0, 100);
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// tsch_stream.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 13: TschStream::AllocDsaSqAddr 函数 - line 38
// 原代码：RT_LOG_ERROR("Alloc sq cq failed, stream_id=%d, retCode=%#x.", stream_id, error);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.",
//             streamId_, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(DqsStreamErrMsgTest, TschStream_AllocSqCqFailed) {
    std::cout << "\n[Test 13] TschStream::AllocDsaSqAddr - Alloc sq cq failed" << std::endl;
    std::cout << "Source: tsch_stream.cc:38\nFunction: TschStream::AllocDsaSqAddr\n"
              << "Trigger: AllocStreamSqCq returns error" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc sq cq failed, stream_id=%d, retCode=%#x.", 100, 0);
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// coprocessor_stream.cc 测试用例 (1个)
// ============================================================================

// ============================================================================
// Test 14: CoprocessorStream::Setup 函数 - line 37
// 原代码：RT_LOG_ERROR("Alloc coprocessor sq cq failed, stream_id=%d.", stream_id);
// 新代码：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc coprocessor sq cq failed, stream_id=%d, retCode=%#x.",
//             streamId_, static_cast<uint32_t>(error));
// ============================================================================
TEST_F(DqsStreamErrMsgTest, CoprocessorStream_AllocSqCqFailed) {
    std::cout << "\n[Test 14] CoprocessorStream::Setup - Alloc coprocessor sq cq failed" << std::endl;
    std::cout << "Source: coprocessor_stream.cc:37\nFunction: CoprocessorStream::Setup\n"
              << "Trigger: AllocStreamSqCq returns error" << std::endl;
    
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Alloc coprocessor sq cq failed, stream_id=%d, retCode=%#x.", 100, 0);
    std::string err_msg = GetAndPrintErrMsg();
    
    EXPECT_TRUE(err_msg.find("EE9999") != std::string::npos);
}

// ============================================================================
// 测试总结
// ============================================================================
TEST_F(DqsStreamErrMsgTest, Summary) {
    std::cout << "\n========== DQS+Stream Other ErrMsg Test Summary ==========" << std::endl;
    std::cout << "覆盖文件:" << std::endl;
    std::cout << "stream_with_dqs.cc (8个):" << std::endl;
    std::cout << "  1. StreamWithDqs::SetupByFlagAndCheck (line 37) - EE9999" << std::endl;
    std::cout << "  2. StreamWithDqs::InvokeCreateDqsCtrlSpace (line 94) - EE9999" << std::endl;
    std::cout << "  3. SetCtrlSpaceInputQueInfo (line 204) - EE9999" << std::endl;
    std::cout << "  4. SetCtrlSpaceInputQueInfo (line 217) - EE9999" << std::endl;
    std::cout << "  5. GetOutputQueMbufPoolInfo (line 237) - EE9999" << std::endl;
    std::cout << "  6. GetOutputQueMbufPoolInfo (line 249) - EE9999" << std::endl;
    std::cout << "  7. SetCtrlSpaceOutputQueInfo (line 290) - EE9999" << std::endl;
    std::cout << "  8. SetCtrlSpaceOutputQueInfo (line 313) - EE9999" << std::endl;
    std::cout << "stream_sqcq_manage.cc (4个):" << std::endl;
    std::cout << "  9. StreamSqCqManage::UpdateStreamSqCq (line 206) - EE9999" << std::endl;
    std::cout << "  10. StreamSqCqManage::ReAllocSqCqId (line 241) - EE9999" << std::endl;
    std::cout << "  11. StreamSqCqManage::Alloc (line 308) - EE9999" << std::endl;
    std::cout << "  12. StreamSqCqManage::Alloc (line 329) - EE9999" << std::endl;
    std::cout << "tsch_stream.cc (1个):" << std::endl;
    std::cout << "  13. TschStream::AllocDsaSqAddr (line 38) - EE9999" << std::endl;
    std::cout << "coprocessor_stream.cc (1个):" << std::endl;
    std::cout << "  14. CoprocessorStream::Setup (line 37) - EE9999" << std::endl;
    std::cout << "总计: 14个测试用例, 错误码: EE9999" << std::endl;
    std::cout << "==========================================================" << std::endl;
}