/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 * Description: npu_clear_float_debug_status_op.h
 * Create: 2023-09-12
 */

#ifndef _RTS_ENGINE_OP_NPU_CLEAR_FLOAT_DEBUG_STATUS_OP_H_
#define _RTS_ENGINE_OP_NPU_CLEAR_FLOAT_DEBUG_STATUS_OP_H_

#include "op.h"

namespace cce {
namespace runtime {
class NpuClearFloatDebugStatusOp : public Op {
public:
    NpuClearFloatDebugStatusOp(const ge::Node &node, ge::RunContext &runContext);

    ~NpuClearFloatDebugStatusOp() override = default;

    NpuClearFloatDebugStatusOp &operator=(const NpuClearFloatDebugStatusOp &op) = delete;

    NpuClearFloatDebugStatusOp(const NpuClearFloatDebugStatusOp &op) = delete;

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