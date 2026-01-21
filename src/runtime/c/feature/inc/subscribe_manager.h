/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */
#ifndef RUNTIME_C_FEATURE_SUBSCRIBE_MANAGER_H
#define RUNTIME_C_FEATURE_SUBSCRIBE_MANAGER_H

#include "sort_vector.h"
#include "error_codes/rt_error_codes.h"
#include "runtime/base.h"
#include "stream.h"
#include "hal_ts.h"
#if defined(__cplusplus)
extern "C" {
#endif

#define PID_INVALID_LEN 32U

uint64_t GetCurSubscribeId(void);
rtError_t SubscribeReport(uint64_t threadId, rtStream_t stm, SUBSCRIBE_TYPE type);
rtError_t UnSubscribeReport(uint64_t threadId, rtStream_t stm, SUBSCRIBE_TYPE type);

#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_SUBSCRIBE_MANAGER_H
