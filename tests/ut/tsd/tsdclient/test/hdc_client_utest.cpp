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

#include "driver/ascend_hal.h"
#include "stub_server_reply.h"
#include "stub_server_msg_impl.h"
#include "inc/version_verify.h"

using namespace tsd;
using namespace std;

class HdcClientTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        cout << "Before HdcClientTest()" << endl;
        DeviceComm::deviceCommMap_.clear();
    }

    virtual void TearDown()
    {
        cout << "After HdcClientTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
        DeviceComm::deviceCommMap_.clear();
    }
};

TEST_F(HdcClientTest, GetInstance_DevIdOutOfRange_ReturnNull)
{
    auto client = DeviceComm::GetInstance(129, DeviceCommType::HDC);
    EXPECT_EQ(client, nullptr);
}

TEST_F(HdcClientTest, GetInstance_Success)
{
    auto client = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    EXPECT_NE(client, nullptr);
}

TEST_F(HdcClientTest, GetInstance_Twice_ReturnSame)
{
    auto client1 = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    auto client2 = DeviceComm::GetInstance(0, DeviceCommType::HDC);
    EXPECT_EQ(client1, client2);
}

TEST_F(HdcClientTest, Constructor_Success)
{
    // NOTE: 源码 HdcClient 构造函数仅接收 (uint32_t devId)，不接收 HDCServiceType；
    //       并且成员 type_ 在构造函数中未初始化（潜在源码缺陷，仅在此处标记）。
    HdcClient client(0);
    EXPECT_EQ(client.deviceId_, 0U);
    EXPECT_EQ(client.isClientClose_, true);
    EXPECT_EQ(client.sessionIdNumVec_.size(), 96U);
}

TEST_F(HdcClientTest, GetDeviceId_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    EXPECT_EQ(client->GetDeviceId(), 0U);
}

// NOTE: 源码 HdcClient 未提供 GetHdcServiceType() 方法，相关用例已暂时移除。

TEST_F(HdcClientTest, InitPre_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    TSD_StatusT ret = client->InitPre();
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(client->isClientClose_, false);
}

TEST_F(HdcClientTest, Init_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    TSD_StatusT ret = client->CommInit(1000, false);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_EQ(client->hostPid_, 1000U);
}

TEST_F(HdcClientTest, CreateHdcSession_ClientClosed_Fail)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    uint32_t sessionId = 0;
    TSD_StatusT ret = client->CommCreateSession(sessionId);
    EXPECT_EQ(ret, TSD_HDC_CLIENT_CLOSED);
}

TEST_F(HdcClientTest, CreateHdcSession_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    TSD_StatusT ret = client->CommCreateSession(sessionId);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_NE(sessionId, 0U);
}

TEST_F(HdcClientTest, GetHdcSession_SessionNotExist_Fail)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    HDC_SESSION session = nullptr;
    TSD_StatusT ret = client->GetHdcSession(999, session);
    EXPECT_EQ(ret, TSD_HDC_SESSION_DO_NOT_EXIST);
}

TEST_F(HdcClientTest, GetHdcSession_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    HDC_SESSION session = nullptr;
    TSD_StatusT ret = client->GetHdcSession(sessionId, session);
    EXPECT_EQ(ret, TSD_OK);
}

TEST_F(HdcClientTest, GetVersionVerify_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    std::shared_ptr<VersionVerify> inspector = nullptr;
    TSD_StatusT ret = client->CommGetVersionVerify(sessionId, inspector);
    EXPECT_EQ(ret, TSD_OK);
    EXPECT_NE(inspector, nullptr);
}

TEST_F(HdcClientTest, GetHdcConctStatus_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    int32_t hdcSessStat = 0;
    TSD_StatusT ret = client->CommGetConctStatus(hdcSessStat);
    EXPECT_EQ(ret, TSD_OK);
}

TEST_F(HdcClientTest, SendMsg_SessionNotExist_Fail)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    HDCMessage msg;
    TSD_StatusT ret = client->CommSendMsg(999, msg);
    EXPECT_EQ(ret, TSD_HDC_SEND_MSG_ERROR);
}

TEST_F(HdcClientTest, RecvMsg_SessionNotExist_Fail)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    HDCMessage msg;
    TSD_StatusT ret = client->RecvMsg(999, msg, 1000);
    EXPECT_EQ(ret, TSD_HDC_RECV_MSG_ERROR);
}

TEST_F(HdcClientTest, Destroy_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    client->CommDestroy();
    EXPECT_EQ(client->isClientClose_, true);
}

TEST_F(HdcClientTest, ClearAllSession_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    client->ClearAllSession();
    EXPECT_EQ(client->hdcClientSessionMap_.empty(), true);
}

TEST_F(HdcClientTest, ClearClientPtr_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    
    client->ClearClientPtr();
    // NOTE: 源码 HdcClient/DeviceComm 没有 index_ 成员，使用 deviceId_ 替代查询 deviceCommMap_。
    EXPECT_EQ(DeviceComm::deviceCommMap_.find(client->deviceId_), DeviceComm::deviceCommMap_.end());
}

TEST_F(HdcClientTest, TsdRecvData_Success)
{
    auto client = std::dynamic_pointer_cast<HdcClient>(DeviceComm::GetInstance(0, DeviceCommType::HDC));
    client->InitPre();
    StubServerReply::GetInstance()->RegisterCallBack(HDCMessage::TEST_HDC_SEND,
        StubServerMsgImpl::DefaultVersionNegotiateMsgProc);
    uint32_t sessionId = 0;
    client->CommCreateSession(sessionId);
    
    TSD_StatusT ret = client->CommRecvData(sessionId, false, 1000);
    EXPECT_EQ(ret, TSD_OK);
}