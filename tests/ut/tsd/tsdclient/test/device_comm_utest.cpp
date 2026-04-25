/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <iostream>
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "mockcpp/ChainingMockHelper.h"

#define private public
#define protected public
#include "device_comm.h"
#include "hdc_client.h"
#undef private
#undef protected

using namespace tsd;
using namespace std;

class DeviceCommTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        cout << "Before DeviceCommTest()" << endl;
        DeviceComm::deviceCommMap_.clear();
    }

    virtual void TearDown()
    {
        cout << "After DeviceCommTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
        DeviceComm::deviceCommMap_.clear();
    }
};

TEST_F(DeviceCommTest, GetInstance_DevIdOutOfRange_ReturnNull)
{
    auto comm = DeviceComm::GetInstance(128, DeviceCommType::HDC);
    EXPECT_EQ(comm, nullptr);
}

TEST_F(DeviceCommTest, GetInstance_DevIdMaxRange_ReturnNull)
{
    auto comm = DeviceComm::GetInstance(200, DeviceCommType::HDC);
    EXPECT_EQ(comm, nullptr);
}

TEST_F(DeviceCommTest, GetInstance_InvalidCommType_ReturnNull)
{
    auto comm = DeviceComm::GetInstance(0, DeviceCommType::DEVICE_COMM_TYPE_TOTAL_NUM);
    EXPECT_EQ(comm, nullptr);
}

TEST_F(DeviceCommTest, GetInstance_HdcType_Success)
{
    auto comm = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    EXPECT_NE(comm, nullptr);
    auto hdcClient = std::dynamic_pointer_cast<HdcClient>(comm);
    EXPECT_NE(hdcClient, nullptr);
}

TEST_F(DeviceCommTest, GetInstance_SameDevSameType_ReturnSame)
{
    auto comm1 = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    auto comm2 = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    EXPECT_NE(comm1, nullptr);
    EXPECT_EQ(comm1, comm2);
}

TEST_F(DeviceCommTest, GetInstance_DiffDev_ReturnDifferent)
{
    auto comm1 = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    auto comm2 = DeviceComm::GetInstance(1, DeviceCommType::HDC);
    EXPECT_NE(comm1, nullptr);
    EXPECT_NE(comm2, nullptr);
    EXPECT_NE(comm1, comm2);
}

TEST_F(DeviceCommTest, GetInstance_InsertIntoMap_Success)
{
    EXPECT_EQ(DeviceComm::deviceCommMap_.size(), 0U);
    auto comm = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    EXPECT_NE(comm, nullptr);
    EXPECT_EQ(DeviceComm::deviceCommMap_.size(), 1U);
}

TEST_F(DeviceCommTest, MakeKey_Composition)
{
    const uint64_t key0 = DeviceComm::MakeKey(0U, DeviceCommType::HDC);
    const uint64_t key1 = DeviceComm::MakeKey(1U, DeviceCommType::HDC);
    EXPECT_NE(key0, key1);
    EXPECT_EQ(key0, 0U);
    EXPECT_EQ(key1, (static_cast<uint64_t>(1U) << 32U));
}

TEST_F(DeviceCommTest, Constructor_DerivedClassFieldsSet)
{
    HdcClient client(5U, HDCServiceType::TSD);
    EXPECT_EQ(client.deviceId_, 5U);
    EXPECT_EQ(client.commType_, DeviceCommType::HDC);
    EXPECT_EQ(client.index_, DeviceComm::MakeKey(5U, DeviceCommType::HDC));
}

TEST_F(DeviceCommTest, GetInstance_VirtualDispatch)
{
    auto comm = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    ASSERT_NE(comm, nullptr);
    // 通过基类指针调用纯虚函数应分发到 HdcClient 子类实现
    HDCMessage msg;
    TSD_StatusT ret = comm->CommSendMsg(999U, msg);
    EXPECT_EQ(ret, TSD_HDC_SEND_MSG_ERROR);
}
