/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022. All rights reserved.
 * Description: npu_get_float_status_op.hpp
 * Create: 2022-01-01
 */

#ifndef _RTS_ENGINE_OP_NPU_GET_FLOAT_STATUS_OP_H_
#define _RTS_ENGINE_OP_NPU_GET_FLOAT_STATUS_OP_H_

#include "op.h"

namespace cce {
namespace runtime {
class NpuGetFloatStatusOp : public Op {
public:
    NpuGetFloatStatusOp(const ge::Node &node, ge::RunContext &runContext);

    ~NpuGetFloatStatusOp() override = default;

    NpuGetFloatStatusOp &operator=(const NpuGetFloatStatusOp &op) = delete;

    NpuGetFloatStatusOp(const NpuGetFloatStatusOp &op) = delete;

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