/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022. All rights reserved.
 * Description: npu_clear_float_status_op.cc
 * Create: 2022-01-01
 */

#include "npu_clear_float_status_op.hpp"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "op_factory.h"
#include "graph/utils/tensor_utils.h"

using namespace ge;
namespace cce {
namespace runtime {
NpuClearFloatStatusOp::NpuClearFloatStatusOp(const Node &node, RunContext &runContext) : Op(node, runContext),
                                                                                         check_mode_(0)
{
}

Status NpuClearFloatStatusOp::Init()
{
    RT_LOG(RT_LOG_INFO, "NpuClearFloatStatusOp Init start, node:%s.", name_.c_str());
    // NPUClearFloatStatusV2 has 0 output and 0 input
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();
    RT_LOG(RT_LOG_INFO, "input_num:%zu, output_num:%zu.", input_num_, output_num_);

    return Op::Init();
}

Status NpuClearFloatStatusOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "NPU clear float status op run start, node: %s.", name_.c_str());
    domi::TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_NPU_CLEAR_FLOAT_STATUS);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    domi::NpuClearFloatStatusDef *npuClearStatusDef = taskDef.mutable_npu_clear_float_status();
    npuClearStatusDef->set_mode(check_mode_);
    npuClearStatusDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "NPU clear float status op run end stream_id:%u.", op_desc_->GetStreamId());

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
