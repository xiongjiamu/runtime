/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_profile_log_decorator.hpp"
#include "profiler.hpp"
#include "profile_log_record.hpp"

namespace cce {
namespace runtime {
ApiEventProfileLogDecorator::ApiEventProfileLogDecorator(Api * const impl,
    Profiler * const prof) : ApiDecorator(impl), profiler_(prof)
{
}

// rtError_t ApiEventProfileLogDecorator::EventCreate(Event ** const evt, const uint64_t flag)
// {
//     ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_EVENT_CREATE, profiler_);
//     const rtError_t error = impl_->EventCreate(evt, flag);
//     record.SaveRecord();
//     return error;
// }

// rtError_t ApiEventProfileLogDecorator::EventCreateEx(Event ** const evt, const uint64_t flag)
// {
//     ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_EVENT_CREATE_EX, profiler_);
//     const rtError_t error = impl_->EventCreateEx(evt, flag);
//     record.SaveRecord();
//     return error;
// }

rtError_t ApiEventProfileLogDecorator::GetEventID(Event * const evt, uint32_t * const evtId)
{
    ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_GetEventID, profiler_);
    const rtError_t error = impl_->GetEventID(evt, evtId);
    record.SaveRecord();
    return error;
}

// rtError_t ApiEventProfileLogDecorator::EventDestroy(Event * evt)
// {
//     ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_EVENT_DESTROY, profiler_);
//     const rtError_t error = impl_->EventDestroy(evt);
//     record.SaveRecord();
//     return error;
// }

rtError_t ApiEventProfileLogDecorator::EventRecord(Event * const evt, Stream * const stm)
{
    ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_EVENT_RECORD, profiler_);
    const rtError_t error = impl_->EventRecord(evt, stm);
    record.SaveRecord();
    return error;
}

rtError_t ApiEventProfileLogDecorator::EventSynchronize(Event * const evt, const int32_t timeout)
{
    ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_EVENT_SYNCHRONIZE, profiler_);
    const rtError_t error = impl_->EventSynchronize(evt, timeout);
    record.SaveRecord();
    return error;
}

}  // namespace runtime
}  // namespace cce
