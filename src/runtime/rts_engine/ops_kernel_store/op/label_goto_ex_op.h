/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_goto_ex_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_LABEL_GOTO_EX_OP_H
#define RTS_ENGINE_OP_LABEL_GOTO_EX_OP_H

#include "feature/inc/base.hpp"
#include "op.h"

namespace cce {
namespace runtime {
class LabelGotoExOp : public Op {
public:
    LabelGotoExOp(const ge::Node &node, ge::RunContext &runContext);

    ~LabelGotoExOp() override = default;

    LabelGotoExOp &operator=(const LabelGotoExOp &op) = delete;

    LabelGotoExOp(const LabelGotoExOp &op) = delete;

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
    uint32_t label_index_;
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_LABEL_GOTO_EX_OP_H
