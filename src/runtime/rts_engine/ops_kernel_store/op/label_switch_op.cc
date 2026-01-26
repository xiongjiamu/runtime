/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_switch_op.cc
 * Create: 2020-01-01
 */

#include "label_switch_op.h"

#include "op_factory.h"
#include "graph/debug/ge_attr_define.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "runtime/rt_model.h"

using namespace ge;
namespace cce {
namespace runtime {
static const uint32_t LABEL_SWITCH_INPUT_NUM = 1;

LabelSwitchOp::LabelSwitchOp(const Node &node, RunContext &runContext)
    : Op(node, runContext), branch_max_(0)
{
}

Status LabelSwitchOp::Init()
{
    RT_LOG(RT_LOG_INFO, "LabelSwitchOp Init, node: %s.", name_.c_str());
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed, node: %s, retCode:%#x.", name_.c_str(), ret);
        return ret;
    }

    if (input_num_ != LABEL_SWITCH_INPUT_NUM || v_input_data_addr_.size() != LABEL_SWITCH_INPUT_NUM) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE,
               "LabelSwitchOp input_num should be %u,"
               " actually input num is %zu, input addr size is %zu.",
               LABEL_SWITCH_INPUT_NUM, input_num_, v_input_data_addr_.size());
        return FAILED;
    }

    std::vector<uint32_t> label_idx_list;
    if (!AttrUtils::GetListInt(op_desc_, ATTR_NAME_LABEL_SWITCH_LIST, label_idx_list)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "LabelSwitchOp: %s get %s failed.",
            name_.c_str(), ATTR_NAME_LABEL_SWITCH_LIST.c_str());
        return FAILED;
    }

    if (label_idx_list.empty()) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "LabelSwitchOp: %s label list is empty!", name_.c_str());
        return FAILED;
    }
    branch_max_ = label_idx_list.size();

    return SUCCESS;
}

Status LabelSwitchOp::Run(vector<TaskDef> &tasks)
{
    const uint32_t streamId = op_desc_->GetStreamId();
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_STREAM_LABEL_SWITCH_BY_INDEX);
    taskDef.set_stream_id(streamId);
    domi::LabelSwitchByIndexDef *labelSwitchDef = taskDef.mutable_label_switch_by_index();
    labelSwitchDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    labelSwitchDef->set_label_max(branch_max_);
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "end LabelSwitchOp streamId:%u.", streamId);

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
