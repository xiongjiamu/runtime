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
#include "ini_parse_utils.h"

namespace cce {
namespace runtime {
static void IniAttrsInitMC62CM12A(rtSocType_t socType, RtIniAttributes &iniAttrs)
{
    ParseIniFile(socType, iniAttrs);
}

static DevDynInfoProcFunc CHIP_MC62CM12A_PROC_FUNC = {
    .iniAttrsInitFunc = &IniAttrsInitMC62CM12A,
};

REGISTER_DEV_INFO_PROC_FUNC(CHIP_MC62CM12A, CHIP_MC62CM12A_PROC_FUNC);
}  // namespace runtime
}  // namespace cce
