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
static void MacroInitDc(rtSocType_t socType, RtMacroValue &value)
{
    UNUSED(socType);
    value.maxTaskNumPerStream = 2042U;
    value.maxAllocStreamNum = 992U;
    value.maxTaskNumPerHugeStream = 0U;
    value.maxAllocHugeStreamNum = 0U;
    value.rtsqDepth = 2048U;
}

static DevDynInfoProcFunc CHIP_DC_PROC_FUNC = {
    .macroInitFunc = &MacroInitDc,
};

REGISTER_DEV_INFO_PROC_FUNC(CHIP_DC, CHIP_DC_PROC_FUNC);
}
}