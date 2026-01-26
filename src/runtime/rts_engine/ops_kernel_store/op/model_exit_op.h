/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: end_graph_op.h
 * Create: 2020-01-01
 */

#ifndef _RTS_ENGINE_OP_MODELEXIT_OP_H_
#define _RTS_ENGINE_OP_MODELEXIT_OP_H_

#include "op.h"

namespace cce {
namespace runtime {
class ModelExitOp : public Op {
public:
    ModelExitOp(const ge::Node &node, ge::RunContext &runContext);

    ~ModelExitOp() override = default;

    ModelExitOp &operator=(const ModelExitOp &op) = delete;

    ModelExitOp(const ModelExitOp &op) = delete;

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
};
}  // namespace runtime
}  // namespace cce

#endif  // _RTS_ENGINE_OP_MODELEXIT_OP_H_
