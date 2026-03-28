/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "dev_info.h"
#include "dev_info_manage.h"
namespace {
}  // namespace

namespace cce {
namespace runtime {
static void MacroInitSolomon(rtSocType_t socType, RtMacroValue &value)
{
    UNUSED(socType);
    uint32_t rtsqDepth = 2049U;
    value.maxTaskNumPerStream = rtsqDepth - 35U;
    value.maxAllocStreamNum = 2016U;
    value.maxTaskNumPerHugeStream = 0U;
    value.maxAllocHugeStreamNum = 0U;
    value.rtsqDepth = rtsqDepth;
}

static DevDynInfoProcFunc CHIP_CLOUD_V5_PROC_FUNC = {
    .macroInitFunc = &MacroInitSolomon,
};

REGISTER_DEV_INFO_PROC_FUNC(CHIP_CLOUD_V5, CHIP_CLOUD_V5_PROC_FUNC);
}
}