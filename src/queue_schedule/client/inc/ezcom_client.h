/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef QUEUE_SCHEDULE_EZCOM_CLIENT_H
#define QUEUE_SCHEDULE_EZCOM_CLIENT_H

#include <vector>
#include <atomic>

#include "proto/easycom_message.pb-c.h"
#include "qs_client.h"
#include "bqs_status.h"
#include "bqs_pbc_helper.h"

namespace bqs {
class EzcomClient {
public:
    static EzcomClient *GetInstance(const int32_t fd);

    EzcomClient(const EzcomClient &) = delete;
    EzcomClient(EzcomClient &&) = delete;
    EzcomClient &operator=(const EzcomClient &) = delete;
    EzcomClient &operator=(EzcomClient &&) = delete;

    /**
     * Send a BQS request message to the server and receive a response.
     * `bqsReqMsg` must be a fully-populated protobuf-c message; `bqsRespMsg`
     * is an output-only handle that takes ownership of the freshly unpacked
     * response on success.
     * @return BQS_STATUS_OK on success, other status codes on failure.
     */
    BqsStatus SendBqsMsg(const Bqs__BQSMsg &bqsReqMsg, BQSMsgHandle &bqsRespMsg) const;

    /**
     * Assemble a BIND BQS request. `builder` backs the sub-message storage
     * for the repeated bind_queue_vec entries.
     */
    BqsStatus SerializeBindMsg(const std::vector<BQSBindQueueItem> &bindQueueVec,
                               Bqs__BQSMsg &bqsClientMsg,
                               BindQueueMsgsBuilder &builder) const;

    uint32_t ParseBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                              std::vector<BQSBindQueueResult> &bindResultVec) const;

    BqsStatus SerializeUnbindMsg(const std::vector<BQSQueryPara> &bqsQueryParaVec,
                                 Bqs__BQSMsg &bqsClientMsg,
                                 QueryMsgsBuilder &builder) const;

    BqsStatus SerializeGetBindMsg(const BQSQueryPara &queryPara,
                                  Bqs__BQSMsg &bqsClientMsg,
                                  Bqs__BQSQueryMsg &queryStorage,
                                  Bqs__BQSBindQueueMsg &bindQueueStorage) const;

    uint32_t ParseGetBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                                 std::vector<BQSBindQueueItem> &bindQueueVec) const;

    BqsStatus SerializeGetPagedBindMsg(const uint32_t offset, const uint32_t limit,
                                       Bqs__BQSMsg &bqsClientMsg,
                                       Bqs__BQSPagedMsg &pagedStorage) const;

    uint32_t ParseGetPagedBindRespMsg(const Bqs__BQSMsg &bqsRespMsg,
                                      std::vector<BQSBindQueueItem> &bindQueueVec,
                                      uint32_t &total) const;

private:
    EzcomClient() = default;
    ~EzcomClient() = default;

    static int32_t clientFd_;
    static std::atomic<bool> initFlag_;
};
}  // namespace bqs
#endif  // QUEUE_SCHEDULE_EZCOM_CLIENT_H
