/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TDT_HOST_INNER_INC_HDC_CLIENT_H
#define TDT_HOST_INNER_INC_HDC_CLIENT_H

#include <map>
#include <list>
#include <string>
#include <memory>
#include <vector>
#include <mutex>

#include "device_comm.h"
#include "hdc_common.h"
#include "inc/message_parse_client.h"

namespace tsd {
    constexpr uint32_t HDC_CLIENT_WAIT_TIMEOUT_MS = 30000U; // 30s
    constexpr uint32_t OPEN_PKT_DEL_WAIT_TIMEOUT_MS = 120000U; // 120s

    /**
     * @ingroup HdcClient
     * @brief HDC通信通道内部实现，继承HdcCommon提供底层HDC驱动交互能力
     *        作为HdcClient的组合成员使用
     */
    class HdcCommChannel : public HdcCommon {
    public:
        HdcCommChannel(const uint32_t devId, const HDCServiceType hdcType);
        ~HdcCommChannel() override;

        TSD_StatusT GetHdcSession(const uint32_t sessionId, HDC_SESSION& session) override;
        uint32_t GetDeviceId() const override;
        HDCServiceType GetHdcServiceType() const override;
        TSD_StatusT GetVersionVerify(const uint32_t sessionId, std::shared_ptr<VersionVerify> &inspector) override;
        bool GetClientFlag() const override { return true; }

        TSD_StatusT ClientInitMsgSize() { return InitMsgSize(); }
        TSD_StatusT ClientRecvMsg(const uint32_t sessionId, HDCMessage& msg, const uint32_t timeout = 0U,
                                  const bool waitFlag = true) { return RecvMsg(sessionId, msg, timeout, waitFlag); }
        void SetIsAdcEnv(bool isAdcEnv) { isAdcEnv_ = isAdcEnv; }
        std::mutex& GetHdcSessionMutex() { return hdcSessionMutex_; }

        // HDC 父连接
        HDC_CLIENT hdcClient_;
        // sessionId和hdcSession的Map
        std::map<uint32_t, HDC_SESSION> hdcClientSessionMap_;
        // sessionId和versionVerify的Map
        std::map<uint32_t, std::shared_ptr<VersionVerify>> hdcClientVerifyMap_;
        // sessionId和hdcSession的Map的锁
        std::recursive_mutex mutextForClientSessionMap_;
        // hdc建立连接和释放的Map锁
        std::mutex mutextForHdcFreeMemoryMap_;
        // 维护可用sessionId number
        std::vector<uint32_t> sessionIdNumVec_;
        // 设备 ID
        uint32_t deviceId_;
        // 服务类型
        HDCServiceType type_;
        // Client连接状态
        bool isClientClose_;
        // 进程PID
        uint32_t hostPid_;
    };

    /**
     * @ingroup HdcClient
     * @brief HDC客户端，实现DeviceComm接口，通过组合方式使用HdcCommon进行底层通信
     */
    class HdcClient : public DeviceComm {
    public:
        /**
        * @ingroup HdcClient
        * @brief hdcClient 根据devId和type获得单例类实例
        * param [in] devId : 设备device ID
        * param [in] type : 服务类型 HDC Server Type
        * @return  hdcClient单例类实例
        */
        static std::shared_ptr<HdcClient> GetInstance(const uint32_t devId, const HDCServiceType hdcType);

        /**
        * @ingroup HdcClient
        * @brief 初始化设备通信，包含预处理和消息长度初始化
        * @param [in] clientPid : 客户端进程ID
        * @param [in] isAdcEnv : 是否ADC环境
        * @param [in] format : 消息格式，默认为protobuf
        * @return TSD_OK:成功，或者其他错误码
        */
        TSD_StatusT Init(const uint32_t clientPid, const bool isAdcEnv,
                         const MessageFormat format = MessageFormat::MSG_FORMAT_PROTOBUF) override;

        /**
         * @ingroup HdcClient
         * @brief 创建通信会话
         * @param [out] sessionId : 会话ID
         * @return TSD_OK:成功 或者其他错误码
         */
        TSD_StatusT CreateSession(uint32_t& sessionId) override;

