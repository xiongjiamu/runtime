/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ezcom_client.h"

#include <memory>
#include <mutex>
#include <securec.h>
#include "easy_comm.h"

#include "bqs_log.h"
#include "bqs_msg.h"
#include "bqs_util.h"

namespace {
std::mutex g_ezClientMut;
}
namespace bqs {
int32_t EzcomClient::clientFd_(0);
std::atomic<bool> EzcomClient::initFlag_(false);

EzcomClient *EzcomClient::GetInstance(const int32_t fd)
{
    const std::lock_guard<std::mutex> lk(g_ezClientMut);
    if (!initFlag_) {
        clientFd_ = fd;
        initFlag_ = true;
    }
    static EzcomClient instance;
    return &instance;
}

BqsStatus EzcomClient::SerializeBindMsg(const std::vector<BQSBindQueueItem> &bindQueueVec,
                                        Bqs__BQSMsg &bqsClientMsg,
                                        BindQueueMsgsBuilder &builder) const
{
    BQS_LOG_INFO("Bind relation [add], stage [client], type [request], relation [size:%zu]", bindQueueVec.size());
    if (bindQueueVec.empty()) {
        BQS_LOG_WARN("The number of bind relation to be added should be greater than zero.");
        return BQS_STATUS_PARAM_INVALID;
    }

    bqs__bqsmsg__init(&bqsClientMsg);
    bqsClientMsg.msg_type = BQS__BQSMSG__MSG_TYPE__BIND;
    bqsClientMsg.bind_queue_msgs = builder.Get();

    for (size_t i = 0U; i < bindQueueVec.size(); i++) {
        Bqs__BQSBindQueueMsg *item = builder.Add();
        item->src_queue_id = bindQueueVec[i].srcQueueId_;
        item->dst_queue_id = bindQueueVec[i].dstQueueId_;
        BQS_LOG_INFO("Bind relation [add], stage [client], type [request], relation [src:%u, dst:%u]",
            bindQueueVec[i].srcQueueId_, bindQueueVec[i].dstQueueId_);
    }
    return BQS_STATUS_OK;
}

BqsStatus EzcomClient::SendBqsMsg(const Bqs__BQSMsg &bqsReqMsg, BQSMsgHandle &bqsRespMsg) const
{
    const uint32_t bqsMsgLen = static_cast<uint32_t>(bqs__bqsmsg__get_packed_size(&bqsReqMsg));
    uint32_t reqLength = 0U;
    bool isOverflow = false;
    BqsCheckAssign32UAdd(bqsMsgLen, BQS_MSG_HEAD_SIZE, reqLength, isOverflow);
    if (isOverflow) {
        return BQS_STATUS_INNER_ERROR;
    }

    std::unique_ptr<char_t[]> reqData(new (std::nothrow) char_t[reqLength], std::default_delete<char_t[]>());
    if (reqData == nullptr) {
        BQS_LOG_ERROR("Malloc memory error, reqData is nullptr");
        return BQS_STATUS_INNER_ERROR;
    }
    const auto ret = memset_s(reqData.get(), static_cast<size_t>(reqLength), 0, static_cast<size_t>(reqLength));
    if (ret != EOK) {
        BQS_LOG_ERROR("memset_s fail, ret is %d.", ret);
        return BQS_STATUS_INNER_ERROR;
    }
    // Add msg length to check
    *(PtrToPtr<char_t, uint32_t>(reqData.get())) = bqsMsgLen + BQS_MSG_HEAD_SIZE;

    const size_t packed = bqs__bqsmsg__pack(&bqsReqMsg,
        PtrToPtr<char_t, uint8_t>(reqData.get() + BQS_MSG_HEAD_SIZE));
    if (packed != bqsMsgLen) {
        BQS_LOG_ERROR("pack bqsReqMsg fail, expected=%u, actual=%zu.", bqsMsgLen, packed);
        return BQS_STATUS_INNER_ERROR;
    }

    EzcomRequest req = {.id = 0U, .data = PtrToPtr<char_t, uint8_t>(reqData.get()), .size = reqLength};
    struct EzcomResponse resp = { 0U };
    BQS_LOG_INFO("EzcomRPCSync begin, fd:%d, msg size:%u", clientFd_, reqLength);
    int32_t err = EzcomRPCSync(clientFd_, &req, &resp);
    if (err == -EAGAIN) {
        err = EzcomRPCSync(clientFd_, &req, &resp);
        BQS_LOG_INFO("Need to retry ezcom send, fd=%d", clientFd_);
    }

    const ScopeGuard respDataGuard([&resp]() {
        if (resp.data != nullptr) {
            delete[] resp.data;
            resp.data = nullptr;
        }
    });

    if ((err < 0) || (resp.data == nullptr)) {
        BQS_LOG_ERROR("EasyRPCSync failed: %d", err);
        return BQS_STATUS_EASY_COMM_ERROR;
    }

    if (resp.size < BQS_MSG_HEAD_SIZE) {
        BQS_LOG_ERROR("EasyRPCSync response size:%u error, should be not less than head size:%u.", resp.size,
            BQS_MSG_HEAD_SIZE);
        return BQS_STATUS_EASY_COMM_ERROR;
    }

    BQS_LOG_INFO("EzcomRPCSync end, response id:%u, response length:%u", resp.id, resp.size);

    const uint32_t currMsgSize = *(PtrToPtr<uint8_t, uint32_t>(resp.data));
    if (currMsgSize != resp.size) {
        BQS_LOG_ERROR("message error, head msg content:%u, response size:%u", currMsgSize, resp.size);
        return BQS_STATUS_EASY_COMM_ERROR;
    }

    const uint8_t * const respPayload = resp.data + BQS_MSG_HEAD_SIZE;
    const uint32_t parseLength = currMsgSize - BQS_MSG_HEAD_SIZE;
    Bqs__BQSMsg *unpacked = bqs__bqsmsg__unpack(nullptr, static_cast<size_t>(parseLength), respPayload);
    if (unpacked == nullptr) {
        BQS_LOG_ERROR("unpack bqsRespMsg fail.");
        return BQS_STATUS_INNER_ERROR;
    }
    bqsRespMsg.Assign(unpacked);
    return BQS_STATUS_OK;
}

uint32_t EzcomClient::ParseBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                                       std::vector<BQSBindQueueResult> &bindResultVec) const
{
    uint32_t bindNum = 0U;
    const Bqs__BQSBindQueueRsps * const rsps = bqsRespMsg.resp_msgs;
    if (rsps == nullptr) {
        BQS_LOG_INFO("Bind relation [add/del], stage [client], type [response], no resp_msgs present.");
        return 0U;
    }

    BQS_LOG_INFO("Bind relation [add/del], stage [client], type [response], relation [size:%zu]",
        rsps->n_bind_result_vec);
    for (size_t i = 0U; i < rsps->n_bind_result_vec; i++) {
        const Bqs__BQSBindQueueRsp * const rsp = rsps->bind_result_vec[i];
        const BQSBindQueueResult bindResult = {rsp->bind_result};
        bindResultVec.push_back(bindResult);

        const int32_t result = rsp->bind_result;
        BQS_LOG_INFO("Bind relation [add/del], stage [client], type [response], relation [index:%zu, result:%d].", i,
            result);
        if (result == BQS_STATUS_OK) {
            bindNum++;
        }
    }
    return bindNum;
}

