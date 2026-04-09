/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mockcpp/mockcpp.hpp"
#include "gtest/gtest.h"
#include "msprof_dlog.h"
#include "prof_acl_plugin.h"
#include "prof_plugin.h"
#include "prof_api.h"
#include "prof_inner_api.h"
#include "prof_tx_plugin.h"
#include "prof_cann_plugin.h"
#include "errno/error_code.h"
#include "prof_plugin_manager.h"
#include "platform/platform.h"
#include "mmpa_api.h"
#include "acl/acl_prof.h"
#include "msprofiler_acl_api.h"
#include "prof_acl_mgr.h"
#include "msprofiler_impl.h"
#include "uploader_mgr.h"
#include "uploader.h"
#include "prof_manager.h"
#include "transport/hdc/hdc_transport.h"

extern "C" {
extern Msprofiler::AclApi::ProfCreateTransportFunc ProfCreateParsertransport();
extern void ProfRegisterTransport(Msprofiler::AclApi::ProfCreateTransportFunc callback);
}

using namespace analysis::dvvp::common::error;
class MSPROFILER_ADAPTER_UTEST : public testing::Test {
protected:
    virtual void SetUp() {
    }
    virtual void TearDown() {
      GlobalMockObject::verify();
    }
};

TEST_F(MSPROFILER_ADAPTER_UTEST, PROF_OP_SUBSCRIBE)
{
  MOCKER(&Msprofiler::Api::ProfAclMgr::ProfStartAclSubscribe)
    .stubs()
    .will(returnValue(ACL_SUCCESS));

  EXPECT_EQ(ACL_ERROR_INVALID_PARAM, ProfOpSubscribe(0, nullptr));
  aclprofSubscribeConfig config;
  config.config.timeInfo = true;
  config.config.aicoreMetrics = PROF_AICORE_ARITHMETIC_UTILIZATION;
  EXPECT_EQ(ACL_ERROR_NONE, ProfOpSubscribe(0, &config));
}

TEST_F(MSPROFILER_ADAPTER_UTEST, PROF_OP_UNSUBSCRIBE)
{
  MOCKER(&Msprofiler::Api::ProfAclMgr::IsModelSubscribed)
    .stubs()
    .will(returnValue(false))
    .then(returnValue(true));

  EXPECT_EQ(ACL_ERROR_PROFILING_FAILURE, ProfOpUnSubscribe(0));
  EXPECT_EQ(ACL_ERROR_NONE, ProfOpUnSubscribe(0));
}

TEST_F(MSPROFILER_ADAPTER_UTEST, PROF_ACL_SUBSCRIBE)
{
  ProfRegisterTransport(ProfCreateParsertransport());
  EXPECT_EQ(ACL_ERROR_INVALID_MODEL_ID, ProfAclSubscribe(0, 0, nullptr));
}

TEST_F(MSPROFILER_ADAPTER_UTEST, MsprofResetDeviceHandle_SetUploaderStopped)
{
  using namespace Msprofiler::Api;
  const uint32_t devId = 0;
  HDC_SESSION session = (HDC_SESSION)0x12345678;
  auto transport = std::shared_ptr<analysis::dvvp::transport::ITransport>(
      new analysis::dvvp::transport::HDCTransport(session));
  auto uploader = std::make_shared<analysis::dvvp::transport::Uploader>(transport);

  MOCKER_CPP(&analysis::dvvp::transport::UploaderMgr::GetUploader)
      .stubs()
      .with(any(), outBound(uploader));
  MOCKER(&analysis::dvvp::transport::Uploader::SetTransportStopped).stubs();
  MOCKER_CPP(&analysis::dvvp::host::ProfManager::IdeCloudProfileProcess)
      .stubs()
      .will(returnValue(PROFILING_SUCCESS));

  std::shared_ptr<analysis::dvvp::message::ProfileParams> params(new analysis::dvvp::message::ProfileParams());
  ProfAclMgr::ProfAclTaskInfo taskInfo = {1, 0, params};
  ProfAclMgr::instance()->devTasks_[devId] = taskInfo;

  EXPECT_EQ(MSPROF_ERROR_NONE, ProfAclMgr::instance()->MsprofResetDeviceHandle(devId));
  EXPECT_EQ(true, ProfAclMgr::instance()->devTasks_[devId].params->isCancel);

  ProfAclMgr::instance()->devTasks_.clear();
  GlobalMockObject::verify();
}

TEST_F(MSPROFILER_ADAPTER_UTEST, MsprofResetDeviceHandle_SetUploaderStoppedFailed)
{
  using namespace Msprofiler::Api;
  const uint32_t devId = 0;
  HDC_SESSION session = (HDC_SESSION)0x12345678;
  auto transport = std::shared_ptr<analysis::dvvp::transport::ITransport>(
      new analysis::dvvp::transport::HDCTransport(session));
  auto uploader = std::make_shared<analysis::dvvp::transport::Uploader>(transport);

  MOCKER_CPP(&analysis::dvvp::transport::UploaderMgr::GetUploader)
      .stubs()
      .with(any(), outBound(uploader));
  MOCKER(&analysis::dvvp::transport::Uploader::SetTransportStopped).stubs();
  MOCKER_CPP(&analysis::dvvp::host::ProfManager::IdeCloudProfileProcess)
      .stubs()
      .will(returnValue(PROFILING_FAILED));

  std::shared_ptr<analysis::dvvp::message::ProfileParams> params(new analysis::dvvp::message::ProfileParams());
  ProfAclMgr::ProfAclTaskInfo taskInfo = {1, 0, params};
  ProfAclMgr::instance()->devTasks_[devId] = taskInfo;

  EXPECT_EQ(MSPROF_ERROR, ProfAclMgr::instance()->MsprofResetDeviceHandle(devId));
  EXPECT_EQ(true, ProfAclMgr::instance()->devTasks_[devId].params->isCancel);

  ProfAclMgr::instance()->devTasks_.clear();
  GlobalMockObject::verify();
}

TEST_F(MSPROFILER_ADAPTER_UTEST, MsprofResetDeviceHandle_DeviceTaskNotFound)
{
  using namespace Msprofiler::Api;
  const uint32_t devId = 0;

  ProfAclMgr::instance()->devTasks_.clear();
  EXPECT_EQ(MSPROF_ERROR_NONE, ProfAclMgr::instance()->MsprofResetDeviceHandle(devId));
  GlobalMockObject::verify();
}

TEST_F(MSPROFILER_ADAPTER_UTEST, MsprofResetDeviceHandle_AlreadyCancelled)
{
  using namespace Msprofiler::Api;
  const uint32_t devId = 0;

  std::shared_ptr<analysis::dvvp::message::ProfileParams> params(new analysis::dvvp::message::ProfileParams());
  params->isCancel = true;
  ProfAclMgr::ProfAclTaskInfo taskInfo = {1, 0, params};
  ProfAclMgr::instance()->devTasks_[devId] = taskInfo;

  EXPECT_EQ(MSPROF_ERROR_NONE, ProfAclMgr::instance()->MsprofResetDeviceHandle(devId));

  ProfAclMgr::instance()->devTasks_.clear();
  GlobalMockObject::verify();
}
