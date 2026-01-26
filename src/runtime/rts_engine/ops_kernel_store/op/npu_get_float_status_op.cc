/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022. All rights reserved.
 * Description: npu_get_float_status_op.cc
 * Create: 2022-01-01
 */

#include "npu_get_float_status_op.hpp"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "op_factory.h"
#include "graph/utils/tensor_utils.h"

using namespace ge;
namespace cce {
namespace runtime {
NpuGetFloatStatusOp::NpuGetFloatStatusOp(const Node &node, RunContext &runContext) : Op(node, runContext),
                                                                                     check_mode_(0)
{
}

Status NpuGetFloatStatusOp::Init()
{
    RT_LOG(RT_LOG_INFO, "NpuGetFloatStatusOp Init start, node:%s.", name_.c_str());
    // NPUGetFloatStatusV2 has 1 output and 0 input
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();
    RT_LOG(RT_LOG_INFO, "input_num:%zu, output_num:%zu.", input_num_, output_num_);

    return Op::Init();
}

Status NpuGetFloatStatusOp::Run(vector<TaskDef> &tasks)
{
    if (v_output_data_addr_.size() != v_output_size_.size() || v_output_data_addr_.size() != 1) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR,
            "Run npu get float status op failed, output data addr num(%zu) output num(%zu) is invalid, node:%s.",
            v_output_data_addr_.size(), v_output_size_.size(), name_.c_str());
        return INTERNAL_ERROR;
    }
    RT_LOG(RT_LOG_INFO, "NPU get float status op run start, node: %s.", name_.c_str());

    domi::TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_NPU_GET_FLOAT_STATUS);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    domi::NpuGetFloatStatusDef *npuGetFloatDef = taskDef.mutable_npu_get_float_status();
    npuGetFloatDef->set_output_addr(reinterpret_cast<uintptr_t>(v_output_data_addr_[0]));
    npuGetFloatDef->set_output_size(v_output_size_[0]);
    npuGetFloatDef->set_mode(check_mode_);
    npuGetFloatDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    tasks.push_back(taskDef);

    RT_LOG(RT_LOG_INFO, "NPU get float status op run end, stream_id:%u.", op_desc_->GetStreamId());
    return SUCCESS;
}
}  // namespace runtime
}  // namespace cce
