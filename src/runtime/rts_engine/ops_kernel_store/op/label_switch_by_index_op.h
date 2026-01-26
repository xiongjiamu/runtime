/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_switch_by_index_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_LABEL_SWITCH_BY_INDEX_OP_H
#define RTS_ENGINE_OP_LABEL_SWITCH_BY_INDEX_OP_H
#include "op.h"

namespace cce {
namespace runtime {
class LabelSwitchByIndexOp : public Op {
public:
    LabelSwitchByIndexOp(const ge::Node &node, ge::RunContext &runContext);

    ~LabelSwitchByIndexOp() override = default;

    LabelSwitchByIndexOp &operator=(const LabelSwitchByIndexOp &op) = delete;

    LabelSwitchByIndexOp(const LabelSwitchByIndexOp &op) = delete;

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

    ge::Status GenerateCtxDef(const ge::Node &node) override;

private:
    uint32_t branch_max_;   // max branch count.
    ge::DataType data_type_;    // datatype for load arsize.
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_LABEL_SWITCH_BY_INDEX_OP_H
