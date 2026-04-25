/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef QUEUE_SCHEDULE_BQS_PBC_HELPER_H
#define QUEUE_SCHEDULE_BQS_PBC_HELPER_H

// Minimal RAII utilities to manage protobuf-c message trees used by
// queue_schedule client and server. protobuf-c requires the caller to
// manage memory for repeated sub-messages and for unpacked top-level
// messages; these helpers make that manageable from C++ code.

#include <memory>
#include <utility>
#include <vector>
#include "proto/easycom_message.pb-c.h"

namespace bqs {

// Auto-free wrapper for a Bqs__BQSMsg returned by bqs__bqsmsg__unpack().
class BQSMsgHandle {
public:
    BQSMsgHandle() noexcept = default;
    ~BQSMsgHandle() { Reset(); }
    BQSMsgHandle(const BQSMsgHandle &) = delete;
    BQSMsgHandle &operator=(const BQSMsgHandle &) = delete;
    BQSMsgHandle(BQSMsgHandle &&other) noexcept : msg_(other.msg_) { other.msg_ = nullptr; }
    BQSMsgHandle &operator=(BQSMsgHandle &&other) noexcept
    {
        if (this != &other) {
            Reset();
            msg_ = other.msg_;
            other.msg_ = nullptr;
        }
        return *this;
    }

    void Assign(Bqs__BQSMsg *m) noexcept
    {
        Reset();
        msg_ = m;
    }

    Bqs__BQSMsg *Get() const noexcept { return msg_; }
    Bqs__BQSMsg *operator->() const noexcept { return msg_; }
    bool Valid() const noexcept { return msg_ != nullptr; }

    void Reset() noexcept
    {
        if (msg_ != nullptr) {
            bqs__bqsmsg__free_unpacked(msg_, nullptr);
            msg_ = nullptr;
        }
    }

private:
    Bqs__BQSMsg *msg_ = nullptr;
};

// Storage to back a Bqs__BQSBindQueueMsgs.bind_queue_vec array.
class BindQueueMsgsBuilder {
public:
    BindQueueMsgsBuilder() { bqs__bqsbind_queue_msgs__init(&msg_); }
    Bqs__BQSBindQueueMsgs *Get() noexcept { return &msg_; }

    void Reset()
    {
        pool_.clear();
        ptrs_.clear();
        bqs__bqsbind_queue_msgs__init(&msg_);
    }

    Bqs__BQSBindQueueMsg *Add()
    {
        auto item = std::make_unique<Bqs__BQSBindQueueMsg>();
        bqs__bqsbind_queue_msg__init(item.get());
        Bqs__BQSBindQueueMsg *raw = item.get();
        pool_.emplace_back(std::move(item));
        ptrs_.push_back(raw);
        msg_.n_bind_queue_vec = ptrs_.size();
        msg_.bind_queue_vec = ptrs_.data();
        return raw;
    }

private:
    Bqs__BQSBindQueueMsgs msg_;
    std::vector<std::unique_ptr<Bqs__BQSBindQueueMsg>> pool_;
    std::vector<Bqs__BQSBindQueueMsg *> ptrs_;
};

class BindQueueRspsBuilder {
public:
    BindQueueRspsBuilder() { bqs__bqsbind_queue_rsps__init(&msg_); }
    Bqs__BQSBindQueueRsps *Get() noexcept { return &msg_; }

    void Reset()
    {
        pool_.clear();
        ptrs_.clear();
        bqs__bqsbind_queue_rsps__init(&msg_);
    }

    Bqs__BQSBindQueueRsp *Add()
    {
        auto item = std::make_unique<Bqs__BQSBindQueueRsp>();
        bqs__bqsbind_queue_rsp__init(item.get());
        Bqs__BQSBindQueueRsp *raw = item.get();
        pool_.emplace_back(std::move(item));
        ptrs_.push_back(raw);
        msg_.n_bind_result_vec = ptrs_.size();
        msg_.bind_result_vec = ptrs_.data();
        return raw;
    }

private:
    Bqs__BQSBindQueueRsps msg_;
    std::vector<std::unique_ptr<Bqs__BQSBindQueueRsp>> pool_;
    std::vector<Bqs__BQSBindQueueRsp *> ptrs_;
};

class QueryMsgsBuilder {
public:
    QueryMsgsBuilder() { bqs__bqsquery_msgs__init(&msg_); }
    Bqs__BQSQueryMsgs *Get() noexcept { return &msg_; }

    // Adds a BQSQueryMsg with its nested bind_queue_item sub-message already
    // allocated and wired.
    Bqs__BQSQueryMsg *Add()
    {
        auto item = std::make_unique<Bqs__BQSQueryMsg>();
        bqs__bqsquery_msg__init(item.get());
        auto bindItem = std::make_unique<Bqs__BQSBindQueueMsg>();
        bqs__bqsbind_queue_msg__init(bindItem.get());
        item->bind_queue_item = bindItem.get();
        Bqs__BQSQueryMsg *raw = item.get();
        itemPool_.emplace_back(std::move(item));
        bindItemPool_.emplace_back(std::move(bindItem));
        ptrs_.push_back(raw);
        msg_.n_query_msg_vec = ptrs_.size();
        msg_.query_msg_vec = ptrs_.data();
        return raw;
    }

private:
    Bqs__BQSQueryMsgs msg_;
    std::vector<std::unique_ptr<Bqs__BQSQueryMsg>> itemPool_;
    std::vector<std::unique_ptr<Bqs__BQSBindQueueMsg>> bindItemPool_;
    std::vector<Bqs__BQSQueryMsg *> ptrs_;
};

}  // namespace bqs

#endif  // QUEUE_SCHEDULE_BQS_PBC_HELPER_H
