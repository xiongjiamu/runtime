/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TSD_BASIC_COMPONENT_DEVICE_COMM_MESSAGE_BUILD_ADAPTER_H
#define TSD_BASIC_COMPONENT_DEVICE_COMM_MESSAGE_BUILD_ADAPTER_H

#include <cstdint>
#include "proto/tsd_message.pb.h"
#include "device_comm.h"
#include "tsd/status.h"

namespace tsd {
    /**
     * @ingroup MessageBuildAdapter
     * @brief 消息构建适配器，负责在使用DeviceComm发送数据时对原始数据进行转换，
     *        以及在DeviceComm接收到消息时对其进行转译。
     *        当前仅支持protobuf格式（HDCMessage），后续可扩展其他格式
     */
    class MessageBuildAdapter {
    public:
        /**
         * @ingroup MessageBuildAdapter
         * @brief 将HDCMessage序列化到缓冲区（发送前转换）
         * @param [in] msg : 待序列化的HDCMessage消息
         * @param [out] buffer : 输出缓冲区，最大DEVICE_COMM_MAX_MSG_SIZE字节
         * @param [in] bufferSize : 缓冲区大小
         * @param [out] dataLen : 序列化后的实际数据长度
         * @return TSD_OK:成功，或者其他错误码
         */
        static TSD_StatusT Serialize(const HDCMessage& msg, uint8_t* buffer,
                                     const uint32_t bufferSize, uint32_t& dataLen);

        /**
         * @ingroup MessageBuildAdapter
         * @brief 将缓冲区数据反序列化为HDCMessage（接收后转译）
         * @param [in] buffer : 输入缓冲区
         * @param [in] dataLen : 缓冲区数据长度
         * @param [out] msg : 反序列化后的HDCMessage消息
         * @return TSD_OK:成功，或者其他错误码
         */
        static TSD_StatusT Deserialize(const uint8_t* buffer, const uint32_t dataLen, HDCMessage& msg);

    private:
        MessageBuildAdapter() = delete;
        ~MessageBuildAdapter() = delete;
        MessageBuildAdapter(const MessageBuildAdapter&) = delete;
        MessageBuildAdapter& operator=(const MessageBuildAdapter&) = delete;
    };
}  // namespace tsd
#endif  // TSD_BASIC_COMPONENT_DEVICE_COMM_MESSAGE_BUILD_ADAPTER_H
