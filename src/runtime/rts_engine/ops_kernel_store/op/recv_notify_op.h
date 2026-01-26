/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: recv_notify_op.h
 * Create: 2023-03-01
 */
#ifndef _RTS_ENGINE_OP_RECV_NOTIFY_OP_H_
#define _RTS_ENGINE_OP_RECV_NOTIFY_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class RecvNotifyOp : public Op {
public:
    RecvNotifyOp(const ge::Node &node, ge::RunContext &runContext);

    ~RecvNotifyOp() override = default;

    RecvNotifyOp &operator=(const RecvNotifyOp &op) = delete;

    RecvNotifyOp(const RecvNotifyOp &op) = delete;

    /**
     *  @brief init param for generate task
     *  @return SUCCESS: init success
     *          other: init failed
     */
    ge::Status Init() override;

    /**
     *  @brief generate task
     *  @return SUCCESS: run success
     *          other: run failed
     */
    ge::Status Run(vector<TaskDef> &tasks) override;

private:
    uint32_t notifyId_;
};
}  // namespace runtime
}  // namespace cce

#endif  // _RTS_ENGINE_OP_RECV_NOTIFY_OP_H_