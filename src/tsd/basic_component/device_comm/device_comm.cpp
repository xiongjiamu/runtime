/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "device_comm.h"

#include "hdc_client.h"
#include "inc/basic_define.h"
#include "tsd_util_func.h"
#include "log.h"

namespace tsd {
    std::map<uint64_t, std::shared_ptr<DeviceComm>> DeviceComm::deviceCommMap_;
    std::recursive_mutex DeviceComm::mutexForDeviceCommMap_;

    /**
    * @ingroup DeviceComm
    * @brief DeviceComm构造函数
    */
    DeviceComm::DeviceComm(const uint32_t devId, const DeviceCommType commType)
        : deviceId_(devId),
          commType_(commType),
          index_(MakeKey(devId, commType))
    {
    }

    /**
    * @ingroup DeviceComm
    * @brief 计算 deviceId 与 commType 组合 key
    */
    uint64_t DeviceComm::MakeKey(const uint32_t devId, const DeviceCommType commType)
    {
        return ((static_cast<uint64_t>(devId)) << 32U) | (static_cast<uint64_t>(commType));
    }

    /**
    * @ingroup DeviceComm
    * @brief 静态工厂函数，根据 commType 生成具体子类实例并维护单例
    * @param [in] devId : 建立连接的Device设备ID
    * @param [in] commType : 设备通信类型
    * @return DeviceComm单例类实例
    */
    std::shared_ptr<DeviceComm> DeviceComm::GetInstance(const uint32_t devId, const DeviceCommType commType)
    {
        // 校验Client端，device ID范围[0-128]
        if (devId >= MAX_DEVNUM_PER_HOST) {
            TSD_ERROR("deviceId=%u is not supported, not in [0-128]", devId);
            return nullptr;
        }
        if (commType >= DeviceCommType::DEVICE_COMM_TYPE_TOTAL_NUM) {
            TSD_ERROR("DeviceCommType=%u is not supported", static_cast<uint32_t>(commType));
            return nullptr;
        }
        const uint64_t commIndex = MakeKey(devId, commType);
        std::shared_ptr<DeviceComm> deviceCommPtr = nullptr;
        {
            const std::lock_guard<std::recursive_mutex> lk(mutexForDeviceCommMap_);
            const auto iter = deviceCommMap_.find(commIndex);
            if (iter != deviceCommMap_.end()) {
                deviceCommPtr = iter->second;
            } else {
                switch (commType) {
                    case DeviceCommType::HDC:
                        deviceCommPtr.reset(new(std::nothrow) HdcClient(devId, HDCServiceType::TSD));
                        break;
                    default:
                        TSD_ERROR("DeviceCommType=%u is not supported", static_cast<uint32_t>(commType));
                        return nullptr;
                }
                TSD_CHECK((deviceCommPtr != nullptr), nullptr, "Fail to create deviceCommPtr");
                (void)deviceCommMap_.insert(std::make_pair(commIndex, deviceCommPtr));
            }
        }
        return deviceCommPtr;
    }
} // namespace tsd
