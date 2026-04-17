/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TSD_BASIC_COMPONENT_DEVICE_COMM_DEVICE_COMM_H
#define TSD_BASIC_COMPONENT_DEVICE_COMM_DEVICE_COMM_H

#include <cstdint>
#include "tsd/status.h"

namespace tsd {
    // 消息格式枚举，初始化时由使用方指定
    enum class MessageFormat : uint32_t {
        MSG_FORMAT_PROTOBUF = 0,     // protobuf格式
        MSG_FORMAT_MAX
    };

    // DeviceComm收发消息最大缓冲区大小 4K
    constexpr uint32_t DEVICE_COMM_MAX_MSG_SIZE = 4096U;

    /**
     * @ingroup DeviceComm
     * @brief 设备通信抽象基类，提供与device建立连接、发送消息、接收消息的纯虚接口
     *        对外接口解除与HDCMessage类的依赖，使用最大4K的内存缓冲区进行消息收发
     */
    class DeviceComm {
    public:
        virtual ~DeviceComm() = default;

        /**
         * @ingroup DeviceComm
         * @brief 初始化设备通信
         * @param [in] clientPid : 客户端进程ID
         * @param [in] isAdcEnv : 是否ADC环境
         * @param [in] format : 消息格式，默认为protobuf
         * @return TSD_OK:成功，或者其他错误码
         */
        virtual TSD_StatusT Init(const uint32_t clientPid, const bool isAdcEnv,
                                 const MessageFormat format = MessageFormat::MSG_FORMAT_PROTOBUF) = 0;

        /**
         * @ingroup DeviceComm
         * @brief 创建通信会话
         * @param [out] sessionId : 会话ID
         * @return TSD_OK:成功 或者其他错误码
         */
        virtual TSD_StatusT CreateSession(uint32_t& sessionId) = 0;

        /**
         * @ingroup DeviceComm
         * @brief 发送数据，发送方在调用前将内容拷贝到data缓冲区
         * @param [in] sessionId : 会话ID
         * @param [in] data : 发送数据缓冲区指针，最大DEVICE_COMM_MAX_MSG_SIZE字节
         * @param [in] dataLen : 发送数据长度
         * @param [in] isClose : 是否关闭标记
         * @return TSD_OK:成功，或者其他错误码
         */
        virtual TSD_StatusT SendData(const uint32_t sessionId, const uint8_t* data, const uint32_t dataLen,
                                     const bool isClose = false) = 0;

        /**
         * @ingroup DeviceComm
         * @brief 接收数据，DeviceComm实现负责将结果拷贝到data缓冲区
         * @param [in] sessionId : 会话ID
         * @param [out] data : 接收数据缓冲区指针，最大DEVICE_COMM_MAX_MSG_SIZE字节
         * @param [out] dataLen : 接收数据实际长度
         * @param [in] ignoreRecvErr : 是否忽略接收错误
         * @param [in] timeout : 超时时间(ms)，0表示使用默认超时
         * @return TSD_OK:成功，或者其他错误码
         */
        virtual TSD_StatusT RecvData(const uint32_t sessionId, uint8_t* data, uint32_t& dataLen,
                                     const bool ignoreRecvErr = false, const uint32_t timeout = 0U) = 0;

        /**
         * @ingroup DeviceComm
         * @brief 关闭通信连接，释放相关资源
         */
        virtual void Destroy() = 0;

        /**
         * @ingroup DeviceComm
         * @brief 获取通信连接状态
         * @param [out] status : 连接状态
         * @return TSD_OK:成功，或者其他错误码
         */
        virtual TSD_StatusT GetConnectionStatus(int32_t& status) = 0;

        /**
         * @ingroup DeviceComm
         * @brief 获取设备ID
         * @return 设备ID
         */
        virtual uint32_t GetDeviceId() const = 0;

        /**
         * @ingroup DeviceComm
         * @brief 检查指定特性是否支持
         * @param [in] sessionId : 会话ID
         * @param [in] featureType : 特性类型标识
         * @return true:支持 false:不支持
         */
        virtual bool CheckFeatureSupport(const uint32_t sessionId, const int32_t featureType) = 0;

    protected:
        DeviceComm() = default;
        DeviceComm(const DeviceComm&) = delete;
        DeviceComm(DeviceComm&&) = delete;
        DeviceComm& operator=(const DeviceComm&) = delete;
        DeviceComm& operator=(DeviceComm&&) = delete;
    };
}  // namespace tsd
#endif  // TSD_BASIC_COMPONENT_DEVICE_COMM_DEVICE_COMM_H
