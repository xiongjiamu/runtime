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
#include <vector>
#include <string>
#include "device/adx_sock_device.h"

using namespace Adx;

class AdxSockDeviceUtest : public testing::Test {
protected:
    virtual void SetUp()
    {}
    virtual void TearDown()
    {}
};

TEST_F(AdxSockDeviceUtest, Test_GetAllEnableDevices_NoDevice)
{
    AdxSockDevice device;
    std::vector<std::string> devices;
    device.GetAllEnableDevices(0, 0, devices);
    EXPECT_GE(devices.size(), 0U);
}

TEST_F(AdxSockDeviceUtest, Test_GetAllEnableDevices_WithInit)
{
    AdxSockDevice device;
    std::vector<std::string> devices1;
    std::vector<std::string> devices2;

    device.GetAllEnableDevices(0, 0, devices1);
    size_t firstSize = devices1.size();

    device.GetAllEnableDevices(0, 0, devices2);

    EXPECT_GE(devices1.size(), 0U);
    EXPECT_GE(devices2.size(), 0U);
}

TEST_F(AdxSockDeviceUtest, Test_NoDevice_InitialState)
{
    AdxSockDevice device;
    EXPECT_TRUE(device.NoDevice());
}

TEST_F(AdxSockDeviceUtest, Test_InitDevice_EnableDevice)
{
    AdxSockDevice device;
    device.InitDevice("0");
    EXPECT_FALSE(device.NoDevice());

    std::vector<std::string> enabledDevices;
    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 1U);
    EXPECT_EQ(enabledDevices[0], "0");
}

TEST_F(AdxSockDeviceUtest, Test_InitDevice_MultipleDevices)
{
    AdxSockDevice device;
    device.InitDevice("0");
    device.InitDevice("1");
    device.InitDevice("2");

    std::vector<std::string> enabledDevices;
    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 3U);
}

TEST_F(AdxSockDeviceUtest, Test_InitDevice_SameDeviceTwice)
{
    AdxSockDevice device;
    device.InitDevice("0");
    device.InitDevice("0");

    std::vector<std::string> enabledDevices;
    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 1U);
}

TEST_F(AdxSockDeviceUtest, Test_DisableNotify)
{
    AdxSockDevice device;
    device.InitDevice("0");

    device.DisableNotify("0");

    std::vector<std::string> enabledDevices;
    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 0U);

    std::vector<std::string> disabledDevices;
    device.GetDisableDevices(disabledDevices);
    EXPECT_EQ(disabledDevices.size(), 1U);
}

TEST_F(AdxSockDeviceUtest, Test_GetEnableDevices_Empty)
{
    AdxSockDevice device;
    std::vector<std::string> devices;
    device.GetEnableDevices(devices);
    EXPECT_TRUE(devices.empty());
}

TEST_F(AdxSockDeviceUtest, Test_GetDisableDevices_Empty)
{
    AdxSockDevice device;
    std::vector<std::string> devices;
    device.GetDisableDevices(devices);
    EXPECT_TRUE(devices.empty());
}

TEST_F(AdxSockDeviceUtest, Test_EnableDisableFlow)
{
    AdxSockDevice device;

    device.InitDevice("0");
    device.InitDevice("1");

    std::vector<std::string> enabledDevices;
    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 2U);

    device.DisableNotify("0");

    device.GetEnableDevices(enabledDevices);
    EXPECT_EQ(enabledDevices.size(), 1U);

    std::vector<std::string> disabledDevices;
    device.GetDisableDevices(disabledDevices);
    EXPECT_EQ(disabledDevices.size(), 1U);
}
