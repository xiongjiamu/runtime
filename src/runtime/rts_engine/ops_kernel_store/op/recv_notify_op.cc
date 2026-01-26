/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: recv_notify_op.cc
 * Create: 2023-03-01
 */
#include "recv_notify_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "op_factory.h"

using namespace ge;
namespace cce {
namespace runtime {
RecvNotifyOp::RecvNotifyOp(const Node &node, RunContext &runContext)
    : Op(node, runContext), notifyId_(0)
{}

Status RecvNotifyOp::Init()
{
    input_num_ = 0;
    output_num_ = 0;

    Status ret = Op::Init();
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Op::Init failed.");
        return ret;
    }

    uint32_t notifyId = 0;
    if (!AttrUtils::GetInt(op_desc_, ATTR_NAME_RECV_ATTR_NOTIFY_ID, notifyId)) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Receive op init failed, get notify_id attribute failed, node:%s.",
            name_.c_str());
        return FAILED;
    }
    notifyId_ = notifyId;

    RT_LOG(RT_LOG_INFO, "Recv op:%s init, notify id:%u.", name_.c_str(), notifyId);
    return SUCCESS;
}

Status RecvNotifyOp::Run(vector<TaskDef> &tasks)
{
    RT_LOG(RT_LOG_INFO, "RecvNotify op:%s start wait notify", name_.c_str());

    TaskDef taskDef = {};
    taskDef.set_type(RT_MODEL_TASK_NOTIFY_WAIT);
    taskDef.set_stream_id(op_desc_->GetStreamId());
    taskDef.set_notify_id(notifyId_);
    tasks.push_back(taskDef);
    RT_LOG(RT_LOG_INFO, "Recv op:%s wait notify end, notify_id:%u.",
           name_.c_str(), notifyId_);
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
