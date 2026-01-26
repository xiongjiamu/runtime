/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: send_notify_op.cc
 * Create: 2023-03-01
 */

#include "send_notify_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "op_factory.h"

using namespace ge;
namespace cce {
namespace runtime {
SendNotifyOp::SendNotifyOp(const Node &node, RunContext &runContext)
    : Op(node, runContext), notifyId_(0)
{}

Status SendNotifyOp::Init()
{
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed.");
        return ret;
    }

    uint32_t notifyId = 0;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_SEND_ATTR_NOTIFY_ID, notifyId)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "SendNotifyOp get notify_id_ attr failed. node:%s.", name_.c_str());
        return FAILED;
    }

    notifyId_ = notifyId;

    RT_LOG(RT_LOG_INFO, "Send op:%s init, notify id:%u.", name_.c_str(), notifyId);
    return SUCCESS;
}

Status SendNotifyOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "SendNotify op:%s start notify record", name_.c_str());
    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_NOTIFY_RECORD);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    taskDef.set_notify_id(notifyId_);
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "Send op:%s notify record end, notify_id:%u.",
        name_.c_str(), notifyId_);
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
