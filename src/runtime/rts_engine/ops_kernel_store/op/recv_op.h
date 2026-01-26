/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: recv_op.h
 * Create: 2020-01-01
 */
#ifndef _RTS_ENGINE_OP_RECV_OP_H_
#define _RTS_ENGINE_OP_RECV_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class RecvOp : public Op {
public:
    RecvOp(const ge::Node &node, ge::RunContext &runContext);

    ~RecvOp() override = default;

    RecvOp &operator=(const RecvOp &op) = delete;

    RecvOp(const RecvOp &op) = delete;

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
    // logic event id
    uint32_t eventId_;
};

class RecvOpMem : public Op {
public:
    RecvOpMem(const ge::Node &node, ge::RunContext &runContext);

    ~RecvOpMem() override = default;

    RecvOpMem &operator=(const RecvOpMem &op) = delete;

    RecvOpMem(const RecvOpMem &op) = delete;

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
    // logic event id
    int32_t eventId_;
};
}  // namespace runtime
}  // namespace cce

#endif  // _RTS_ENGINE_OP_RECV_OP_H_