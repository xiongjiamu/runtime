/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: end_graph_op.cc
 * Create: 2020-01-01
 */

#include "model_exit_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "op_factory.h"
#include "runtime/rt_model.h"
#include "graph/debug/ge_attr_define.h"
#include "graph/compute_graph.h"

using namespace ge;
namespace cce {
namespace runtime {
ModelExitOp::ModelExitOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status ModelExitOp::Init()
{
    RT_LOG(RT_LOG_INFO, "ModelExitOp Init start, node:%s.", name_.c_str());
    input_num_ = 0;
    output_num_ = 0;

    auto op_desc = node_.GetOpDesc();
    ComputeGraphPtr owner_graph = node_.GetOwnerComputeGraph();
    if (owner_graph == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Model exit op Init failed, graph is nullptr.");
        return FAILED;
    }

    return SUCCESS;
}

Status ModelExitOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "ModelExitOp Run start, name=%s.", name_.c_str());

    const uint32_t streamId = op_desc_->GetStreamId();
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_MODEL_EXIT);
    taskDef.set_stream_id(streamId);
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "end ModelExitOp streamId:%u.", streamId);

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
