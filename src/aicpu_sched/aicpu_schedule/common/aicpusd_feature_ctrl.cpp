/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "aicpusd_feature_ctrl.h"

#include <cstring>
#include "aicpusd_hal_interface_ref.h"
#include "aicpusd_status.h"
#include "aicpusd_common.h"
#define AICPU_PLAT_GET_CHIP(type)           (((type) >> 8U) & 0xffU)

namespace AicpuSchedule {
constexpr uint32_t SOC_VERSION_LEN = 50U;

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

void FeatureCtrl::Init(const int64_t hardwareVersion, const uint32_t deviceId)
{
    const ChipType_t chipType = static_cast<ChipType_t>(AICPU_PLAT_GET_CHIP(static_cast<uint64_t>(hardwareVersion)));
    if (chipType == CHIP_CLOUD_V5) {
        aicpuFeatureUseMsqV2_ = true;
    }

    if ((chipType == CHIP_MDC) || (chipType == CHIP_AS31XM1) || (chipType == CHIP_610LITE) || (chipType == CHIP_MC62CM12A)) {
        aicpuFeatureInitDrvScheModule_ = false;
        aicpuFeatureLoadExtendKernelSo_= false;
        aicpuFeatureAddToCGroup_ = false;
        aicpuFeatureSubmitTaskOneByOne_ = true;
        aicpuFeatureMonitorWork_ = false;
        aicpuFeatureSetModelNullData_ = false;
    }
    if ((chipType == CHIP_CLOUD) || (chipType == CHIP_CLOUD_V2) || (chipType == CHIP_950)) {
        aicpuFeatureBindPidByHal_ = true;
    }

    if ((chipType == CHIP_CLOUD_V2) && (&halGetSocVersion != nullptr)) {
        char_t socVersion[SOC_VERSION_LEN] = {};
        const auto drvRet = halGetSocVersion(deviceId, &socVersion[0U], SOC_VERSION_LEN);
        aicpusd_info("socVersion is %s", &socVersion[0U]);
        if ((drvRet == DRV_ERROR_NONE) &&
            (strncmp(&socVersion[0U], "Ascend910_93", strnlen("Ascend910_93", SOC_VERSION_LEN)) == 0)) {
            aicpuFeatureDoubleDieProduct_ = true;
            aicpusd_info("set isDoubleDieProduct_");
        }
    }

    if (chipType == CHIP_CLOUD_V2) {
        aicpuFeatureCheckEventSender_ = true;
    }
}

bool FeatureCtrl::IsAosCore()
{
#ifdef _AOSCORE_
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::ShouldAddtocGroup()
{
#ifdef _PRODUCT_TYPE_MDC_
    return false;
#else
    return true;
#endif
}

bool FeatureCtrl::ShouldSkipSupplyEvent()
{
#ifdef _PRODUCT_TYPE_310P_
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::IsBindPidByHal()
{
#ifdef SUPPORT_HAL_BIND_PID
    return true;
#else
    return aicpuFeatureBindPidByHal_;
#endif
}

bool FeatureCtrl::IsHeterogeneousProduct()
{
#ifdef _PRODUCT_TYPE_HELPER_
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::IsNoNeedDumpOpDebugProduct()
{
#ifdef _PRODUCT_TYPE_HELPER_
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::IsDoubleDieProduct()
{
#ifdef _ASCEND910_93_EX_
    return true;
#else
    return aicpuFeatureDoubleDieProduct_;
#endif
}

bool FeatureCtrl::BindCpuOnlyOneDevice()
{
#ifdef BIND_CPU_ONLY_ONE_DEVICE
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::LoadKernelSo()
{
#ifdef LOAD_KERNEL_SO
    return true;
#else
    return false;
#endif
}

bool FeatureCtrl::IfCheckEventSender()
{
#ifdef EVENT_SCH_SENDER_CHECK
    return true;
#else
    return aicpuFeatureCheckEventSender_;
#endif
}

bool FeatureCtrl::IsUseMsqV2()
{
    return aicpuFeatureUseMsqV2_;
}

bool FeatureCtrl::ShouldInitDrvThread() 
{
    return aicpuFeatureInitDrvScheModule_;
}

bool FeatureCtrl::ShouldLoadExtendKernelSo() 
{
    return aicpuFeatureLoadExtendKernelSo_;
}

bool FeatureCtrl::ShouldSubmitTaskOneByOne()
{
    return aicpuFeatureSubmitTaskOneByOne_;
}

bool FeatureCtrl::ShouldMonitorWork() 
{
    return aicpuFeatureMonitorWork_;
}

bool FeatureCtrl::ShouldSetModuleNullData() 
{
    return aicpuFeatureSetModelNullData_;
}

} // namespace AicpuSchedule

