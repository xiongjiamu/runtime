/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "drv_hal_loader.h"
#include <string>
#include "osal.h"
#include "msprof_dlog.h"

namespace analysis {
namespace dvvp {
namespace driver {

namespace {
const char ASCEND_HAL_LIB[] = "libascend_hal.so";

template <class T>
inline T LoadDlsymApi(void *handle, const std::string &name)
{
    return reinterpret_cast<T>(OsalDlsym(handle, name.c_str()));
}
}  // namespace

DrvHalLoader::DrvHalLoader()
{
    halLibHandle_ = OsalDlopen(ASCEND_HAL_LIB, RTLD_LAZY | RTLD_NODELETE);
    if (halLibHandle_ == nullptr) {
        MSPROF_LOGW("Open libascend_hal.so failed, dlopen error: %s", OsalDlerror());
        return;
    }
    LoadApi();
}

void DrvHalLoader::LoadApi()
{
    halGetDeviceInfo_   = LoadDlsymApi<HalGetDeviceInfoFunc>(halLibHandle_, "halGetDeviceInfo");
    drvGetDevNum_       = LoadDlsymApi<DrvGetDevNumFunc>(halLibHandle_, "drvGetDevNum");
    drvGetDevIDs_       = LoadDlsymApi<DrvGetDevIDsFunc>(halLibHandle_, "drvGetDevIDs");
    drvGetPlatformInfo_ = LoadDlsymApi<DrvGetPlatformInfoFunc>(halLibHandle_, "drvGetPlatformInfo");
    drvDeviceStatus_    = LoadDlsymApi<DrvDeviceStatusFunc>(halLibHandle_, "drvDeviceStatus");
    profDrvGetChannels_ = LoadDlsymApi<ProfDrvGetChannelsFunc>(halLibHandle_, "prof_drv_get_channels");
    profDrvStart_       = LoadDlsymApi<ProfDrvStartFunc>(halLibHandle_, "prof_drv_start");
    profStop_           = LoadDlsymApi<ProfStopFunc>(halLibHandle_, "prof_stop");
    profChannelRead_    = LoadDlsymApi<ProfChannelReadFunc>(halLibHandle_, "prof_channel_read");
    profChannelPoll_    = LoadDlsymApi<ProfChannelPollFunc>(halLibHandle_, "prof_channel_poll");
    halProfDataFlush_   = LoadDlsymApi<HalProfDataFlushFunc>(halLibHandle_, "halProfDataFlush");
}

bool DrvHalLoader::IsLoaded() const
{
    return halLibHandle_ != nullptr;
}

drvError_t DrvHalLoader::HalGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType,
    int64_t *value) const
{
    if (halGetDeviceInfo_ != nullptr) {
        return halGetDeviceInfo_(devId, moduleType, infoType, value);
    }
    return DRV_ERROR_NOT_SUPPORT;
}

drvError_t DrvHalLoader::DrvGetDevNum(uint32_t *numDev) const
{
    if (drvGetDevNum_ != nullptr) {
        return drvGetDevNum_(numDev);
    }
    return DRV_ERROR_NOT_SUPPORT;
}

drvError_t DrvHalLoader::DrvGetDevIDs(uint32_t *devices, uint32_t num) const
{
    if (drvGetDevIDs_ != nullptr) {
        return drvGetDevIDs_(devices, num);
    }
    return DRV_ERROR_NOT_SUPPORT;
}

drvError_t DrvHalLoader::DrvGetPlatformInfo(uint32_t *info) const
{
    if (drvGetPlatformInfo_ != nullptr) {
        return drvGetPlatformInfo_(info);
    }
    return DRV_ERROR_NOT_SUPPORT;
}

drvError_t DrvHalLoader::DrvDeviceStatus(uint32_t devId, drvStatus_t *status) const
{
    if (drvDeviceStatus_ != nullptr) {
        return drvDeviceStatus_(devId, status);
    }
    return DRV_ERROR_NOT_SUPPORT;
}

int32_t DrvHalLoader::ProfDrvGetChannels(uint32_t devId, channel_list_t *channelList) const
{
    if (profDrvGetChannels_ != nullptr) {
        return profDrvGetChannels_(devId, channelList);
    }
    return PROF_ERROR;
}

int32_t DrvHalLoader::ProfDrvStart(uint32_t devId, uint32_t channel, struct prof_start_para *para) const
{
    if (profDrvStart_ != nullptr) {
        return profDrvStart_(devId, channel, para);
    }
    return PROF_ERROR;
}

int32_t DrvHalLoader::ProfStop(uint32_t devId, uint32_t channel) const
{
    if (profStop_ != nullptr) {
        return profStop_(devId, channel);
    }
    return PROF_ERROR;
}

int32_t DrvHalLoader::ProfChannelRead(uint32_t devId, uint32_t channel, char *buf, uint32_t bufLen) const
{
    if (profChannelRead_ != nullptr) {
        return profChannelRead_(devId, channel, buf, bufLen);
    }
    return 0;
}

int32_t DrvHalLoader::ProfChannelPoll(struct prof_poll_info *ptr, int32_t num, int32_t timeout) const
{
    if (profChannelPoll_ != nullptr) {
        return profChannelPoll_(ptr, num, timeout);
    }
    return 0;
}

int32_t DrvHalLoader::HalProfDataFlush(uint32_t devId, uint32_t channelId, uint32_t *bufSize) const
{
    if (halProfDataFlush_ != nullptr) {
        return halProfDataFlush_(devId, channelId, bufSize);
    }
    return static_cast<int32_t>(DRV_ERROR_NOT_SUPPORT);
}

}  // namespace driver
}  // namespace dvvp
}  // namespace analysis
