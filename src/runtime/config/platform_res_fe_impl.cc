/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "platform_res_fe_impl.h"
#include "platform/platform_info.h"

namespace cce {
namespace runtime {

static fe::PlatFormInfos g_platInfos;
static fe::OptionalInfos g_optInfos;
static std::string g_socVersion;

uint32_t InitPlatformInfoFeImpl()
{
    return fe::PlatformInfoManager::Instance().InitializePlatformInfo();
}

bool GetPlatformResFeImpl(const std::string &label, const std::string &key, std::string &val)
{
    return g_platInfos.GetPlatformRes(label, key, val);
}

uint32_t LoadPlatformInfosFeImpl(const std::string &socVersion)
{
    g_socVersion = socVersion;
    return fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, g_platInfos, g_optInfos);
}

}
}