/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_EVENT_CXX_H
#define CCE_RUNTIME_EVENT_CXX_H

#include "event.h"

#if defined(__cplusplus)

static __inline__ __host__ rtError_t rtEventCreate(rtEvent_t *evt)
{
    return ::rtEventCreateWithFlag(evt, RT_EVENT_DEFAULT);
}

static __inline__ __host__ rtError_t rtEventCreate(rtEvent_t *evt, uint32_t flag)
{
    return ::rtEventCreateWithFlag(evt, flag);
}

static __inline__ __host__ rtError_t rtEventCreateEx(rtEvent_t *evt)
{
    return ::rtEventCreateExWithFlag(evt, RT_EVENT_DEFAULT);
}

static __inline__ __host__ rtError_t rtEventCreateEx(rtEvent_t *evt, uint32_t flag)
{
    return ::rtEventCreateExWithFlag(evt, flag);
}

static __inline__ __host__ rtError_t rtEventSynchronize(rtEvent_t evt)
{
    return ::rtEventSynchronizeWithTimeout(evt, -1);
}

static __inline__ __host__ rtError_t rtEventSynchronize(rtEvent_t evt, int32_t timeout)
{
    return ::rtEventSynchronizeWithTimeout(evt, timeout);
}

static __inline__ __host__ rtError_t rtNotifyCreate(int32_t deviceId, rtNotify_t *notify)
{
    return ::rtNotifyCreateWithFlag(deviceId, notify, RT_NOTIFY_DEFAULT);
}

static __inline__ __host__ rtError_t rtNotifyCreate(int32_t deviceId, rtNotify_t *notify, uint32_t flag)
{
    return ::rtNotifyCreateWithFlag(deviceId, notify, flag);
}

static __inline__ __host__ rtError_t rtNotifyWait(rtNotify_t notify, rtStream_t stm)
{
    return ::rtNotifyWaitWithTimeOut(notify, stm, 0U);
}

static __inline__ __host__ rtError_t rtNotifyWait(rtNotify_t notify, rtStream_t stm, uint32_t timeOut)
{
    return ::rtNotifyWaitWithTimeOut(notify, stm, timeOut);
}

#endif // defined(__cplusplus)

#endif // CCE_RUNTIME_EVENT_CXX_H