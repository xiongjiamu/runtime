/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <map>
#include <string>
#include <cstring>
#include "ascend_hal.h"
#include "mmpa_api.h"

extern "C" {
drvError_t halGetAPIVersion(int32_t *ver)
{
    *ver=0x071905;
    return DRV_ERROR_NONE;
}

drvError_t drvGetDeviceSplitMode(unsigned int dev_id, unsigned int *mode)
{
    *mode = 0;
    return DRV_ERROR_NONE;
}

extern drvError_t drvGetDevNum(uint32_t *);
extern drvError_t drvGetDevIDs(uint32_t *, uint32_t);
extern drvError_t drvGetPlatformInfo(uint32_t *);
extern drvError_t drvDeviceStatus(uint32_t, drvStatus_t *);
extern drvError_t halGetDeviceInfo(uint32_t, int32_t, int32_t, int64_t *);
extern int halProfDataFlush(unsigned int, unsigned int, unsigned int *);
extern int prof_drv_get_channels(unsigned int, channel_list_t *);
extern int prof_drv_start(unsigned int, unsigned int, struct prof_start_para *);
extern int prof_stop(unsigned int, unsigned int);
extern int prof_channel_read(unsigned int, unsigned int, char *, unsigned int);
extern int prof_channel_poll(struct prof_poll_info *, int, int);

std::map<std::string, void*> g_map = {
    {"halGetAPIVersion", (void *)halGetAPIVersion},
    {"drvGetDeviceSplitMode", (void *)drvGetDeviceSplitMode},
    {"halEschedQueryInfo", (void *)halEschedQueryInfo},
    {"halEschedCreateGrpEx", (void *)halEschedCreateGrpEx},
    {"drvGetDevNum",          (void *)drvGetDevNum},
    {"drvGetDevIDs",          (void *)drvGetDevIDs},
    {"drvGetPlatformInfo",    (void *)drvGetPlatformInfo},
    {"drvDeviceStatus",       (void *)drvDeviceStatus},
    {"halGetDeviceInfo",      (void *)halGetDeviceInfo},
    {"halProfDataFlush",      (void *)halProfDataFlush},
    {"prof_drv_get_channels", (void *)prof_drv_get_channels},
    {"prof_drv_start",        (void *)prof_drv_start},
    {"prof_stop",             (void *)prof_stop},
    {"prof_channel_read",     (void *)prof_channel_read},
    {"prof_channel_poll",     (void *)prof_channel_poll},
};

void *mmDlsym(void *handle, const char* funcName)
{
    auto it = g_map.find(funcName);
    if (it != g_map.end()) {
        return it->second;
    }
    return nullptr;
}

char *mmDlerror(void)
{
    return nullptr;
}
int32_t g_handle;
void * mmDlopen(const char *fileName, int mode)
{
    if (strcmp(fileName, "libascend_hal.so") == 0) {
        return &g_handle;
    }
    return nullptr;
}

int mmDlclose(void *handle)
{
    return 0;
}
}