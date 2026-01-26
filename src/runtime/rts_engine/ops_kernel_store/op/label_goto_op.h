/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_goto_op.h
 * Create: 2020-01-01
 */

#ifndef _RTS_ENGINE_OP_LABELGOTO_OP_H_
#define _RTS_ENGINE_OP_LABELGOTO_OP_H_

#include "feature/inc/base.hpp"
#include "op.h"

namespace cce {
namespace runtime {
class LabelGotoOp : public Op {
public:
    LabelGotoOp(const ge::Node &node, ge::RunContext &runContext);

    ~LabelGotoOp() override = default;

    LabelGotoOp &operator=(const LabelGotoOp &op) = delete;

    LabelGotoOp(const LabelGotoOp &op) = delete;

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

#endif  // _RTS_ENGINE_OP_LABELGOTO_OP_H_
