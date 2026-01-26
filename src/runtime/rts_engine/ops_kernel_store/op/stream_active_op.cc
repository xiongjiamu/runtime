/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_active_op.cc
 * Create: 2020-01-01
 */

#include "stream_active_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "graph/debug/ge_attr_define.h"
#include "op_factory.h"

using namespace ge;
namespace cce {
namespace runtime {
StreamActiveOp::StreamActiveOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status StreamActiveOp::Init()
{
    RT_LOG(RT_LOG_INFO, "StreamActiveOp Init, node:%s.", name_.c_str());
    // Set input number、output number
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init StreamActiveOp failed. node:%s.", name_.c_str());
        return ret;
    }

    return SUCCESS;
}

Status StreamActiveOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "StreamActiveOp op:%s start run", name_.c_str());

    vector<uint32_t> activeStreamList;
    bool getAttrSucc = AttrUtils::GetListInt(op_desc_, ATTR_NAME_ACTIVE_STREAM_LIST, activeStreamList);
    if (!getAttrSucc) {
        RT_LOG(RT_LOG_ERROR, "StreamActiveOp[node:%s] get attr ACTIVE_STREAM_LIST fail.", name_.c_str());
        return FAILED;
    }

    for (size_t index = 0; index < activeStreamList.size(); index++) {
        domi::TaskDef taskDef = {};
        taskDef.set_type(RT_MODEL_TASK_STREAM_ACTIVE);
        taskDef.set_stream_id(op_desc_->GetStreamId());

        domi::StreamActiveDef *streamActiveDef = taskDef.mutable_stream_active();
        streamActiveDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
        streamActiveDef->set_active_stream_id(static_cast<uint32_t>(activeStreamList[index]));
        tasks.push_back(taskDef);
    }
    RT_LOG(RT_LOG_INFO, "StreamActiveOp op:%s  size:%zu end.", name_.c_str(), activeStreamList.size());

    return SUCCESS;
}

Status StreamActiveOp::UpdateTaskDef(vector<TaskDef> &tasks)
{
    tasks.clear();
    vector<uint32_t> activeStreamList;
    bool getAttrSucc = AttrUtils::GetListInt(op_desc_, ATTR_NAME_ACTIVE_STREAM_LIST, activeStreamList);
    if (!getAttrSucc) {
        RT_LOG(RT_LOG_ERROR, "StreamActiveOp[node:%s] get attr ACTIVE_STREAM_LIST fail.", name_.c_str());
        return FAILED;
    }

    for (size_t index = 0; index < activeStreamList.size(); index++) {
        domi::TaskDef taskDef = {};
        taskDef.set_type(RT_MODEL_TASK_STREAM_ACTIVE);
        taskDef.set_stream_id(op_desc_->GetStreamId());

        domi::StreamActiveDef *streamActiveDef = taskDef.mutable_stream_active();
        streamActiveDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
        streamActiveDef->set_active_stream_id(static_cast<uint32_t>(activeStreamList[index]));
        tasks.push_back(taskDef);
    }
    RT_LOG(RT_LOG_INFO, "StreamActiveOp update op:%s  size:%zu end.", name_.c_str(), activeStreamList.size());

    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
