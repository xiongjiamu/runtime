/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_switchN_op.h
 *
 * Create: 2020-02-01
 */
#ifndef _RTS_ENGINE_OP_STREAM_SWITCHN_OP_H_
#define _RTS_ENGINE_OP_STREAM_SWITCHN_OP_H_
#include "base.h"
#include "op.h"

namespace cce {
namespace runtime {
class StreamSwitchNOp : public Op {
public:
    StreamSwitchNOp(const ge::Node& node, ge::RunContext& runContext);

    ~StreamSwitchNOp() override = default;

    StreamSwitchNOp &operator=(const StreamSwitchNOp& op) = delete;

    StreamSwitchNOp(const StreamSwitchNOp& op) = delete;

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
private:
    uint32_t element_size_;
    uint32_t size_;
    std::vector<int32_t> target_value_;
    std::vector<int64_t> target_value64_;
    rtSwitchDataType_t data_type_;
    vector<uint32_t> activeStreamList_;
};
}
}
#endif
