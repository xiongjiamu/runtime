/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_switch_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_STREAM_SWITCH_OP_H
#define RTS_ENGINE_OP_STREAM_SWITCH_OP_H
#include "base.h"
#include "op.h"

namespace cce {
namespace runtime {
class StreamSwitchOp : public Op {
public:
    StreamSwitchOp(const ge::Node &node, ge::RunContext &runContext);

    ~StreamSwitchOp() override = default;

    StreamSwitchOp &operator=(const StreamSwitchOp &op) = delete;

    StreamSwitchOp(const StreamSwitchOp &op) = delete;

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

    ge::Status GenerateCtxDef(const ge::Node &node) override;

private:
    // switch condition
    rtCondition_t cond_;
    // true branch stream
    uint32_t trueStreamIndex_;
    // switch condition date type
    rtSwitchDataType_t data_type_;
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_STREAM_SWITCH_OP_H