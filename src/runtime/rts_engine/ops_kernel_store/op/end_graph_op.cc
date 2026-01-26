/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: end_graph_op.cc
 * Create: 2020-01-01
 */

#include "end_graph_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "op_factory.h"
#include "runtime/rt_model.h"
#include "graph/debug/ge_attr_define.h"
#include "graph/compute_graph.h"

using namespace ge;
namespace cce {
namespace runtime {

EndGraphOp::EndGraphOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status EndGraphOp::Init()
{
    RT_LOG(RT_LOG_DEBUG, "EndGraphOp Init, node:%s.", name_.c_str());
    input_num_ = 0;
    output_num_ = 0;

    auto op_desc = node_.GetOpDesc();
    ComputeGraphPtr owner_graph = node_.GetOwnerComputeGraph();
    if (owner_graph == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Ownner graph is nullptr");
        return FAILED;
    }

    const auto parent = owner_graph->GetParentGraph();
    if (parent != nullptr) {
        bool is_dsp_split_parent = false;
        (void)AttrUtils::GetBool(parent, ATTR_NAME_DYNAMIC_SHAPE_PARTITIONED, is_dsp_split_parent);
        if (!owner_graph->GetGraphUnknownFlag() && (is_dsp_split_parent || parent->GetGraphUnknownFlag())) {
            need_gen_endgraph_task_ = true;
        } else {
            need_gen_endgraph_task_ = false;
            RT_LOG(RT_LOG_INFO, "Skip subgraph NetOutput node: %s.", op_desc->GetName().c_str());
        }
    }

    RT_LOG(RT_LOG_INFO, "EndGraphOp:%s init.", name_.c_str());
    return SUCCESS;
}

Status EndGraphOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "endGraph start need_gen_endgraph_task_:%d.", need_gen_endgraph_task_);
    if (need_gen_endgraph_task_) {
        const uint32_t streamId = op_desc_->GetStreamId();
        TaskDef taskDef = {};
        taskDef.set_type(RT_MODEL_TASK_MODEL_END_GRAPH);
        taskDef.set_stream_id(streamId);
        tasks.push_back(taskDef);
        RT_LOG(RT_LOG_INFO, "end endGraph streamId:%u.", streamId);
    }

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
