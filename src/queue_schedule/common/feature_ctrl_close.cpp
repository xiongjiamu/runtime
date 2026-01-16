/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "driver/ascend_hal.h"
#include "bqs_log.h"
#include "queue_schedule_feature_ctrl.h"
#define AICPU_PLAT_GET_CHIP(type)           (((type) >> 8U) & 0xffU)

namespace bqs {
    typedef enum tagChipType {
        CHIP_BEGIN = 0,
        CHIP_MINI = CHIP_BEGIN,
        CHIP_CLOUD = 1,
        CHIP_MDC = 2,
        CHIP_LHISI = 3,
        CHIP_DC = 4,
        CHIP_CLOUD_V2 = 5,
        CHIP_NO_DEVICE = 6,
        CHIP_MINI_V3 = 7,
        CHIP_5612 = 8, /* 1910b tiny */
        CHIP_NANO = 9,
        CHIP_1636 = 10,
        CHIP_AS31XM1 = 11,
        CHIP_610LITE = 12,
        CHIP_CLOUD_V3 = 13, // drive used, runtime not used
        CHIP_BS9SX1A = 14,  /* BS9SX1A */
        CHIP_950 = 15,
        CHIP_CLOUD_V5 = 16,
        CHIP_MC62CM12A = 17,  /* MC62CM12A */
        CHIP_END
    } ChipType_t;

    static bool IsMdc(uint32_t deviceId)
    {
        int64_t hardwareVersion = 0;
        const drvError_t ret = halGetDeviceInfo(deviceId, static_cast<int32_t>(MODULE_TYPE_SYSTEM),
                                                static_cast<int32_t>(INFO_TYPE_VERSION), &hardwareVersion);
        if (ret != DRV_ERROR_NONE) {
            BQS_LOG_ERROR("get device[%u] cpu info failed, ret[%d].", deviceId, static_cast<int32_t>(ret));
            return false;
        }
        const ChipType_t chipType = static_cast<ChipType_t>(AICPU_PLAT_GET_CHIP(static_cast<uint64_t>(hardwareVersion)));
        BQS_LOG_RUN_INFO("Get hardware version[%d] success.", static_cast<int32_t>(chipType));
        return ((chipType == CHIP_MDC) || (chipType == CHIP_AS31XM1) || (chipType == CHIP_610LITE));
    }


    bool QSFeatureCtrl::IsSupportSetVisibleDevices(int64_t chip)
    {
        bool flag = false;
        ChipType_t g_chipType = static_cast<ChipType_t>(chip);
        switch (g_chipType) {
            case CHIP_CLOUD:
            case CHIP_DC:
            case CHIP_CLOUD_V2:
            case CHIP_MINI_V3:
            case CHIP_950:
                flag = true;
                break;
            default:
                flag = false;
                break;
        }
        return flag;
    }

    bool QSFeatureCtrl::ShouldSetThreadFIFO(uint32_t deviceId)
    {
        return IsMdc(deviceId);
    }

    bool QSFeatureCtrl::ShouldAddToCGroup(uint32_t deviceId)
    {
        return !IsMdc(deviceId);
    }

    bool QSFeatureCtrl::UseErrorLogThreshold(uint32_t deviceId)
    {
        return IsMdc(deviceId);
    }

    bool QSFeatureCtrl::ShouldDisableRecvRequestEvent(uint32_t deviceId)
    {
        return IsMdc(deviceId);
    }

    bool QSFeatureCtrl::ShouldSetPidPriority(uint32_t deviceId)
    {
        return IsMdc(deviceId);
    }
}