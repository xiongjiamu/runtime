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

typedef struct rtTaskKernelParams {
    rtTaskType type;
    rtTaskFlag flag;
    uint32_t sequenceId;        // Task的序号
    rtFuncHandle funcHandle;
    rtBinHandle binHandle;  // set的时候感觉不需要
    rtKernelLaunchCfg_t* cfg;
    rtArgsHandle argsHandle;
    rtTaskGrp_t grpHandle;
    void* devArgs;
    size_t argsSize;
    void* opInfoPtr;
    size_t opInfoSize;
    uint32_t numBlocks;
    uint32_t reserve1[8];
    void* pExtend;
} rtTaskKernelParams_t;

typedef enum {
    RT_EVENT_NORMAL,        // 普通Event
    RT_EVENT_MEMORY         // Event转内存语义
} rtEventType;

typedef struct rtNormalEventInfo {
    uint32_t eventId;
} rtNormalEventInfo;

typedef struct rtMemoryEventInfo {
    void *eventAddr;            // 内存语义的device地址
    uint64_t value;             // 当前默认是写1
    uint32_t valueSize;         // 当前默认是1字节
    uint32_t waitFlag;          // 使用captureWait的默认比较策略
} rtMemoryEventInfo;

typedef struct rtTaskEventParams {
    rtTaskType type;            // task类型
    rtTaskFlag flag;            // 当前Task融合时是否删除
    uint32_t sequenceId;        // Task的序号
    rtEvent_t event;            // 其他类型Task转Event时，需要先申请event句柄并传递下来，get的时候返回nullptr
    rtEventType eventType;      // 区分是内存语义还是普通event
    union {
        rtNormalEventInfo normalEventInfo;
        rtMemoryEventInfo memoryEventInfo;
    } u;
    uint32_t eventId;           // 普通event的id
    void *eventAddr;            // 内存语义的device地址
    uint64_t value;             // 当前默认是写1
    uint32_t valueSize;         // 当前默认是1字节
    uint32_t waitFlag;          // 当前默认比较 相等 ACL_VALUE_WAIT_EQ
    uint32_t reserve[8];        // 预留字段
    void *pExtend;              // 兼容扩展字段
} rtTaskEventParams_t;

typedef struct rtTaskMemValueParams {
    rtTaskType type;            // task类型
    rtTaskFlag flag;            // 当前Task融合时是否删除
    uint32_t sequenceId;        // Task的序号
    void *valueAddr;            // 内存语义的device地址
    uint64_t value;             // 用户写入的值
    uint32_t valueSize;         // 当前默认是8字节
    uint32_t waitFlag;          // 按已有枚举值直接返回
    uint32_t reserve[8];        // 预留字段
    void *pExtend;              // 兼容扩展字段
} rtTaskMemValueParams_t;

RTS_API rtError_t rtTaskGetKernelParams(rtTask_t task, rtTaskKernelParams* params);

RTS_API rtError_t rtTaskSetKernelParams(rtTask_t task, rtTaskKernelParams* params);

RTS_API rtError_t rtTaskGetEventParams(rtTask_t task, rtTaskEventParams_t *params);

RTS_API rtError_t rtTaskSetEventParams(rtTask_t task, rtTaskEventParams_t *params);

RTS_API rtError_t rtTaskGetMemValueParams(rtTask_t task, rtTaskMemValueParams_t *params);

RTS_API rtError_t rtTaskSetMemValueParams(rtTask_t task, rtTaskMemValueParams_t *params);

/**
 * @ingroup rt_task
 * @brief get the type of the task
 * @param [in] task: task handle
 * @param [in, out] type: variable to store the task type
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 */
RTS_API rtError_t rtTaskGetType(rtTask_t task, rtTaskType* type);

#if defined(__cplusplus)
}
#endif

#endif // CCE_RUNTIME_RT_INNER_TASK_H