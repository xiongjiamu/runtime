/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: stream_merge_op.h
 * Create: 2020-01-01
 */

#ifndef _RTS_ENGINE_OP_STREAM_MERGE_OP_H_
#define _RTS_ENGINE_OP_STREAM_MERGE_OP_H_
#include "op.h"

namespace cce {
namespace runtime {
class StreamMergeOp : public Op {
public:
    StreamMergeOp(const ge::Node &node, ge::RunContext &runContext);

    ~StreamMergeOp() override = default;

    /**
     *  @brief init para.
     *  @return SUCCESS init success
                other init failed
     */
    ge::Status Init() override;

    /**
     *  @brief generate task
     *  @return SUCCESS run success
                other run failed
     */
    ge::Status Run(vector<TaskDef> &tasks) override;

    StreamMergeOp &operator=(const StreamMergeOp &op) = delete;

    StreamMergeOp(const StreamMergeOp &op) = delete;
};
}  // namespace runtime
}  // namespace cce

#endif
