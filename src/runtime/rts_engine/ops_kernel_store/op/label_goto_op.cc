/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_goto_op.cc
 * Create: 2020-01-01
 */

#include "label_goto_op.h"

#include "op_factory.h"
#include "graph/debug/ge_attr_define.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"

using namespace ge;
namespace cce {
namespace runtime {
LabelGotoOp::LabelGotoOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status LabelGotoOp::Init()
{
    RT_LOG(RT_LOG_INFO, "LabelGotoOp Init, node: %s.", name_.c_str());
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed, node: %s, retCode: %#x", name_.c_str(), ret);
        return ret;
    }

    uint32_t label_index = 0;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_LABEL_SWITCH_INDEX, label_index)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "LabelGotoOp: %s attr [%s] not exist.", name_.c_str(),
            ATTR_NAME_LABEL_SWITCH_INDEX.c_str());
        return FAILED;
    }

    return SUCCESS;
}

Status LabelGotoOp::Run(vector<TaskDef> &tasks)
{
    (void)tasks;

    RT_LOG(RT_LOG_ERROR, "not support LabelGotoOp.");
    return FAILED;
}

}  // namespace runtime
}  // namespace cce
