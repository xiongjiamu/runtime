/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#define private public
#include "tprt_sqhandle.hpp"
#undef private

using namespace cce::tprt;

class TprtSqHandleTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "TprtSqHandleTest SetUP" << std::endl;
        std::cout << "TprtSqHandleTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "TprtSqHandleTest end" << std::endl;
    }

    virtual void SetUp()
    {}

    virtual void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(TprtSqHandleTest, create_TprtSqHandle_Success_01)
{
    TprtSqHandle *sqHdl = new TprtSqHandle(0, 0);
    EXPECT_EQ(sqHdl->sqState_, TPRT_SQ_STATE_IS_RUNNING);
    DELETE_O(sqHdl);
}

TEST_F(TprtSqHandleTest, GetTaskTimeout_TaskSpecificTimeout)
{
    TprtSqHandle *sqHdl = new TprtSqHandle(0, 0);

    TprtSqe_t headTask = {};
    headTask.aicpuSqe.timeout = 1500000U; 

    uint32_t timeout = sqHdl->GetTaskTimeout(&headTask);
    EXPECT_EQ(timeout, 2U);

    DELETE_O(sqHdl);
}


TEST_F(TprtSqHandleTest, SetTimeoutWaitInfo_Success)
{
    TprtSqHandle *sqHdl = new TprtSqHandle(0, 0);

    TprtSqe_t mockTask = {};
    mockTask.aicpuSqe.timeout = 0U; 
    mockTask.commonSqe.sqeHeader.taskSn = 12345U;

    MOCK_METHOD(uint32_t, TprtManage::Instance()->TprtGetDefaultExeTimeout, (), (override));
    EXPECT_CALL(*TprtManage::Instance(), TprtGetDefaultExeTimeout()).WillOnce(Return(5000U)); // 默认超时 5 秒

    MOCK_METHOD(uint32_t, sqHdl->SqPeekTask, (TprtSqe_t *), (override));
    EXPECT_CALL(*sqHdl, SqPeekTask(testing::_)).WillOnce(DoAll(SetArgPointee<0>(mockTask), Return(TPRT_SUCCESS)));

    sqHdl->SetTimeoutWaitInfo();

    EXPECT_TRUE(sqHdl->waitInfo_.isNeedProcess);
    EXPECT_EQ(sqHdl->waitInfo_.waitTaskSn, 12345U);
    EXPECT_EQ(sqHdl->waitInfo_.timeout, 5U); 

    DELETE_O(sqHdl);
}