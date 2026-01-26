/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */

#ifndef RUNTIME_C_FEATURE_STREAM_H
#define RUNTIME_C_FEATURE_STREAM_H

#include "common.h"
#include "runtime/rt.h"
#include "hal_ts.h"
#if defined(__cplusplus)
extern "C" {
#endif

// stream
Stream* CreateStream(Context* curCtx, rtStreamConfigHandle *handle, rtError_t *error);
rtError_t FreeStream(Stream *stream);
uint64_t GetStreamThreadID(rtStream_t stm, SUBSCRIBE_TYPE type);
bool SetStreamThreadID(rtStream_t stm, SUBSCRIBE_TYPE type, uint64_t threadId);
void ResetStreamThreadID(rtStream_t stm, SUBSCRIBE_TYPE type);
uint32_t GetStreamDeviceId(rtStream_t stm);
uint32_t GetStreamSqID(rtStream_t stm);

#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_BASE_H