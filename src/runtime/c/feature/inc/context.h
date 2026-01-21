/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */

#ifndef RUNTIME_C_FEATURE_CONTEXT_H
#define RUNTIME_C_FEATURE_CONTEXT_H

#include "common.h"
#if defined(__cplusplus)
extern "C" {
#endif
// context
typedef struct TagContext {
    Device* device;
    Vector streamVec;
    mmMutex_t streamLock;
} Context;
Stream *CreateContextStream(Context* curCtx, rtStreamConfigHandle *handle, rtError_t *error);
void DestroyContextStream(Context* curCtx, Stream* stream);
Device *GetContextDevice(Context* context);
uint32_t GetContextDeviceId(Context* context);

rtError_t SetupContext(Context* context);
rtError_t TearDownContext(Context* context);
void InitCtxRecord(void);
void DeinitCtxRecord(void);
void InitCtxMemPool(void);
void DeInitCtxMemPool(void);
#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_BASE_H