/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "receiver.h"
#include "errno/error_code.h"
#include "msprof_dlog.h"
#include "task_manager.h"

namespace analysis {
namespace dvvp {
namespace device {
using namespace analysis::dvvp::driver;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::transport;
using namespace Analysis::Dvvp::MsprofErrMgr;

Receiver::Receiver(SHARED_PTR_ALIA<analysis::dvvp::transport::AdxTransport> transport)
    : dispatcher_(nullptr), transport_(transport), devId_(-1), devIdOnHost_(-1), inited_(false)
{
}

Receiver::~Receiver()
{
    Uinit();
}

int32_t Receiver::Init(int32_t devId)
{
    (void)devId;
    return PROFILING_SUCCESS;
}

int32_t Receiver::Uinit()
{
    MSPROF_LOGI("Receiver Unint");
    if (transport_ != nullptr) {
        transport_->CloseSession();
        FUNRET_CHECK_EXPR_LOGW(Stop() != PROFILING_SUCCESS, "Unable to stop thread: %s", GetThreadName().c_str());
        transport_.reset();
    }

    devId_ = -1;
    inited_ = false;

    return PROFILING_SUCCESS;
}

void Receiver::SetDevIdOnHost(int32_t devIdOnHost)
{
    devIdOnHost_ = devIdOnHost;
}

const SHARED_PTR_ALIA<analysis::dvvp::transport::AdxTransport> Receiver::GetTransport()
{
    return transport_;
}

void Receiver::Run(const struct error_message::Context &errorContext)
{
    (void)errorContext;
}
}  // namespace device
}  // namespace dvvp
}  // namespace analysis
