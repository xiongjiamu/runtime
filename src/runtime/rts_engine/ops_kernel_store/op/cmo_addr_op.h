/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: cmo_addr_op.h
 * Create: 2023-12-13
 */

#ifndef RTS_ENGINE_OP_CMO_ADDR_OP_H
#define RTS_ENGINE_OP_CMO_ADDR_OP_H

#include "op.h"

namespace cce {
namespace runtime {
class CmoAddrOp : public Op {
public:
    CmoAddrOp(const ge::Node &node, ge::RunContext &runContext);

    ~CmoAddrOp() override = default;

    CmoAddrOp &operator=(const CmoAddrOp &op) = delete;

    CmoAddrOp(const CmoAddrOp &op) = delete;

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
};
}  // namespace runtime
}  // namespace cce

#endif  // RTS_ENGINE_OP_CMO_ADDR_OP_H