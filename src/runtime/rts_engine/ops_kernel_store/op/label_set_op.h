/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_set_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_LABELSET_OP_H
#define RTS_ENGINE_OP_LABELSET_OP_H
#include "op.h"

namespace cce {
namespace runtime {
class LabelSetOp : public Op {
public:
    LabelSetOp(const ge::Node &node, ge::RunContext &runContext);

    ~LabelSetOp() override = default;

    LabelSetOp &operator=(const LabelSetOp &op) = delete;

    LabelSetOp(const LabelSetOp &op) = delete;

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
    uint32_t labelIndex_;
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_LABELSET_OP_H
