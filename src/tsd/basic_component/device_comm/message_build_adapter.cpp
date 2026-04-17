/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "message_build_adapter.h"
#include "log.h"

namespace tsd {
    /**
     * @ingroup MessageBuildAdapter
     * @brief 将HDCMessage序列化到缓冲区（发送前转换）
     */
    TSD_StatusT MessageBuildAdapter::Serialize(const HDCMessage& msg, uint8_t* buffer,
                                               const uint32_t bufferSize, uint32_t& dataLen)
    {
        if (buffer == nullptr) {
            TSD_ERROR("Serialize failed, buffer is null");
            return TSD_INTERNAL_ERROR;
        }

        const uint32_t msgSize = static_cast<uint32_t>(msg.ByteSizeLong());
        if (msgSize > bufferSize) {
            TSD_ERROR("Serialize failed, msgSize[%u] exceeds bufferSize[%u]", msgSize, bufferSize);
            return TSD_INTERNAL_ERROR;
        }

        if (!msg.SerializeToArray(buffer, static_cast<int32_t>(bufferSize))) {
            TSD_ERROR("Serialize HDCMessage to buffer failed");
            return TSD_INTERNAL_ERROR;
        }

        dataLen = msgSize;
        return TSD_OK;
    }

    /**
     * @ingroup MessageBuildAdapter
     * @brief 将缓冲区数据反序列化为HDCMessage（接收后转译）
     */
    TSD_StatusT MessageBuildAdapter::Deserialize(const uint8_t* buffer, const uint32_t dataLen, HDCMessage& msg)
    {
        if (buffer == nullptr) {
            TSD_ERROR("Deserialize failed, buffer is null");
            return TSD_INTERNAL_ERROR;
        }

        if (dataLen == 0U) {
            TSD_ERROR("Deserialize failed, dataLen is 0");
            return TSD_INTERNAL_ERROR;
        }

        if (!msg.ParseFromArray(buffer, static_cast<int32_t>(dataLen))) {
            TSD_ERROR("Deserialize buffer to HDCMessage failed");
            return TSD_INTERNAL_ERROR;
        }

        return TSD_OK;
    }
}  // namespace tsd
