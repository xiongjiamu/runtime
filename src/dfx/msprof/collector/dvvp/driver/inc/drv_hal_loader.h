/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ANALYSIS_DVVP_DRIVER_DRV_HAL_LOADER_H
#define ANALYSIS_DVVP_DRIVER_DRV_HAL_LOADER_H

#include <cstdint>
#include "ascend_hal.h"
#include "singleton/singleton.h"

namespace analysis {
namespace dvvp {
namespace driver {

using HalGetDeviceInfoFunc   = drvError_t (*)(uint32_t, int32_t, int32_t, int64_t *);
using DrvGetDevNumFunc       = drvError_t (*)(uint32_t *);
using DrvGetDevIDsFunc       = drvError_t (*)(uint32_t *, uint32_t);
using DrvGetPlatformInfoFunc = drvError_t (*)(uint32_t *);
using DrvDeviceStatusFunc    = drvError_t (*)(uint32_t, drvStatus_t *);
using ProfDrvGetChannelsFunc = int32_t (*)(uint32_t, channel_list_t *);
using ProfDrvStartFunc       = int32_t (*)(uint32_t, uint32_t, struct prof_start_para *);
using ProfStopFunc           = int32_t (*)(uint32_t, uint32_t);
using ProfChannelReadFunc    = int32_t (*)(uint32_t, uint32_t, char *, uint32_t);
using ProfChannelPollFunc    = int32_t (*)(struct prof_poll_info *, int32_t, int32_t);
using HalProfDataFlushFunc   = int32_t (*)(uint32_t, uint32_t, uint32_t *);

class DrvHalLoader : public analysis::dvvp::common::singleton::Singleton<DrvHalLoader> {
    friend class analysis::dvvp::common::singleton::Singleton<DrvHalLoader>;
public:
    bool IsLoaded() const;
    drvError_t HalGetDeviceInfo(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value) const;
    drvError_t DrvGetDevNum(uint32_t *numDev) const;
    drvError_t DrvGetDevIDs(uint32_t *devices, uint32_t num) const;
    drvError_t DrvGetPlatformInfo(uint32_t *info) const;
    drvError_t DrvDeviceStatus(uint32_t devId, drvStatus_t *status) const;
    int32_t ProfDrvGetChannels(uint32_t devId, channel_list_t *channelList) const;
    int32_t ProfDrvStart(uint32_t devId, uint32_t channel, struct prof_start_para *para) const;
    int32_t ProfStop(uint32_t devId, uint32_t channel) const;
    int32_t ProfChannelRead(uint32_t devId, uint32_t channel, char *buf, uint32_t bufLen) const;
    int32_t ProfChannelPoll(struct prof_poll_info *ptr, int32_t num, int32_t timeout) const;
    int32_t HalProfDataFlush(uint32_t devId, uint32_t channelId, uint32_t *bufSize) const;
private:
    DrvHalLoader();
    void LoadApi();
    void *halLibHandle_{nullptr};
    HalGetDeviceInfoFunc   halGetDeviceInfo_{nullptr};
    DrvGetDevNumFunc       drvGetDevNum_{nullptr};
    DrvGetDevIDsFunc       drvGetDevIDs_{nullptr};
    DrvGetPlatformInfoFunc drvGetPlatformInfo_{nullptr};
    DrvDeviceStatusFunc    drvDeviceStatus_{nullptr};
    ProfDrvGetChannelsFunc profDrvGetChannels_{nullptr};
    ProfDrvStartFunc       profDrvStart_{nullptr};
    ProfStopFunc           profStop_{nullptr};
    ProfChannelReadFunc    profChannelRead_{nullptr};
    ProfChannelPollFunc    profChannelPoll_{nullptr};
    HalProfDataFlushFunc   halProfDataFlush_{nullptr};
};

}  // namespace driver
}  // namespace dvvp
}  // namespace analysis

#endif  // ANALYSIS_DVVP_DRIVER_DRV_HAL_LOADER_H
