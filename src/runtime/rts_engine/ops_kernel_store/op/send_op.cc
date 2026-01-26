/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: send_op.cc
 * Create: 2020-01-01
 */

#include "send_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "op_factory.h"
#include "graph/args_format_desc.h"

using namespace ge;
namespace cce {
namespace runtime {
SendOp::SendOp(const Node &node, RunContext &runContext) : Op(node, runContext), eventId_(0)
{
}

Status SendOp::Init()
{
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed.");
        return ret;
    }

    uint32_t eventId = 0;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_SEND_ATTR_EVENT_ID, eventId)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "SendOp get event_id_ attr failed. node:%s.", name_.c_str());
        return FAILED;
    }
    eventId_ = eventId;

    RT_LOG(RT_LOG_INFO, "Send op:%s init, event id:%u.", name_.c_str(), eventId);
    return SUCCESS;
}

Status SendOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "Recv op:%s start wait record", name_.c_str());
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_EVENT_RECORD);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    taskDef.set_event_id(eventId_); 
    domi::EventExDef *eventDef = taskDef.mutable_event_ex();
    eventDef->set_event_type(RT_MODEL_TASK_EVENT_RECORD);
    eventDef->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "Send op:%s event record end, event_id:%u.",
        name_.c_str(), eventId_);
    return SUCCESS;
}

SendOpMem::SendOpMem(const Node &node, RunContext &runContext) : Op(node, runContext), eventId_(0)
{
}

Status SendOpMem::Init()
{
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        return ret;
    }

    int32_t eventId = 0;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_SEND_ATTR_EVENT_ID, eventId)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "SendOpMem get event_id_ attr failed. node:%s.", name_.c_str());
        return FAILED;
    }

    eventId_ = eventId;

    RT_LOG(RT_LOG_INFO, "Send op mem:%s init, event id:%d.", name_.c_str(), eventId);
    return SUCCESS;
}

Status SendOpMem::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "Send op mem:%s write value start.", name_.c_str());
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_MEM_EVENT_RECORD);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    taskDef.set_event_id(eventId_);

    domi::EventExDef *event_ex_def = taskDef.mutable_event_ex();
    event_ex_def->set_event_type(RT_MODEL_TASK_MEM_EVENT_RECORD);
    event_ex_def->set_op_index(static_cast<uint32_t>(op_desc_->GetId()));

    tasks.push_back(taskDef);

    RT_LOG(RT_LOG_INFO, "Send op mem:%s write value end, event_id:%d.", name_.c_str(), eventId_);
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
