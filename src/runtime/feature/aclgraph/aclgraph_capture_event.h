/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_ACLGRAPH_CAPTURE_EVENT_H
#define CCE_RUNTIME_ACLGRAPH_CAPTURE_EVENT_H

#include <cstdint>

#include "base.hpp"

namespace cce {
namespace runtime {
class Api;
class Context;
class Event;
class Stream;

class AclgraphCaptureEvent {
public:
    static rtError_t Wait(Api *api, Context *ctx, Stream *stm, Event *evt, uint32_t timeout);
    static rtError_t Record(Api *api, Context *ctx, Event *evt, Stream *stm);
    static rtError_t Reset(const Event *evt, Stream *stm);
};
} // namespace runtime
} // namespace cce

#endif // CCE_RUNTIME_ACLGRAPH_CAPTURE_EVENT_H