BqsStatus EzcomClient::SerializeUnbindMsg(const std::vector<BQSQueryPara> &bqsQueryParaVec,
                                          Bqs__BQSMsg &bqsClientMsg,
                                          QueryMsgsBuilder &builder) const
{
    BQS_LOG_INFO("Bind relation [del], stage [client], type [request], relation [size:%zu]", bqsQueryParaVec.size());
    if (bqsQueryParaVec.size() == 0U) {
        BQS_LOG_WARN("The number of bind relation to be deleted should be greater than zero.");
        return BQS_STATUS_PARAM_INVALID;
    }

    bqs__bqsmsg__init(&bqsClientMsg);
    bqsClientMsg.msg_type = BQS__BQSMSG__MSG_TYPE__UNBIND;
    bqsClientMsg.query_msgs = builder.Get();

    for (size_t i = 0U; i < bqsQueryParaVec.size(); i++) {
        Bqs__BQSQueryMsg *q = builder.Add();
        q->key_type = static_cast<Bqs__BQSQueryMsg__QsQueryType>(bqsQueryParaVec[i].keyType_);
        q->bind_queue_item->src_queue_id = bqsQueryParaVec[i].bqsBindQueueItem_.srcQueueId_;
        q->bind_queue_item->dst_queue_id = bqsQueryParaVec[i].bqsBindQueueItem_.dstQueueId_;

        BQS_LOG_INFO("Bind relation [del], stage [client], type [request], relation [type{0:src, 1:dst, 2:src-dst}:%d, "
            "src:%u, dst:%u]",
            bqsQueryParaVec[i].keyType_, bqsQueryParaVec[i].bqsBindQueueItem_.srcQueueId_,
            bqsQueryParaVec[i].bqsBindQueueItem_.dstQueueId_);
    }
    return BQS_STATUS_OK;
}

