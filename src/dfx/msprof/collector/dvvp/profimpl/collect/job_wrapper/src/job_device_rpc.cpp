/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "job_device_rpc.h"
#include "errno/error_code.h"
#include "msprof_dlog.h"
#include "prof_manager.h"
#include "transport/hdc/dev_mgr_api.h"
#include "ai_drv_dev_api.h"
#include "transport/hdc/device_transport.h"
#include "task_relationship_mgr.h"
#include "config/config.h"
#include "uploader_mgr.h"

namespace Analysis {
namespace Dvvp {
namespace JobWrapper {
using namespace analysis::dvvp::driver;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;
using namespace Analysis::Dvvp::TaskHandle;
using namespace analysis::dvvp::common::config;
using namespace analysis::dvvp::transport;

JobDeviceRpc::JobDeviceRpc(int32_t indexId)
    : indexId_(indexId),
      isStarted_(false)
{
    jobCtx_.dev_id = std::to_string(indexId);
}

JobDeviceRpc::~JobDeviceRpc()
{
}

int32_t JobDeviceRpc::StartProf(SHARED_PTR_ALIA<analysis::dvvp::message::ProfileParams> params)
{
    (void)params;
    return PROFILING_SUCCESS;
}

int32_t JobDeviceRpc::StopProf(void)
{
    return PROFILING_SUCCESS;
}

int32_t JobDeviceRpc::SendMsgAndHandleResponse(SHARED_PTR_ALIA<google::protobuf::Message> msg)
{
    (void)msg;
    return PROFILING_SUCCESS;
}
}}}
