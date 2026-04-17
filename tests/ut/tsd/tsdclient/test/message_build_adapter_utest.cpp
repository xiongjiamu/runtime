/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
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
#include "message_build_adapter.h"
#undef private
#undef protected

using namespace tsd;
using namespace std;

class MessageBuildAdapterTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        cout << "Before MessageBuildAdapterTest()" << endl;
    }

    virtual void TearDown()
    {
        cout << "After MessageBuildAdapterTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

TEST_F(MessageBuildAdapterTest, SerializeAndDeserialize)
{
    HDCMessage msg;
    msg.set_type(HDCMessage::TSD_OPEN);
    msg.set_real_device_id(1U);

    uint8_t buffer[DEVICE_COMM_MAX_MSG_SIZE] = {0};
    uint32_t dataLen = 0U;
    TSD_StatusT ret = MessageBuildAdapter::Serialize(msg, buffer, sizeof(buffer), dataLen);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_GT(dataLen, 0U);

    HDCMessage deserializedMsg;
    ret = MessageBuildAdapter::Deserialize(buffer, dataLen, deserializedMsg);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(deserializedMsg.type(), HDCMessage::TSD_OPEN);
    EXPECT_EQ(deserializedMsg.real_device_id(), 1U);
}

TEST_F(MessageBuildAdapterTest, SerializeNullBuffer)
{
    HDCMessage msg;
    msg.set_type(HDCMessage::TSD_OPEN);

    uint32_t dataLen = 0U;
    TSD_StatusT ret = MessageBuildAdapter::Serialize(msg, nullptr, DEVICE_COMM_MAX_MSG_SIZE, dataLen);
    EXPECT_NE(ret, TSD_OK);
}

TEST_F(MessageBuildAdapterTest, SerializeBufferTooSmall)
{
    HDCMessage msg;
    msg.set_type(HDCMessage::TSD_OPEN);
    msg.set_real_device_id(1U);

    uint8_t buffer[1] = {0};
    uint32_t dataLen = 0U;
    TSD_StatusT ret = MessageBuildAdapter::Serialize(msg, buffer, sizeof(buffer), dataLen);
    EXPECT_NE(ret, TSD_OK);
}

TEST_F(MessageBuildAdapterTest, DeserializeNullBuffer)
{
    HDCMessage msg;
    TSD_StatusT ret = MessageBuildAdapter::Deserialize(nullptr, 10U, msg);
    EXPECT_NE(ret, TSD_OK);
}

TEST_F(MessageBuildAdapterTest, DeserializeZeroLen)
{
    uint8_t buffer[DEVICE_COMM_MAX_MSG_SIZE] = {0};
    HDCMessage msg;
    TSD_StatusT ret = MessageBuildAdapter::Deserialize(buffer, 0U, msg);
    EXPECT_NE(ret, TSD_OK);
}

TEST_F(MessageBuildAdapterTest, DeserializeInvalidData)
{
    uint8_t buffer[DEVICE_COMM_MAX_MSG_SIZE] = {0xFF, 0xFF, 0xFF, 0xFF};
    HDCMessage msg;
    TSD_StatusT ret = MessageBuildAdapter::Deserialize(buffer, 4U, msg);
    // ParseFromArray may not fail on some invalid data, but msg fields should be default
    // This test verifies no crash occurs
    SUCCEED();
}

TEST_F(MessageBuildAdapterTest, SerializeComplexMessage)
{
    HDCMessage msg;
    msg.set_type(HDCMessage::TSD_CLOSE);
    msg.set_real_device_id(3U);
    msg.set_host_pid(12345U);
    msg.set_asan(true);

    uint8_t buffer[DEVICE_COMM_MAX_MSG_SIZE] = {0};
    uint32_t dataLen = 0U;
    TSD_StatusT ret = MessageBuildAdapter::Serialize(msg, buffer, sizeof(buffer), dataLen);
    EXPECT_EQ(ret, TSD_OK);

    HDCMessage deserializedMsg;
    ret = MessageBuildAdapter::Deserialize(buffer, dataLen, deserializedMsg);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(deserializedMsg.type(), HDCMessage::TSD_CLOSE);
    EXPECT_EQ(deserializedMsg.real_device_id(), 3U);
    EXPECT_EQ(deserializedMsg.host_pid(), 12345U);
    EXPECT_EQ(deserializedMsg.asan(), true);
}
