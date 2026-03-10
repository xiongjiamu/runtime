/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, either express or implied,
 * including but not limited to non-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "common/sys_utils.h"
#include "common/adump_dsmi.h"
#include "securec.h"
#include <cstring>

using namespace Adx;

namespace {
static rtError_t g_rtGetDeviceCountRet = RT_ERROR_NONE;
static int32_t g_deviceCount = 8;
static rtError_t g_rtGetDeviceIDsRet = RT_ERROR_NONE;
static rtError_t g_rtGetDeviceStatusRet = RT_ERROR_NONE;
static rtDevStatus_t g_deviceStatus = RT_DEV_STATUS_NORMAL;
static rtError_t g_rtGetDeviceInfoRet = RT_ERROR_NONE;
static int64_t g_versionInfo = 0;
static rtError_t g_rtGetRunModeRet = RT_ERROR_NONE;
static rtRunMode g_runMode = RT_RUN_MODE_OFFLINE;
static uint32_t g_deviceListRet = 0;
}

extern "C" {
rtError_t rtGetDeviceCount(int32_t* cnt)
{
    *cnt = g_deviceCount;
    return g_rtGetDeviceCountRet;
}

rtError_t rtGetDeviceIDs(uint32_t* devices, uint32_t len)
{
    if (g_rtGetDeviceIDsRet != RT_ERROR_NONE) {
        return;
    }
    for (uint32_t i = 0; i < len; ++i) {
        devices[i] = i;
    }
    return RT_ERROR_NONE;
}
}

} // anonymous namespace

static std::vector<uint32_t> g_devListCache;
static bool g_enableMultiDev = false;

static bool g_enableThreadCreate = false;
static int32_t g_threadCreateCallCount = 0;
}

} // anonymous namespace

static drvError_t g_drvGetDevNumRet = DRV_ERROR_NONE;
static drvError_t g_drvGetDevIDsRet = DRV_ERROR_NONE;
static std::vector<uint32_t> g_devIdsCache;
static bool g_enableDrvGetDevIds = false;
static bool g_enableDrvGetDeviceStatus = false;
}
