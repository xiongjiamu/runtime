/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_switch_op.h
 * Create: 2020-01-01
 */

#ifndef _RTS_ENGINE_OP_LABEL_SWITCH_OP_H_
#define _RTS_ENGINE_OP_LABEL_SWITCH_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class LabelSwitchOp : public Op {
public:
    LabelSwitchOp(const ge::Node &node, ge::RunContext &runContext);

    ~LabelSwitchOp() override = default;

    LabelSwitchOp &operator=(const LabelSwitchOp &op) = delete;

    LabelSwitchOp(const LabelSwitchOp &op) = delete;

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
    uint32_t branch_max_;   // max branch count.
};
}  // namespace runtime
}  // namespace cce

#endif  // _RTS_ENGINE_OP_LABEL_SWITCH_OP_H_