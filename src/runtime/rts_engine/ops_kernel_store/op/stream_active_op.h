/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_active_op.h
 * Create: 2020-01-01
 */

#ifndef _RTS_ENGINE_OP_STREAM_ACTIVE_OP_H_
#define _RTS_ENGINE_OP_STREAM_ACTIVE_OP_H_
#include "op.h"
#include "runtime/rt_model.h"

namespace cce {
namespace runtime {
class StreamActiveOp : public Op {
public:
    StreamActiveOp(const ge::Node &node, ge::RunContext &runContext);

    ~StreamActiveOp() override = default;

    StreamActiveOp &operator=(const StreamActiveOp &op) = delete;

    StreamActiveOp(const StreamActiveOp &op) = delete;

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

    ge::Status UpdateTaskDef(vector<TaskDef> &tasks) override;
};
}  // namespace runtime
}  // namespace cce

#endif
