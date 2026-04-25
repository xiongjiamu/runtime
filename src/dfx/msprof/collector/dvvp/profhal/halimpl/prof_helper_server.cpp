/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <chrono>
#include "codec.h"
#include "error_code.h"
#include "msprof_dlog.h"
#include "transport/hdc/helper_transport.h"
#include "transport/transport.h"
#include "config/config.h"
#include "proto/profiler.pb.h"
#include "adx_prof_api.h"
#include "message.h"
#include "prof_helper_server.h"

namespace Dvvp {
namespace Hal {
namespace Server {
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::transport;
using namespace Analysis::Dvvp::MsprofErrMgr;

ProfHelperServer::ProfHelperServer()
    : dataInitialized_(false), logicDevId_(-1), server_(nullptr), logicDevIdStr_(""),
    flushModuleCallback_(nullptr), sendHelperDataCallback_(nullptr),
    setHelperDirCallback_(nullptr)
{}

ProfHelperServer::~ProfHelperServer()
{
    UnInit();
}

int32_t ProfHelperServer::Init(const int32_t logicDevId)
{
    MSPROF_LOGI("Success to init helper server, device id: %d", logicDevId);
    return PROFILING_SUCCESS;
}

int32_t ProfHelperServer::UnInit()
{
    return PROFILING_SUCCESS;
}

void ProfHelperServer::Run(const struct error_message::Context &errorContext)
{
    MsprofErrorManager::instance()->SetErrorContext(errorContext);
}
}
}
}