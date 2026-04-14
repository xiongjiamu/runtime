/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "task_info_v100.h"
#include "stars.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {

void ToCmdBodyForActiveAicpuStreamTask(TaskInfo* const taskInfo, rtCommand_t *const command)
{
    command->u.kernelTask.priority = taskInfo->stream->Priority();
    command->u.kernelTask.L2_size = 0U;
    command->u.kernelTask.L2PreloadCtrl = 0UL;
    command->u.kernelTask.funcPtr = taskInfo->u.activeAicpuStreamTask.funcName;
    command->u.kernelTask.funcDesc = taskInfo->u.activeAicpuStreamTask.args;
    command->u.kernelTask.literalSrcAddr = 0UL;
    command->u.kernelTask.literalDstBase = taskInfo->u.activeAicpuStreamTask.kernelType;
    command->u.kernelTask.literalSize = taskInfo->u.activeAicpuStreamTask.argsSize;
    command->u.kernelTask.blockDim = 1U;
    command->u.kernelTask.l2PreloadVirAddr = MAX_UINT32_NUM >> 6U; // move right 6 bits
}

}  // namespace runtime
}  // namespace cce
