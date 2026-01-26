/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_merge_op.cc
 * Create: 2020-01-01
 */

#include "stream_merge_op.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "runtime/mem.h"
#include "common/ge_inner_error_codes.h"
#include "op_factory.h"
#include "runtime/mem.h"
#include "graph/utils/anchor_utils.h"
#include "graph/utils/tensor_utils.h"

using namespace ge;
namespace cce {
namespace runtime {
StreamMergeOp::StreamMergeOp(const Node &node, RunContext &runContext) : Op(node, runContext)
{
}

Status StreamMergeOp::Init()
{
    RT_LOG(RT_LOG_INFO, "StreamMergeOp Init, node:%s.", name_.c_str());
    // Set input number、output number
    input_num_ = op_desc_->GetInputsSize();
    output_num_ = op_desc_->GetOutputsSize();

    return Op::Init();
}

Status StreamMergeOp::Run(vector<TaskDef> &tasks)
{
    if (v_output_data_addr_.empty()) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Stream merge op run failed, thers is no output data address!");
        return INTERNAL_ERROR;
    }

    int64_t maxInputSize = 0;
    for (const auto &inputDesc : op_desc_->GetAllInputsDescPtr()) {
        int64_t currentInputSize = 0;
        if (TensorUtils::GetTensorSizeInBytes(*inputDesc, currentInputSize) != GRAPH_SUCCESS) {
            RT_LOG(RT_LOG_INFO, "Ignore tensor size for node %s.", op_desc_->GetName().c_str());
            continue;
        }
        maxInputSize = std::max(maxInputSize, currentInputSize);
    }

    RT_LOG(RT_LOG_INFO,
           "StreamMergeOp run, outSize:%" PRId64 ", copy size: %" PRId64,
           v_output_size_[0], maxInputSize);
    COND_RETURN_INFO(maxInputSize == 0, SUCCESS, "empty tensor don't emerge taskdef.");

    const uint64_t sqSize = MAX_MEMCPY_SIZE_OF_D2D; // 4G
    uint64_t realSize = maxInputSize;
    uint64_t remainSize = maxInputSize;
    uint64_t doneSize = 0U;
    const uint32_t streamId = op_desc_->GetStreamId();
    const uint32_t opIndex = static_cast<uint32_t>(op_desc_->GetId());
    while (remainSize > 0U) {
        const uint64_t doingSize = (remainSize >= sqSize) ? sqSize : remainSize;
        realSize = doingSize;
        domi::TaskDef taskDef = {};
        taskDef.set_type(RT_MODEL_TASK_MEMCPY_ASYNC);
        taskDef.set_stream_id(streamId);
        domi::MemcpyAsyncDef *memcpyDef = taskDef.mutable_memcpy_async();
        memcpyDef->set_op_index(opIndex);
        memcpyDef->set_dst(reinterpret_cast<uintptr_t>(v_output_data_addr_[0]) + doneSize);
        memcpyDef->set_dst_max(doingSize);
        memcpyDef->set_src(reinterpret_cast<uintptr_t>(v_input_data_addr_[0]) + doneSize);
        memcpyDef->set_count(doingSize);
        memcpyDef->set_kind(RT_MEMCPY_DEVICE_TO_DEVICE);
        tasks.push_back(taskDef);
        doneSize += realSize;
        remainSize -= realSize;
    }

    const Status retCode = UpdateOutDescFromInDesc(v_input_data_addr_[0], v_output_data_addr_[0], tasks);
    if (retCode != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "Update output desc failed, ret=%d.", retCode);
    }

    return retCode;
}

}  // namespace runtime
}  // namespace cce
