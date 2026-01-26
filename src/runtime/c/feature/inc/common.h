/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */

#ifndef RUNTIME_C_FEATURE_COMMON_H
#define RUNTIME_C_FEATURE_COMMON_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "runtime/base.h"
#include "error_codes/rt_error_codes.h"
#include "runtime/rt.h"
#include "vector.h"
#include "log_inner.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef struct TagContext Context;
typedef struct TagDevice Device;
typedef struct TagStream Stream;

Device *RetainDevice(const uint32_t devId);
rtError_t ReleaseDevice(const uint32_t devId);
#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_BASE_H