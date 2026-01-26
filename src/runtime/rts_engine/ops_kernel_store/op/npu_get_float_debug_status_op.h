/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 * Description: npu_get_float_debug_status_op.h
 * Create: 2023-09-12
 */

#ifndef _RTS_ENGINE_OP_NPU_GET_FLOAT_DEBUG_STATUS_OP_H_
#define _RTS_ENGINE_OP_NPU_GET_FLOAT_DEBUG_STATUS_OP_H_

#include "op.h"

namespace cce {
namespace runtime {
class NpuGetFloatDebugStatusOp : public Op {
public:
    NpuGetFloatDebugStatusOp(const ge::Node &node, ge::RunContext &runContext);

    ~NpuGetFloatDebugStatusOp() override = default;

    NpuGetFloatDebugStatusOp &operator=(const NpuGetFloatDebugStatusOp &op) = delete;

    NpuGetFloatDebugStatusOp(const NpuGetFloatDebugStatusOp &op) = delete;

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