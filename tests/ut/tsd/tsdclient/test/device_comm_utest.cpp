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
    }

    virtual void TearDown()
    {
        cout << "After DeviceCommTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

// Test that HdcClient is a DeviceComm
TEST_F(DeviceCommTest, HdcClientIsDeviceComm)
{
    // HdcClient::GetInstance returns a shared_ptr<HdcClient>
    // Verify HdcClient inherits from DeviceComm (compile-time check)
    std::shared_ptr<DeviceComm> deviceComm = nullptr;
    std::shared_ptr<HdcClient> hdcClient = HdcClient::GetInstance(0U, HDCServiceType::TSD);
    if (hdcClient != nullptr) {
        deviceComm = hdcClient;
        EXPECT_NE(deviceComm, nullptr);
    }
    SUCCEED();
}

// Test MessageFormat enum values
TEST_F(DeviceCommTest, MessageFormatValues)
{
    EXPECT_EQ(static_cast<int>(MessageFormat::MSG_FORMAT_PROTOBUF), 0);
}

// Test DEVICE_COMM_MAX_MSG_SIZE value
TEST_F(DeviceCommTest, MaxMsgSize)
{
    EXPECT_EQ(DEVICE_COMM_MAX_MSG_SIZE, 4096U);
}
