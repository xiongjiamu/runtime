/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: end_graph_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_ENDGRAPH_OP_H
#define RTS_ENGINE_OP_ENDGRAPH_OP_H

#include "op.h"

namespace cce {
namespace runtime {
class EndGraphOp : public Op {
public:
    EndGraphOp(const ge::Node &node, ge::RunContext &runContext);

    ~EndGraphOp() override = default;

    EndGraphOp &operator=(const EndGraphOp &op) = delete;

    EndGraphOp(const EndGraphOp &op) = delete;

    /**
     *  @brief init param.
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
    bool need_gen_endgraph_task_ = true;
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_ENDGRAPH_OP_H