        /**
         * @ingroup HdcClient
         * @brief 发送数据
         * @param [in] sessionId : 会话ID
         * @param [in] data : 发送数据缓冲区
         * @param [in] dataLen : 数据长度
         * @param [in] isClose : 是否关闭标记
         * @return TSD_OK:成功，或者其他错误码
         */
        TSD_StatusT SendData(const uint32_t sessionId, const uint8_t* data, const uint32_t dataLen,
                             const bool isClose = false) override;

        /**
         * @ingroup HdcClient
         * @brief 接收数据
         * @param [in] sessionId : 会话ID
         * @param [out] data : 接收数据缓冲区
         * @param [out] dataLen : 接收数据实际长度
         * @param [in] ignoreRecvErr : 是否忽略接收错误
         * @param [in] timeout : 超时时间(ms)
         * @return TSD_OK:成功，或者其他错误码
         */
        TSD_StatusT RecvData(const uint32_t sessionId, uint8_t* data, uint32_t& dataLen,
                             const bool ignoreRecvErr = false, const uint32_t timeout = 0U) override;

        /**
        * @ingroup HdcClient
        * @brief 关闭HDC连接，释放相关资源
        */
        void Destroy() override;

        /**
        * @ingroup HdcClient
        * @brief 获取通信连接状态
        * @param [out] status : 连接状态
        * @return TSD_OK:成功，或者其他错误码
        */
        TSD_StatusT GetConnectionStatus(int32_t& status) override;

        /**
        * @ingroup HdcClient
        * @brief 获取设备ID
        * @return 设备ID
        */
        uint32_t GetDeviceId() const override;

        /**
        * @ingroup HdcClient
        * @brief 检查指定特性是否支持
        * @param [in] sessionId : 会话ID
        * @param [in] featureType : 特性类型标识
        * @return true:支持 false:不支持
        */
        bool CheckFeatureSupport(const uint32_t sessionId, const int32_t featureType) override;

        /**
        * @ingroup HdcClient
        * @brief 获取HdcServiceType
        * @return HdcServiceType
        */
        HDCServiceType GetHdcServiceType() const;

        /**
        * @ingroup HdcClient
        * @brief 析构函数
        */
        ~HdcClient() override;

    private:
        /**
        * @ingroup HdcClient
        * @brief HdcClient构造函数
        * param [in] devId : 设备device ID
        * param [in] hdcType : 服务类型 HDC Server Type
        */
        HdcClient(const uint32_t devId, const HDCServiceType hdcType);

        /**
        * @ingroup HdcClient
        * @brief 初始化预处理函数
        * @return TSD_OK:成功，或者其他错误码
        */
        TSD_StatusT InitPre();

        /**
         * @ingroup HdcClient
         * @brief 从hdcClientMap里面删除hdcclient指针
         */
        void ClearClientPtr();

         /**
         * @ingroup HdcClient
         * @brief 关闭所有会话
         */
        void ClearAllSession();

        /**
        * @ingroup HdcClient
        * @brief 销毁HDC CLIENT
        */
        void DestroyClient();

        /**
        * @ingroup HdcClient
        * @brief 检查HDC连接
        * @param [in] sessionId : 会话ID
        * @return TSD_OK:成功 或者其他错误码
        */
        TSD_StatusT CheckHdcConnection(const uint32_t& sessionId);

        HdcClient(const HdcClient&) = delete;
        HdcClient(HdcClient&&) = delete;
        HdcClient& operator=(const HdcClient&) = delete;
        HdcClient& operator=(HdcClient&) = delete;
        HdcClient& operator=(HdcClient&&) = delete;

    private:
        // 组合方式持有HdcCommon通信通道
        std::unique_ptr<HdcCommChannel> hdcComm_;

        // deviceId、type和HdcClient指针对象的Map
        static std::map<uint64_t, std::shared_ptr<HdcClient>> hdcClientMap_;
        // deviceId、type和HdcClient指针对象的Map的锁
        static std::recursive_mutex mutexForhdcClientMap_;
        // 设备ID和服务类型的组合数
        uint64_t index_;
        // 消息格式
        MessageFormat msgFormat_;
    };
}  // namespace tsd

#endif  // TDT_HOST_INNER_INC_HDC_CLIENT_H
