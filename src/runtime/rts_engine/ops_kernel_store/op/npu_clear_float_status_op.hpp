/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022. All rights reserved.
 * Description: npu_clear_float_status_op.hpp
 * Create: 2022-01-01
 */

#ifndef _RTS_ENGINE_OP_NPU_CLEAR_FLOAT_STATUS_OP_H_
#define _RTS_ENGINE_OP_NPU_CLEAR_FLOAT_STATUS_OP_H_

#include "op.h"

namespace cce {
namespace runtime {
class NpuClearFloatStatusOp : public Op {
public:
    NpuClearFloatStatusOp(const ge::Node &node, ge::RunContext &runContext);

    ~NpuClearFloatStatusOp() override = default;

    NpuClearFloatStatusOp &operator=(const NpuClearFloatStatusOp &op) = delete;

    NpuClearFloatStatusOp(const NpuClearFloatStatusOp &op) = delete;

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
    uint32_t check_mode_;
};
}  // namespace runtime
}  // namespace cce

#endif