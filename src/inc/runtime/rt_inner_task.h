/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_RT_INNER_TASK_H
#define CCE_RUNTIME_RT_INNER_TASK_H

#include "base.h"
#include "rts_kernel.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef enum {
    RT_TASK_DEFAULT,
    RT_TASK_KERNEL,
    RT_TASK_EVENT_RECORD,
    RT_TASK_EVENT_WAIT,
    RT_TASK_EVENT_RESET,
    RT_TASK_VALUE_WRITE,
    RT_TASK_VALUE_WAIT,
} rtTaskType;

typedef enum {
    RT_TASK_INVALID,
    RT_TASK_VALID
} rtTaskFlag;

typedef struct rtKernelTaskParams {
    rtFuncHandle funcHandle;
    rtKernelLaunchCfg_t* cfg;
    void* args;
    uint32_t isHostArgs;
    size_t argsSize;
    uint32_t numBlocks;
    uint32_t rsv[10];
} rtKernelTaskParams;

typedef struct rtEventRecordTaskParams {
    rtEvent_t event;
} rtEventRecordTaskParams;

typedef struct rtEventWaitTaskParams {
    rtEvent_t event;
} rtEventWaitTaskParams;

typedef struct rtEventResetTaskParams {
    rtEvent_t event;
} rtEventResetTaskParams;

typedef struct rtValueWriteTaskParams {
    void* devAddr;
    uint64_t value;
} rtValueWriteTaskParams;

typedef struct rtValueWaitTaskParams {
    void* devAddr;
    uint64_t value;
    uint32_t flag;
} rtValueWaitTaskParams;

typedef struct rtTaskParams {
    rtTaskType type;
    uint32_t reserved0[3];
    rtTaskGrp_t taskGrp;
    void* opInfoPtr;
    size_t opInfoSize;
    char reserved1[32];

    union {
        char reserved2[128];
        struct rtKernelTaskParams kernelTaskParams;
        struct rtEventRecordTaskParams eventRecordTaskParams;
        struct rtEventWaitTaskParams eventWaitTaskParams;
        struct rtEventResetTaskParams eventResetTaskParams;
        struct rtValueWriteTaskParams valueWriteTaskParams;
        struct rtValueWaitTaskParams valueWaitTaskParams;
    };

} rtTaskParams;

RTS_API rtError_t rtModelTaskGetParams(rtTask_t task, rtTaskParams* params);

RTS_API rtError_t rtModelTaskSetParams(rtTask_t task, rtTaskParams* params);

/**
 * @ingroup rt_task
 * @brief get the type of the task
 * @param [in] task: task handle
 * @param [in, out] type: variable to store the task type
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 */
RTS_API rtError_t rtTaskGetType(rtTask_t task, rtTaskType* type);

/**
 * @ingroup rt_task
 * @brief set the updateflag of the task
 * @param [in, out] task: task handle
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 */
RTS_API rtError_t rtModelTaskDisable(rtTask_t task);

/**
 * @ingroup rt_task
 * @brief get sequence id of the task
 * @param [in] task: task handle
 * @param [out] id: sequence id of the task
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 */
RTS_API rtError_t rtTaskGetSeqId(rtTask_t task, uint32_t *id);

#if defined(__cplusplus)
}
#endif

#endif // CCE_RUNTIME_RT_INNER_TASK_H