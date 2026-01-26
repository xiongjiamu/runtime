/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: send_notify_op.h
 * Create: 2023-03-01
 */
#ifndef _RTS_ENGINE_OP_SEND_NOTIFY_OP_H_
#define _RTS_ENGINE_OP_SEND_NOTIFY_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class SendNotifyOp : public Op {
public:
    SendNotifyOp(const ge::Node &node, ge::RunContext &runContext);

    ~SendNotifyOp() override = default;

    SendNotifyOp &operator=(const SendNotifyOp &op) = delete;

    SendNotifyOp(const SendNotifyOp &op) = delete;

    /**
     *  @brief init param for generate task
     *  @return SUCCESS init success
     *  @return other init failed
     */
    ge::Status Init() override;

    /**
     *  @brief generate task
     *  @return SUCCESS run success
     *  @return other run failed
     */
    ge::Status Run(vector<TaskDef> &tasks) override;

private:
    // logic notify id
    uint32_t notifyId_;
};
}  // namespace runtime
}  // namespace cce
#endif  // _RTS_ENGINE_OP_SEND_NOTIFY_OP_H_