BqsStatus EzcomClient::SerializeGetBindMsg(const BQSQueryPara &queryPara,
                                           Bqs__BQSMsg &bqsClientMsg,
                                           Bqs__BQSQueryMsg &queryStorage,
                                           Bqs__BQSBindQueueMsg &bindQueueStorage) const
{
    BQS_LOG_INFO("Bind relation [get], stage [client], type [request]");
    bqs__bqsmsg__init(&bqsClientMsg);
    bqs__bqsquery_msg__init(&queryStorage);
    bqs__bqsbind_queue_msg__init(&bindQueueStorage);

    bqsClientMsg.msg_type = BQS__BQSMSG__MSG_TYPE__GET_BIND;
    bqsClientMsg.query_msg = &queryStorage;

    queryStorage.key_type = static_cast<Bqs__BQSQueryMsg__QsQueryType>(queryPara.keyType_);
    queryStorage.bind_queue_item = &bindQueueStorage;
    bindQueueStorage.src_queue_id = queryPara.bqsBindQueueItem_.srcQueueId_;
    bindQueueStorage.dst_queue_id = queryPara.bqsBindQueueItem_.dstQueueId_;

    BQS_LOG_INFO("Bind relation [get], stage [client], type [request], relation [type{0:src, 1:dst, 2:src-dst}:%d, "
        "src:%u, dst:%u]",
        queryPara.keyType_, queryPara.bqsBindQueueItem_.srcQueueId_, queryPara.bqsBindQueueItem_.dstQueueId_);
    return BQS_STATUS_OK;
}

uint32_t EzcomClient::ParseGetBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                                          std::vector<BQSBindQueueItem> &bindQueueVec) const
{
    const Bqs__BQSBindQueueMsgs * const msgs = bqsRespMsg.bind_queue_msgs;
    if (msgs == nullptr) {
        return 0U;
    }
    const uint32_t bindNum = static_cast<uint32_t>(msgs->n_bind_queue_vec);
    BQS_LOG_INFO("Bind relation [get], stage [client], type [response], relation [size:%u]", bindNum);
    for (uint32_t i = 0U; i < bindNum; i++) {
        const Bqs__BQSBindQueueMsg * const m = msgs->bind_queue_vec[i];
        const BQSBindQueueItem bindItem = { m->src_queue_id, m->dst_queue_id };
        bindQueueVec.push_back(bindItem);
        BQS_LOG_INFO(
            "Bind relation [get], stage [client], type [response], relation [index:%u, src:%u, dst:%u]", i,
            bindItem.srcQueueId_, bindItem.dstQueueId_);
    }
    return bindNum;
}

BqsStatus EzcomClient::SerializeGetPagedBindMsg(const uint32_t offset, const uint32_t limit,
                                                Bqs__BQSMsg &bqsClientMsg,
                                                Bqs__BQSPagedMsg &pagedStorage) const
{
    BQS_LOG_INFO("Bind relation [get_paged], stage [client], type [request]");
    bqs__bqsmsg__init(&bqsClientMsg);
    bqs__bqspaged_msg__init(&pagedStorage);
    bqsClientMsg.msg_type = BQS__BQSMSG__MSG_TYPE__GET_ALL_BIND;
    bqsClientMsg.paged_msg = &pagedStorage;
    pagedStorage.offset = offset;
    pagedStorage.limit = limit;
    return BQS_STATUS_OK;
}

uint32_t EzcomClient::ParseGetPagedBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                                               std::vector<BQSBindQueueItem> &bindQueueVec,
                                               uint32_t &total) const
{
    const Bqs__BQSBindQueueMsgs * const msgs = bqsRespMsg.bind_queue_msgs;
    const Bqs__BQSPagedMsg * const pagedMsg = bqsRespMsg.paged_msg;
    if (pagedMsg != nullptr) {
        total = pagedMsg->total;
    } else {
        total = 0U;
    }
    if (msgs == nullptr) {
        return 0U;
    }
    const uint32_t bindNum = static_cast<uint32_t>(msgs->n_bind_queue_vec);
    BQS_LOG_INFO("Bind relation [get_paged], stage [client], type [response], relation [size:%u]", bindNum);
    for (uint32_t i = 0U; i < bindNum; i++) {
        const Bqs__BQSBindQueueMsg * const m = msgs->bind_queue_vec[i];
        const BQSBindQueueItem bindItem = { m->src_queue_id, m->dst_queue_id };
        bindQueueVec.push_back(bindItem);
        BQS_LOG_INFO(
            "Bind relation [get_paged], stage [client], type [response], relation [index:%u, src:%u, dst:%u]", i,
            bindItem.srcQueueId_, bindItem.dstQueueId_);
    }
    return bindNum;
}
}  // namespace bqs
