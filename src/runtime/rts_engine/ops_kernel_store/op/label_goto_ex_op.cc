/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_goto_ex_op.cc
 * Create: 2020-01-01
 */

#include "label_goto_ex_op.h"

#include "op_factory.h"
#include "graph/debug/ge_attr_define.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "runtime/rt_model.h"

using namespace ge;
namespace cce {
namespace runtime {
LabelGotoExOp::LabelGotoExOp(const Node &node, RunContext &runContext) : Op(node, runContext),
                                                                         label_index_(0)
{
}

Status LabelGotoExOp::Init()
{
    RT_LOG(RT_LOG_INFO, "LabelGotoExOp Init, node: %s.", name_.c_str());
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed, node: %s, retCode=%#x.", name_.c_str(), ret);
        return ret;
    }

    uint32_t label_index = 0U;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_LABEL_SWITCH_INDEX, label_index)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "LabelGotoExOp: %s attr [%s] not exist.",
            name_.c_str(), ATTR_NAME_LABEL_SWITCH_INDEX.c_str());
        return FAILED;
    }

    label_index_ = label_index;
    return SUCCESS;
}

Status LabelGotoExOp::Run(vector<TaskDef> &tasks)
{
    const uint32_t streamId = op_desc_->GetStreamId();
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_STREAM_LABEL_GOTO);
    taskDef.set_stream_id(streamId);
    domi::LabelGotoExDef *labelGotoDef = taskDef.mutable_label_goto_ex();
    labelGotoDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    labelGotoDef->set_label_id(label_index_);
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "end LabelGotoExOp streamId:%u, labelIndex:%u.",
        streamId, label_index_);

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
