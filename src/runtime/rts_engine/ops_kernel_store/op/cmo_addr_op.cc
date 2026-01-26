/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: cmo_addr_op.cc
 * Create: 2023-12-13
 */

#include "cmo_addr_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "op_factory.h"
#include "graph/utils/tensor_utils.h"

using namespace ge;
namespace cce {
namespace runtime {
CmoAddrOp::CmoAddrOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status CmoAddrOp::Init()
{
    RT_LOG(RT_LOG_INFO, "CmoAddrOp Init, node:%s.", name_.c_str());
    // Set input number、output number
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();
    return Op::Init();
}

Status CmoAddrOp::Run(vector<TaskDef> &tasks)
{
    // Get rtCmoAddrTaskLaunch input of Op
    for (size_t index = 0; index < v_input_data_addr_.size(); index++) {
        int32_t cmoOpCode = RT_CMO_RESERVED;

        ge::AttrUtils::GetInt(op_desc_, "type", cmoOpCode);
        RT_LOG(RT_LOG_DEBUG, "CmoAddrOp run, input data addr num(%zu),"
            " cmoOpCode:%u, cmoAddrInfo=%p", v_input_data_addr_.size(), cmoOpCode,
            v_input_data_addr_[index]);
        TaskDef taskDef = {};
        taskDef.set_type(RT_MODEL_TASK_CMO_ADDR);
        taskDef.set_stream_id(op_desc_->GetStreamId());
 
        const uint32_t opIndex = static_cast<uint32_t>(op_desc_->GetId());
        domi::CmoAddrTaskDef *cmoAddrDef = taskDef.mutable_cmo_addr_task();
        cmoAddrDef->set_op_index(opIndex);
        cmoAddrDef->set_src(reinterpret_cast<uintptr_t>(v_input_data_addr_[index]));
        cmoAddrDef->set_length_inner(0);
        cmoAddrDef->set_num_outer(0);
        cmoAddrDef->set_num_inner(0);
        cmoAddrDef->set_stride_outer(0);
        cmoAddrDef->set_stride_inner(0);
        cmoAddrDef->set_cmo_op_code(cmoOpCode);
 
        tasks.push_back(taskDef);
    }

    return SUCCESS;
}

// function of op {ENTER, LOOPCOND, NEXTITERATION, EXIT} is similar: pass through data without change
}  // namespace runtime
}  // namespace cce