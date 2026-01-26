/**
 * @file atrace_stackcore_api.h
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */


#ifndef ATRACE_STACKCORE_API_H
#define ATRACE_STACKCORE_API_H

#include "atrace_types.h"

#ifdef __cplusplus
extern "C" {
#endif

TRACE_EXPORT TraStatus AtraceStackcoreParse(const char *filePath, uint32_t len);

#ifdef __cplusplus
}
#endif // end of the 'extern "C"' block

#endif