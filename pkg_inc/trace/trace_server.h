/**
 * @file trace_server.h
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

#ifndef TRACE_SERVER_H
#define TRACE_SERVER_H

#include "atrace_types.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief       initialize trace server.
 * @param [in]  devId:         device id
 * @return      NA
 */
TRACE_EXPORT void TraceServerInit(int32_t devId);

/**
 * @brief       trace server process.
 * @return      TraStatus
 */
TRACE_EXPORT TraStatus TraceServerProcess(void);

/**
 * @brief       deinitialize trace server.
 * @return      NA
 */
TRACE_EXPORT void TraceServerExit(void);

#ifdef __cplusplus
}
#endif // end of the 'extern "C"' block

#endif