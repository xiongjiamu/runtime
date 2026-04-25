/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef BQS_SERVER_H
#define BQS_SERVER_H

#include <condition_variable>
#include <vector>
#include "proto/easycom_message.pb-c.h"
#include "common/bqs_pbc_helper.h"

#include "bqs_status.h"
#include "bqs_log.h"
#include "bqs_msg.h"
#include "bind_relation.h"

namespace bqs {
class BqsServer {
public:
    static BqsServer &GetInstance();

    BqsServer(const BqsServer &) = delete;
    BqsServer(BqsServer &&) = delete;
    BqsServer &operator=(const BqsServer &) = delete;
    BqsServer &operator=(BqsServer &&) = delete;

    BqsStatus InitBqsServer(const std::string &qsInitGrpName, const uint32_t deviceId);

    // Ingest an incoming request buffer coming off the easycomm pipe.
    void HandleBqsReqMsg(const uint32_t msgId, const char_t *const data, const uint32_t dataSize);

    // Emit the pre-serialized response buffer back to the client.
    void SendRspMsg(const int fd, const uint32_t msgId) const;

    // Bind/unbind worker thread callback.
    void BindMsgProc();

private:
    BqsServer();
    ~BqsServer();

    BqsStatus InitHandler() const;

    void WaitBindMsgProc();

    // --- request handlers -------------------------------------------------
    // Each of these reads the already-unpacked request from `bqsReqMsg_` and
    // populates response builders owned by this object. They do NOT serialize.
    void ParseBindMsg();
    void ParseUnbindMsg();
    void ParseGetBindMsg();
    void ParseGetPagedBindMsg();

    int32_t UnbindRelation(BindRelation &relationInstance,
        const Bqs__BQSQueryMsg__QsQueryType queryType, EntityInfo &srcId, EntityInfo &dstId) const;

    void SerializeGetBindRspBySrc(const uint32_t srcId);
    void SerializeGetBindRspByDst(const uint32_t dstId);
    void SerializeGetBindRsp(
        const Bqs__BQSQueryMsg__QsQueryType queryType, const uint32_t srcId,
        const uint32_t dstId);

    void RelationsCopy(std::vector<std::tuple<uint32_t, uint32_t>> &relations, const uint32_t oldSize,
        const std::unordered_map<EntityInfo, std::unordered_set<EntityInfo, EntityInfoHash>, EntityInfoHash> &srcMap)
        const;
    void AppendRelations(std::vector<std::tuple<uint32_t, uint32_t>> &relations,
        const std::unordered_map<EntityInfo, std::unordered_set<EntityInfo, EntityInfoHash>, EntityInfoHash> &srcMap)
        const;

    void InitBuff() const;

    void FillGetBindRspBySrc(const uint32_t srcId,
        const std::unordered_set<EntityInfo, EntityInfoHash> &dstSet,
        bool isAbnormal, BindQueueMsgsBuilder &bqsBindQueueMsgBuff) const;

    void FillGetBindRspByDst(const std::unordered_set<EntityInfo, EntityInfoHash> &srcSet,
        const uint32_t dstId, bool isAbnormal, BindQueueMsgsBuilder &bqsBindQueueMsgBuff) const;

    // Resets response builders so that a new response can be assembled.
    void ResetResponseState();

    // Serializes `respMsg_` (plus all sub-message builders wired into it) to
    // `serializedResp_` for SendRspMsg() to emit.
    BqsStatus FinalizeResponse();

private:
    uint32_t msgId_;  // msg id from client

    // Request state: holds an unpacked-and-owned Bqs__BQSMsg.
    BQSMsgHandle bqsReqMsg_;

    // Response state: built incrementally by the Parse* methods.
    Bqs__BQSMsg respMsg_;
    BindQueueRspsBuilder respMsgsBuilder_;  // for .resp_msgs
    BindQueueMsgsBuilder bindQueueMsgsBuilder_;  // for .bind_queue_msgs
    Bqs__BQSPagedMsg pagedRespStorage_;  // for .paged_msg
    bool hasPagedResp_;

    std::vector<uint8_t> serializedResp_;

    std::condition_variable cv_;
    std::mutex mutex_;
    bool processing_;
    bool done_;

    const uint32_t qsGroupId_ = 1000U;
    std::string qsInitGroupName_;
    uint32_t deviceId_ = 0U;
};
}  // namespace bqs
#endif  // BQS_SERVER_H
