/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: label_set_op.cc
 * Create: 2020-01-01
 */

#include "label_set_op.h"

#include "op_factory.h"
#include "graph/debug/ge_attr_define.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"

using namespace ge;
namespace cce {
namespace runtime {
LabelSetOp::LabelSetOp(const Node &node, RunContext &runContext) : Op(node, runContext), labelIndex_(0)
{
}

Status LabelSetOp::Init()
{
    RT_LOG(RT_LOG_INFO, "LabelSetOp Init, node: %s.", name_.c_str());
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed, node: %s, retCode: %#x", name_.c_str(), ret);
        return ret;
    }

    uint32_t labelIndex = 0U;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_LABEL_SWITCH_INDEX, labelIndex)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "LabelSetOp: %s attr [%s] not exist!", name_.c_str(),
            ATTR_NAME_LABEL_SWITCH_INDEX.c_str());
        return FAILED;
    }
    labelIndex_ = labelIndex;

    return SUCCESS;
}

Status LabelSetOp::Run(vector<TaskDef> &tasks)
{
    const uint32_t streamId = op_desc_->GetStreamId();
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_LABEL_SET);
    taskDef.set_stream_id(streamId);
    domi::LabelSetDef *labelSetDef = taskDef.mutable_label_set();
    labelSetDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    labelSetDef->set_label_id(labelIndex_);

    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "end LabelSetOp streamId:%u, labelIndex:%u.", streamId, labelIndex_);
    return SUCCESS;
}

Status LabelSetOp::GenerateCtxDef(const Node &node)
{
    if (node.GetOpDesc() == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Create op failed, param can not be NULL.");
        return FAILED;
    }

    std::shared_ptr<domi::FftsPlusCtxDef> fftsLabelContext = nullptr;
    try {
        fftsLabelContext = std::make_shared<domi::FftsPlusCtxDef>();
    } catch (...) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "Failed to create a context information.");
        return FAILED;
    }

    fftsLabelContext->set_op_index(node.GetOpDesc()->GetId());
    fftsLabelContext->set_context_type(RT_CTX_TYPE_LABEL);
    domi::FftsPlusLabelCtxDef *caseLabelCtx = fftsLabelContext->mutable_label_ctx();
    caseLabelCtx->set_pred_cnt(0);
    node.GetOpDesc()->SetExtAttr("FFTS_PLUS_TASK_DEF", fftsLabelContext);

    RT_LOG(RT_LOG_INFO, "Generate FFTSPlus context for LabelSetOp success, node name %s", name_.c_str());
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
