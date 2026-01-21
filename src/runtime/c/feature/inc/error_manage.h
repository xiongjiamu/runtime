/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */
#ifndef RUNTIME_C_FEATURE_ERROR_MANAGE_H
#define RUNTIME_C_FEATURE_ERROR_MANAGE_H

#include "hal_ts.h"
#include "mem.h"
#include "error_codes/rt_error_codes.h"
#if defined(__cplusplus)
extern "C" {
#endif
int32_t ErrorConvert(int32_t drvError);
#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_BASE_H