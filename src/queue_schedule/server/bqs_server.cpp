/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "server/bqs_server.h"

#include <csignal>
#include <algorithm>
#include <cstring>
#include <securec.h>
#include "easy_comm.h"
#include "driver/ascend_hal.h"

#include "queue_manager.h"
#include "statistic_manager.h"
#include "router_server.h"
#include "common/bqs_log.h"
#include "aicpu_sched/common/type_def.h"

namespace bqs {
namespace {
std::mutex g_bqsMutex;
constexpr const char_t *BQS_SERVER_THREAD_NAME_PREFIX = "bqs_server";

void RpcHandler(const int32_t fd, EzcomRequest *const req)
{
    if (req == nullptr) {
        BQS_LOG_RUN_INFO("Pipe of client has been closed, fd:%d.", fd);
        (void)EzcomClosePipe(fd);
        return;
    }

    const std::unique_lock<std::mutex> lk(g_bqsMutex);
    BQS_LOG_INFO("BqsServer receive a request, id = %u, msg_size = %u", req->id, req->size);
    BqsServer::GetInstance().HandleBqsReqMsg(req->id, reinterpret_cast<const char_t *>(req->data), req->size);
    BqsServer::GetInstance().SendRspMsg(fd, req->id);
    BQS_LOG_INFO("BqsServer HandleBqsReqMsg a request success, id = %u, msg_size = %u", req->id, req->size);
}

void NodeHandlerWrapper(const int32_t fd, const char_t *const clientName, const int32_t nameLen)
{
    (void)fd;
    if ((clientName == nullptr) || (nameLen <= 0)) {
        BQS_LOG_ERROR("Client name is nullptr");
        return;
    }
    (void)pthread_setname_np(pthread_self(), BQS_SERVER_THREAD_NAME_PREFIX);
}
}  // namespace

BqsServer::BqsServer() : msgId_(0U), hasPagedResp_(false), processing_(false), done_(false)
{
    bqs__bqsmsg__init(&respMsg_);
    bqs__bqspaged_msg__init(&pagedRespStorage_);
}

BqsServer::~BqsServer() {}

BqsServer &BqsServer::GetInstance()
{
    static BqsServer instance;
    return instance;
}

void BqsServer::ResetResponseState()
{
    respMsgsBuilder_.Reset();
    bindQueueMsgsBuilder_.Reset();
    bqs__bqspaged_msg__init(&pagedRespStorage_);
    hasPagedResp_ = false;
    bqs__bqsmsg__init(&respMsg_);
    serializedResp_.clear();
}

BqsStatus BqsServer::FinalizeResponse()
{
    // Wire builders into respMsg_ unconditionally; protobuf-c skips empty
    // optional sub-messages when they are null, but we always want valid
    // pointers if the builder was touched.
    Bqs__BQSBindQueueRsps *rsps = respMsgsBuilder_.Get();
    if (rsps->n_bind_result_vec > 0U) {
        respMsg_.resp_msgs = rsps;
    }
    Bqs__BQSBindQueueMsgs *msgs = bindQueueMsgsBuilder_.Get();
    if (msgs->n_bind_queue_vec > 0U) {
        respMsg_.bind_queue_msgs = msgs;
    }
    if (hasPagedResp_) {
        respMsg_.paged_msg = &pagedRespStorage_;
    }

    const size_t msgLen = bqs__bqsmsg__get_packed_size(&respMsg_);
    serializedResp_.resize(msgLen);
    if (msgLen > 0U) {
        const size_t packed = bqs__bqsmsg__pack(&respMsg_, serializedResp_.data());
        if (packed != msgLen) {
            BQS_LOG_ERROR("Serialize response msg failed, expected=%zu, actual=%zu.", msgLen, packed);
            return BQS_STATUS_INNER_ERROR;
        }
    }
    return BQS_STATUS_OK;
}

void BqsServer::InitBuff() const
{
    BuffCfg defaultCfg = {};
    const int32_t drvRet = halBuffInit(&defaultCfg);
    if ((drvRet != DRV_ERROR_NONE) && (drvRet != DRV_ERROR_REPEATED_INIT)) {
        BQS_LOG_ERROR("[BqsServer]Buffer initial failed ret[%d]", drvRet);
        return;
    }
    BQS_LOG_INFO("[RouterServer] Buffer init success ret = %d", drvRet);
}

void BqsServer::HandleBqsReqMsg(const uint32_t msgId, const char_t *const data, const uint32_t dataSize)
{
    BQS_LOG_INFO("Bind relation, stage [server:receive], type [request], msg [id = %u]", msgId);
    msgId_ = msgId;
    ResetResponseState();
    if (data == nullptr) {
        BQS_LOG_ERROR("Request of BqsClient is nullptr.");
        return;
    }
    if (dataSize < BQS_MSG_HEAD_SIZE) {
        BQS_LOG_ERROR("Request of BqsClient size:%u should be not less than head:%u.", dataSize, BQS_MSG_HEAD_SIZE);
        return;
    }
    InitBuff();
    const uint32_t currMsgSize = *(PtrToPtr<const char_t, const uint32_t>(data));
    if (currMsgSize != dataSize) {
        BQS_LOG_ERROR("message error, head_msg_content = %u, request_size = %u", currMsgSize, dataSize);
        return;
    }
    const uint32_t parseLength = currMsgSize - BQS_MSG_HEAD_SIZE;
    Bqs__BQSMsg *unpacked = bqs__bqsmsg__unpack(nullptr, static_cast<size_t>(parseLength),
                                                 PtrToPtr<const char_t, const uint8_t>(data + BQS_MSG_HEAD_SIZE));
    if (unpacked == nullptr) {
        BQS_LOG_ERROR("Failed to unpack bqs request.");
        return;
    }
    bqsReqMsg_.Assign(unpacked);

    BQS_LOG_INFO("BqsServer request msg type{%d:BIND, %d:UNBIND, %d:GET_BIND, %d:GET_ALL_BIND}:%d begin to process",
        BQS__BQSMSG__MSG_TYPE__BIND, BQS__BQSMSG__MSG_TYPE__UNBIND,
        BQS__BQSMSG__MSG_TYPE__GET_BIND, BQS__BQSMSG__MSG_TYPE__GET_ALL_BIND,
        bqsReqMsg_->msg_type);
    switch (bqsReqMsg_->msg_type) {
        case BQS__BQSMSG__MSG_TYPE__GET_BIND:
            StatisticManager::GetInstance().GetBindStat();
            ParseGetBindMsg();
            break;
        case BQS__BQSMSG__MSG_TYPE__GET_ALL_BIND:
            StatisticManager::GetInstance().GetAllBindStat();
            ParseGetPagedBindMsg();
            break;
        case BQS__BQSMSG__MSG_TYPE__BIND:
            StatisticManager::GetInstance().BindStat();
            WaitBindMsgProc();
            break;
        case BQS__BQSMSG__MSG_TYPE__UNBIND:
            StatisticManager::GetInstance().UnbindStat();
            WaitBindMsgProc();
            break;
        default:
            BQS_LOG_ERROR("BqsServer receive unsupported msg type:%d", bqsReqMsg_->msg_type);
            break;
    }

    (void)FinalizeResponse();
    BQS_LOG_INFO("BqsServer HandleBqsMsg end");
}

void BqsServer::WaitBindMsgProc()
{
    BQS_LOG_INFO("Bind relation [add/del], stage [server:enqueue], type [request], msg [id = %u]", msgId_);
    std::unique_lock<std::mutex> bqsLock(mutex_);
    const BqsStatus ret = QueueManager::GetInstance().EnqueueRelationEvent();
    if (ret == BQS_STATUS_OK) {
        done_ = false;
        BQS_LOG_INFO("Bind relation [add/del], stage [server:wait], type [request], msg [id = %u]", msgId_);
        (void)cv_.wait_for(bqsLock, std::chrono::milliseconds(MAX_WAITING_NOTIFY), [this] { return done_; });
        while ((!done_) && (processing_)) {
            cv_.wait(bqsLock);
        }
        if (!done_) {
            QueueManager::GetInstance().LogErrorRelationQueueStatus();
            BQS_LOG_ERROR("Bind relation [add/del], stage [server:wait], msg [id:%u] timeout, relation queue[enqueue "
                          "cnt:%lu, dequeue cnt:%lu].",
                msgId_,
                StatisticManager::GetInstance().GetRelationEnqueCnt(),
                StatisticManager::GetInstance().GetRelationDequeCnt());
        }
    }
    BQS_LOG_INFO("BqsServer WaitBindMsgProc end, msg [id = %u]", msgId_);
}

void BqsServer::BindMsgProc()
{
    BQS_LOG_INFO("BqsServer BindMsgProc begin.");
    {
        const std::unique_lock<std::mutex> bqsLock(mutex_);
        processing_ = true;
    }
    if (bqsReqMsg_.Valid()) {
        if (bqsReqMsg_->msg_type == BQS__BQSMSG__MSG_TYPE__BIND) {
            ParseBindMsg();
        } else if (bqsReqMsg_->msg_type == BQS__BQSMSG__MSG_TYPE__UNBIND) {
            ParseUnbindMsg();
        } else {
            BQS_LOG_ERROR("Invalid request type[%d]", static_cast<int32_t>(bqsReqMsg_->msg_type));
        }
    }
    bqsReqMsg_.Reset();

    {
        const std::unique_lock<std::mutex> bqsLock(mutex_);
        processing_ = false;
        done_ = true;
        cv_.notify_one();
    }
    BQS_LOG_INFO("BqsServer BindMsgProc end.");
}

BqsStatus BqsServer::InitHandler() const
{
    BQS_LOG_INFO("BqsServer service handler init begin.");
    struct EzcomServerAttr serverAttr;
    serverAttr.openCallback = &NodeHandlerWrapper;
    serverAttr.handler = &RpcHandler;
    serverAttr.gid = qsGroupId_;
    const auto err = EzcomCreateServer(&serverAttr);
    if (err < 0) {
        BQS_LOG_ERROR("Init server failed, another process may have already owned the server. errno = %d.", err);
        return BQS_STATUS_EASY_COMM_ERROR;
    }
    return BQS_STATUS_OK;
}

BqsStatus BqsServer::InitBqsServer(const std::string &qsInitGrpName, const uint32_t deviceId)
{
    BQS_LOG_INFO("BqsServer Init begin.");
    (void)signal(SIGPIPE, SIG_IGN);

    const BqsStatus ret = InitHandler();
    if (ret != BQS_STATUS_OK) {
        return ret;
    }
    qsInitGroupName_ = qsInitGrpName;
    deviceId_ = deviceId;
    BQS_LOG_INFO("BqsServer Init success.");
    return BQS_STATUS_OK;
}

void BqsServer::SendRspMsg(const int32_t fd, const uint32_t msgId) const
{
    BQS_LOG_INFO("Bind relation, stage [server:send], type [response], msg [fd = %d, id = %u]", fd, msgId);

    const uint32_t msgLen = static_cast<uint32_t>(serializedResp_.size());
    const uint32_t respLength = msgLen + BQS_MSG_HEAD_SIZE;
    char_t *const respData = new (std::nothrow) char_t[respLength];
    if (respData == nullptr) {
        BQS_LOG_ERROR("Malloc memory error, respData is nullptr");
        return;
    }

    bool isOverflow = false;
    BqsCheckAssign32UAdd(msgLen, BQS_MSG_HEAD_SIZE, *(reinterpret_cast<uint32_t *>(respData)), isOverflow);
    if (isOverflow) {
        BQS_LOG_ERROR("msgLen[%u] is too big.", msgLen);
        delete[] respData;
        return;
    }
    if (msgLen > 0U) {
        (void)memcpy_s(respData + BQS_MSG_HEAD_SIZE, msgLen, serializedResp_.data(), msgLen);
    }

    EzcomResponse resp = {0U};
    resp.id = msgId;
    resp.data = reinterpret_cast<uint8_t *>(respData);
    resp.size = respLength;
    BQS_LOG_INFO("EzcomSendResponse begin, fd=%d, msgId=%u", fd, msgId);
    int32_t ret = EzcomSendResponse(fd, &resp);
    if (ret == -EAGAIN) {
        ret = EzcomSendResponse(fd, &resp);
        BQS_LOG_INFO("Need to retry ezcom send, fd=%d, msgId=%u", fd, msgId);
    }
    if (ret != 0) {
        BQS_LOG_ERROR("EzcomSendResponse end, fd=%d, msgId=%u, result=failed, ret=%d", fd, msgId, ret);
    } else {
        BQS_LOG_INFO("EzcomSendResponse end, fd=%d, msgId=%u, result=success", fd, msgId);
    }

    delete[] respData;
    StatisticManager::GetInstance().ResponseStat();
}

// ----------------------------------------------------------------------------
// request handlers (operate on bqsReqMsg_ + builders)
// ----------------------------------------------------------------------------

void BqsServer::ParseBindMsg()
{
    BQS_LOG_INFO("Bind relation [add], stage [server:process], type [request], msg [id:%u].", msgId_);
    if (!bqsReqMsg_.Valid() || bqsReqMsg_->bind_queue_msgs == nullptr) {
        BQS_LOG_ERROR("ParseBindMsg: request lacks bind_queue_msgs.");
        return;
    }
    const Bqs__BQSBindQueueMsgs *const bindQueueMsgs = bqsReqMsg_->bind_queue_msgs;

    auto &relationInstance = BindRelation::GetInstance();

    for (size_t i = 0U; i < bindQueueMsgs->n_bind_queue_vec; i++) {
        const Bqs__BQSBindQueueMsg *const bindQueueMsg = bindQueueMsgs->bind_queue_vec[i];
        const uint32_t srcQid = bindQueueMsg->src_queue_id;
        const uint32_t dstQid = bindQueueMsg->dst_queue_id;

        EntityInfo src(srcQid, deviceId_);
        EntityInfo dst(dstQid, deviceId_);
        int32_t result = BQS_STATUS_OK;
        auto drvRet = halQueueAttach(deviceId_, srcQid, 0);
        drvRet = (drvRet == DRV_ERROR_NONE) ? halQueueAttach(deviceId_, dstQid, 0) : drvRet;
        if (drvRet == DRV_ERROR_NONE) {
            result = relationInstance.Bind(src, dst);
        } else {
            BQS_LOG_ERROR("Fail to attach src queue[%u] or dst queue[%u], result[%d]", srcQid, dstQid, drvRet);
            result = BQS_STATUS_DRIVER_ERROR;
        }
        Bqs__BQSBindQueueRsp *const rsp = respMsgsBuilder_.Add();
        rsp->bind_result = result;
        BQS_LOG_RUN_INFO("Bind relation [add], stage [server:process], relation [srcQid:%u, dstQid:%u, result:%d]",
            srcQid, dstQid, result);
    }
    relationInstance.Order();
}

int32_t BqsServer::UnbindRelation(BindRelation &relationInstance,
    const Bqs__BQSQueryMsg__QsQueryType queryType, EntityInfo &srcId, EntityInfo &dstId) const
{
    int32_t result = BQS_STATUS_INNER_ERROR;
    switch (queryType) {
        case BQS__BQSQUERY_MSG__QS_QUERY_TYPE__BQS_QUERY_TYPE_SRC:
            result = relationInstance.UnBindBySrc(srcId);
            BQS_LOG_RUN_INFO("Bind relation [del], stage [server:process], relation [query type:src, src = %u, "
                "result = %d]", srcId.GetId(), result);
            break;
        case BQS__BQSQUERY_MSG__QS_QUERY_TYPE__BQS_QUERY_TYPE_DST:
            result = relationInstance.UnBindByDst(dstId);
            BQS_LOG_RUN_INFO(
                "Bind relation [del], stage [server:process], relation [query type:dst, dst:%u, result:%d]",
                dstId.GetId(), result);
            break;
        case BQS__BQSQUERY_MSG__QS_QUERY_TYPE__BQS_QUERY_TYPE_SRC_AND_DST:
            result = relationInstance.UnBind(srcId, dstId);
            BQS_LOG_RUN_INFO(
                "Bind relation [del], stage [server:process], relation [query type:src-dst, src:%u, dst:%u, result:%d]",
                srcId.GetId(), dstId.GetId(), result);
            break;
        default:
            BQS_LOG_ERROR("BqsServer unbind error, unsupported query type{0:src, 1:dst, 2:src-dst}:%d", queryType);
            break;
    }
    return result;
}

void BqsServer::ParseUnbindMsg()
{
    BQS_LOG_INFO("Bind relation [del], stage [server:process], type [request], msg [id = %u].", msgId_);
    if (!bqsReqMsg_.Valid() || bqsReqMsg_->query_msgs == nullptr) {
        BQS_LOG_ERROR("ParseUnbindMsg: request lacks query_msgs.");
        return;
    }
    const Bqs__BQSQueryMsgs *const queryMsgs = bqsReqMsg_->query_msgs;
    auto &relationInstance = BindRelation::GetInstance();

    for (size_t i = 0U; i < queryMsgs->n_query_msg_vec; i++) {
        const Bqs__BQSQueryMsg *const queryMsg = queryMsgs->query_msg_vec[i];
        const Bqs__BQSQueryMsg__QsQueryType keyType = queryMsg->key_type;
        const Bqs__BQSBindQueueMsg *const bindQueueInfo = queryMsg->bind_queue_item;
        if (bindQueueInfo == nullptr) {
            continue;
        }
        const uint32_t srcQid = bindQueueInfo->src_queue_id;
        const uint32_t dstQid = bindQueueInfo->dst_queue_id;
        EntityInfo src(srcQid, deviceId_);
        EntityInfo dst(dstQid, deviceId_);

        const int32_t result = UnbindRelation(relationInstance, keyType, src, dst);

        Bqs__BQSBindQueueRsp *const rsp = respMsgsBuilder_.Add();
        rsp->bind_result = result;
    }
    relationInstance.Order();
}

void BqsServer::SerializeGetBindRspBySrc(const uint32_t srcId)
{
    BQS_LOG_INFO("BqsServer serialize get bind response by src begin, srcId:%u", srcId);
    const EntityInfo src(srcId, deviceId_);
    auto &relationInstance = BindRelation::GetInstance();

    auto &srcToDstRelation = relationInstance.GetSrcToDstRelation();
    const auto iter = srcToDstRelation.find(src);
    const auto &abnormalSrcToDstRelation = relationInstance.GetAbnormalSrcToDstRelation();
    const auto abnormalIter = abnormalSrcToDstRelation.find(src);
    if (iter == srcToDstRelation.end() && abnormalIter == abnormalSrcToDstRelation.end()) {
        BQS_LOG_WARN("BqsServer get relation according to src:%u failed, record does not exist", src.GetId());
        return;
    }

    if (iter != srcToDstRelation.end()) {
        FillGetBindRspBySrc(srcId, iter->second, false, bindQueueMsgsBuilder_);
    }
    if (abnormalIter != abnormalSrcToDstRelation.end()) {
        FillGetBindRspBySrc(srcId, abnormalIter->second, true, bindQueueMsgsBuilder_);
    }
}

void BqsServer::FillGetBindRspBySrc(const uint32_t srcId, const std::unordered_set<EntityInfo, EntityInfoHash> &dstSet,
    bool isAbnormal, BindQueueMsgsBuilder &bqsBindQueueMsgBuff) const
{
    BQS_LOG_INFO("Bind relation [get], stage [server:process], relation [size:%zu].", dstSet.size());
    int32_t i = 0;
    for (auto setIter = dstSet.begin(); setIter != dstSet.end(); ++setIter) {
        Bqs__BQSBindQueueMsg *const item = bqsBindQueueMsgBuff.Add();
        item->src_queue_id = srcId;
        const EntityInfo dstQ = *setIter;
        item->dst_queue_id = dstQ.GetId();
        ++i;
        BQS_LOG_INFO(
            "Bind relation [get], stage [server:process], relation [abnormal:%d, index:%d, src:%u, dst:%u]",
            static_cast<int32_t>(isAbnormal), i, srcId, dstQ.GetId());
    }
}

void BqsServer::SerializeGetBindRspByDst(const uint32_t dstId)
{
    BQS_LOG_INFO("BqsServer serialize get bind response by dst begin, dstId:%u", dstId);
    auto &relationInstance = BindRelation::GetInstance();
    const EntityInfo dst(dstId, deviceId_);

    auto &dstToSrcRelation = relationInstance.GetDstToSrcRelation();
    const auto iter = dstToSrcRelation.find(dst);
    const auto &abnormalDstToSrcRelation = relationInstance.GetAbnormalDstToSrcRelation();
    const auto abnormalIter = abnormalDstToSrcRelation.find(dst);
    if ((iter == dstToSrcRelation.end()) && (abnormalIter == abnormalDstToSrcRelation.end())) {
        BQS_LOG_WARN("BqsServer get relation according to dst:%u failed, record does not exist", dstId);
        return;
    }

    if (iter != dstToSrcRelation.end()) {
        FillGetBindRspByDst(iter->second, dstId, false, bindQueueMsgsBuilder_);
    }
    if (abnormalIter != abnormalDstToSrcRelation.end()) {
        FillGetBindRspByDst(abnormalIter->second, dstId, true, bindQueueMsgsBuilder_);
    }
}

void BqsServer::FillGetBindRspByDst(const std::unordered_set<EntityInfo, EntityInfoHash> &srcSet, const uint32_t dstId,
    bool isAbnormal, BindQueueMsgsBuilder &bqsBindQueueMsgBuff) const
{
    BQS_LOG_INFO("Bind relation [get], stage [server:process], relation [size:%zu].", srcSet.size());
    int32_t i = 0;
    for (auto setIter = srcSet.begin(); setIter != srcSet.end(); ++setIter) {
        Bqs__BQSBindQueueMsg *const item = bqsBindQueueMsgBuff.Add();
        item->src_queue_id = setIter->GetId();
        item->dst_queue_id = dstId;
        ++i;
        BQS_LOG_INFO("Bind relation [get], stage [server:process], relation [abnormal:%d, index:%d, src:%u, dst:%u]",
            static_cast<int32_t>(isAbnormal), i, setIter->GetId(), dstId);
    }
}

void BqsServer::SerializeGetBindRsp(
    const Bqs__BQSQueryMsg__QsQueryType queryType, const uint32_t srcId, const uint32_t dstId)
{
    switch (queryType) {
        case BQS__BQSQUERY_MSG__QS_QUERY_TYPE__BQS_QUERY_TYPE_SRC:
            SerializeGetBindRspBySrc(srcId);
            break;
        case BQS__BQSQUERY_MSG__QS_QUERY_TYPE__BQS_QUERY_TYPE_DST:
            SerializeGetBindRspByDst(dstId);
            break;
        default:
            BQS_LOG_ERROR("BqsServer get bind error, unsupported query type{0:src, 1:dst, 2:src-dst}:%d", queryType);
            break;
    }
}

void BqsServer::ParseGetBindMsg()
{
    BQS_LOG_INFO("Bind relation [get], stage [server:process], type [request], msg [id:%u].", msgId_);
    if (!bqsReqMsg_.Valid() || bqsReqMsg_->query_msg == nullptr) {
        BQS_LOG_ERROR("ParseGetBindMsg: request lacks query_msg.");
        return;
    }
    const Bqs__BQSQueryMsg *const queryMsg = bqsReqMsg_->query_msg;
    const Bqs__BQSQueryMsg__QsQueryType keyType = queryMsg->key_type;
    const Bqs__BQSBindQueueMsg *const bindQueueInfo = queryMsg->bind_queue_item;
    if (bindQueueInfo == nullptr) {
        return;
    }
    const uint32_t src = bindQueueInfo->src_queue_id;
    const uint32_t dst = bindQueueInfo->dst_queue_id;

    SerializeGetBindRsp(keyType, src, dst);
}

void BqsServer::ParseGetPagedBindMsg()
{
    BQS_LOG_INFO("Bind relation [get_all], stage [server:process], type [request], msg [id:%u].", msgId_);
    if (!bqsReqMsg_.Valid() || bqsReqMsg_->paged_msg == nullptr) {
        BQS_LOG_ERROR("ParseGetPagedBindMsg: request lacks paged_msg.");
        return;
    }
    const Bqs__BQSPagedMsg *const pagedMsg = bqsReqMsg_->paged_msg;
    auto &relationInstance = BindRelation::GetInstance();

    static std::vector<std::tuple<uint32_t, uint32_t>> relations;
    static uint32_t offsetSave = 0U;
    static uint32_t total = 0U;
    const uint32_t msgOffset = pagedMsg->offset;
    if ((msgOffset == 0U) || (msgOffset < offsetSave) || relations.empty()) {
        auto &srcToDstRelation = relationInstance.GetSrcToDstRelation();
        RelationsCopy(relations, total, srcToDstRelation);
        AppendRelations(relations, relationInstance.GetAbnormalSrcToDstRelation());
        offsetSave = msgOffset;
        total = static_cast<uint32_t>(relations.size());
    }

    pagedRespStorage_.total = total;
    hasPagedResp_ = true;
    const uint32_t offset = (msgOffset > total) ? total : msgOffset;
    const uint32_t limit = pagedMsg->limit;

    uint32_t i = 0U;
    auto iter = relations.begin();
    BQS_LOG_INFO("Bind relation [get_paged], stage [server:process], relation [offset:%u, limit:%u, size:%u]",
        msgOffset, limit, total);
    std::advance(iter, offset);
    while ((iter != relations.end()) && (i < limit)) {
        const uint32_t srcId = std::get<0>(*iter);
        const uint32_t dstId = std::get<1>(*iter);
        Bqs__BQSBindQueueMsg *const item = bindQueueMsgsBuilder_.Add();
        item->src_queue_id = srcId;
        item->dst_queue_id = dstId;
        ++iter;
        ++i;
    }
}

void BqsServer::RelationsCopy(std::vector<std::tuple<uint32_t, uint32_t>> &relations, const uint32_t oldSize,
    const std::unordered_map<EntityInfo, std::unordered_set<EntityInfo, EntityInfoHash>, EntityInfoHash> &srcMap) const
{
    relations.clear();
    if (oldSize != 0U) {
        relations.reserve(static_cast<std::vector<std::tuple<uint32_t, uint32_t>>::size_type>(oldSize));
    }
    for (const auto &iter : srcMap) {
        (void) std::transform(iter.second.begin(), iter.second.end(), std::back_inserter(relations),
                              [&](const EntityInfo entityInfo) {
                                  return std::make_pair(iter.first.GetId(), entityInfo.GetId());
                              });
    }
}

void BqsServer::AppendRelations(std::vector<std::tuple<uint32_t, uint32_t>> &relations,
    const std::unordered_map<EntityInfo, std::unordered_set<EntityInfo, EntityInfoHash>, EntityInfoHash> &srcMap) const
{
    for (const auto &iter : srcMap) {
        (void) std::transform(iter.second.begin(), iter.second.end(), std::back_inserter(relations),
                              [&](const EntityInfo entityInfo) {
                                  return std::make_pair(iter.first.GetId(), entityInfo.GetId());
                              });
    }
}

}  // namespace bqs
