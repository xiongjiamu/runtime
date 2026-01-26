/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: memcpy_addr_asyn_op.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_OP_MEMCPY_ADDR_ASYNC_OP_H
#define RTS_ENGINE_OP_MEMCPY_ADDR_ASYNC_OP_H

#include "op.h"

namespace cce {
namespace runtime {
class MemcpyAddrAsyncOp : public Op {
public:
    MemcpyAddrAsyncOp(const ge::Node &node, ge::RunContext &runContext);

    ~MemcpyAddrAsyncOp() override = default;

    MemcpyAddrAsyncOp &operator=(const MemcpyAddrAsyncOp &op) = delete;

    MemcpyAddrAsyncOp(const MemcpyAddrAsyncOp &op) = delete;

    /**
     *  @brief init param.
     *  @return SUCCESS: init success
     *          other: init failed
     */
    ge::Status Init() override;

    /**
     *  @brief generate task
     *  @return SUCCESS: run success
     *          other: run failed
     */
    ge::Status Run(vector<TaskDef> &tasks) override;

private:
    rtError_t AddArgsFormatDescInfo(domi::MemcpyAsyncDef * const memcpyAsyncDef, const uint64_t count);
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_MEMCPY_ADDR_ASYNC_OP_H