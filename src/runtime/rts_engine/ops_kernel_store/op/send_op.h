/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: send_op.h
 * Create: 2020-01-01
 */
#ifndef _RTS_ENGINE_OP_SEND_OP_H_
#define _RTS_ENGINE_OP_SEND_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class SendOp : public Op {
public:
    SendOp(const ge::Node &node, ge::RunContext &runContext);

    ~SendOp() override = default;

    SendOp &operator=(const SendOp &op) = delete;

    SendOp(const SendOp &op) = delete;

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
    // logic event id
    uint32_t eventId_;
};

class SendOpMem : public Op {
public:
    SendOpMem(const ge::Node &node, ge::RunContext &runContext);

    ~SendOpMem() override = default;

    SendOpMem &operator=(const SendOpMem &op) = delete;

    SendOpMem(const SendOpMem &op) = delete;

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
    // logic event id
    int32_t eventId_;
};
}  // namespace runtime
}  // namespace cce
#endif  // _RTS_ENGINE_OP_SEND_OP_H_