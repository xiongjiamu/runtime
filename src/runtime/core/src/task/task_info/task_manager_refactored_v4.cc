/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software; you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "task_manager.h"

namespace cce {
namespace runtime {

TaskFuncArrays g_taskFuncArrays[CHIP_END] = {};

PfnTaskToCmd *g_toCommandFunc = g_taskFuncArrays[CHIP_BEGIN].toCommandFunc;
PfnTaskToSqe *g_toSqeFunc = g_taskFuncArrays[CHIP_BEGIN].toSqeFunc;
PfnDoCompleteSucc *g_doCompleteSuccFunc = g_taskFuncArrays[CHIP_BEGIN].doCompleteSuccFunc;
PfnTaskUnInit *g_taskUnInitFunc = g_taskFuncArrays[CHIP_BEGIN].taskUnInitFunc;
PfnWaitAsyncCpCompleteFunc *g_waitAsyncCpCompleteFunc = g_taskFuncArrays[CHIP_BEGIN].waitAsyncCpCompleteFunc;
PfnPrintErrorInfo *g_printErrorInfoFunc = g_taskFuncArrays[CHIP_BEGIN].printErrorInfoFunc;
PfnTaskSetResult *g_setResultFunc = g_taskFuncArrays[CHIP_BEGIN].setResultFunc;
PfnTaskSetStarsResult *g_setStarsResultFunc = g_taskFuncArrays[CHIP_BEGIN].setStarsResultFunc;

std::atomic<rtChipType_t> g_lastInitializedChipType = CHIP_BEGIN;

void RefreshTaskFuncPointer(rtChipType_t chipType)
{
    if (chipType < CHIP_BEGIN || chipType >= CHIP_END) {
        RT_LOG(RT_LOG_ERROR, "Invalid chipType: %d", chipType);
        return;
    }
    
    rtChipType_t lastChipType = g_lastInitializedChipType.load(std::memory_order_acquire);
    if (lastChipType == chipType) {
        return;
    }
    rtChipType_t expected = lastChipType;
    if (!g_lastInitializedChipType.compare_exchange_strong(expected, chipType, 
                                                            std::memory_order_acq_rel)) {
        if (expected == chipType) {
            return;
        }
    }
    
    TaskFuncArrays &arrays = g_taskFuncArrays[chipType];
    g_toCommandFunc = arrays.toCommandFunc;
    g_toSqeFunc = arrays.toSqeFunc;
    g_doCompleteSuccFunc = arrays.doCompleteSuccFunc;
    g_taskUnInitFunc = arrays.taskUnInitFunc;
    g_waitAsyncCpCompleteFunc = arrays.waitAsyncCpCompleteFunc;
    g_printErrorInfoFunc = arrays.printErrorInfoFunc;
    g_setResultFunc = arrays.setResultFunc;
    g_setStarsResultFunc = arrays.setStarsResultFunc;
    RT_LOG(RT_LOG_INFO, "Task func pointer refreshed to chip type: %d", chipType);
}

rtError_t RegTaskFuncForDelivery(rtChipType_t chipType, 
                                 tsTaskType_t taskType,
                                 PfnTaskToCmd func)
{
    if (chipType < CHIP_BEGIN || chipType >= CHIP_END) {
        RT_LOG(RT_LOG_ERROR, "chip type is invalid: %d", chipType);
        return RT_ERROR_TASK_BASE;
    }
    
    if (taskType >= TS_TASK_TYPE_RESERVED) {
        RT_LOG(RT_LOG_ERROR, "task type is invalid: %d", taskType);
        return RT_ERROR_TASK_BASE;
    }
    
    g_taskFuncArrays[chipType].toCommandFunc[taskType] = func;
    return RT_ERROR_NONE;
}

rtError_t RegTaskFunc(rtChipType_t chipType, tsTaskType_t taskType, TaskFuncOpType opType, void* func)
{
    if (chipType < CHIP_BEGIN || chipType >= CHIP_END) {
        RT_LOG(RT_LOG_ERROR, "chip type is invalid: %d", chipType);
        return RT_ERROR_TASK_BASE;
    }
    
    if (taskType >= TS_TASK_TYPE_RESERVED) {
        RT_LOG(RT_LOG_ERROR, "task type is invalid: %d", taskType);
        return RT_ERROR_TASK_BASE;
    }
    
    if (opType >= TaskFuncOpType::MAX_OP_TYPE) {
        RT_LOG(RT_LOG_ERROR, "operation type is invalid: %d", static_cast<int>(opType));
        return RT_ERROR_TASK_BASE;
    }
    
    TaskFuncArrays &arrays = g_taskFuncArrays[chipType];
    
    switch (opType) {
        case TaskFuncOpType::TO_COMMAND:
            arrays.toCommandFunc[taskType] = reinterpret_cast<PfnTaskToCmd>(func);
            break;
        case TaskFuncOpType::TO_SQE:
            arrays.toSqeFunc[taskType] = reinterpret_cast<PfnTaskToSqe>(func);
            break;
        case TaskFuncOpType::DO_COMPLETE_SUCC:
            arrays.doCompleteSuccFunc[taskType] = reinterpret_cast<PfnDoCompleteSucc>(func);
            break;
        case TaskFuncOpType::TASK_UNINIT:
            arrays.taskUnInitFunc[taskType] = reinterpret_cast<PfnTaskUnInit>(func);
            break;
        case TaskFuncOpType::WAIT_ASYNC_COMPLETE:
            arrays.waitAsyncCpCompleteFunc[taskType] = reinterpret_cast<PfnWaitAsyncCpCompleteFunc>(func);
            break;
        case TaskFuncOpType::PRINT_ERROR_INFO:
            arrays.printErrorInfoFunc[taskType] = reinterpret_cast<PfnPrintErrorInfo>(func);
            break;
        case TaskFuncOpType::SET_RESULT:
            arrays.setResultFunc[taskType] = reinterpret_cast<PfnTaskSetResult>(func);
            break;
        case TaskFuncOpType::SET_STARS_RESULT:
            arrays.setStarsResultFunc[taskType] = reinterpret_cast<PfnTaskSetStarsResult>(func);
            break;
        default:
            RT_LOG(RT_LOG_ERROR, "unknown operation type: %d", static_cast<int>(opType));
            return RT_ERROR_TASK_BASE;
    }
    
    return RT_ERROR_NONE;
}

}  // namespace runtime
}  // namespace cce
