/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: rts_ops_kernel_info.cc
 * Create: 2020-01-01
 */

#include "./rts_ops_kernel_info.h"
#include <string>
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "graph/utils/tensor_utils.h"
#include "graph/utils/type_utils.h"
#include "graph/utils/node_utils.h"
#include "op/op_factory.h"
#include "proto/task.pb.h"

using namespace ge;
namespace cce {
namespace runtime {
using domi::TaskDef;
using std::map;
using std::string;
using std::vector;

Status RtsOpsKernelInfoStore::Initialize(const map<string, string> &options)
{
    (void)options;
    RT_LOG(RT_LOG_INFO, "RtsOpsKernelInfoStore init start.");

    OpInfo defaultOpInfo = {};
    defaultOpInfo.engine = RTS_ENGINE_NAME;
    defaultOpInfo.opKernelLib = RTS_OP_KERNEL_LIB_NAME;
    defaultOpInfo.computeCost = 0;
    defaultOpInfo.flagPartial = false;
    defaultOpInfo.flagAsync = false;
    defaultOpInfo.isAtomic = false;

    // init op_info_map_
    auto allOps = OpFactory::Instance().GetAllOps();
    for (auto &op : allOps) {
        op_info_map_[op] = defaultOpInfo;
    }

    RT_LOG(RT_LOG_INFO, "RtsOpsKernelInfoStore inited success. op num=%zu", op_info_map_.size());

    return SUCCESS;
}

Status RtsOpsKernelInfoStore::Finalize()
{
    op_info_map_.clear();
    return SUCCESS;
}

void RtsOpsKernelInfoStore::GetAllOpsKernelInfo(map<string, OpInfo> &infos) const
{
    infos = op_info_map_;
}

bool RtsOpsKernelInfoStore::CheckSupported(const OpDescPtr &opDesc, std::string &) const
{
    return op_info_map_.count(opDesc->GetType()) > 0;
}

Status RtsOpsKernelInfoStore::CreateSession(const map<string, string> &session_options)
{
    (void)session_options;
    // do nothing
    return SUCCESS;
}

Status RtsOpsKernelInfoStore::DestroySession(const map<string, string> &session_options)
{
    (void)session_options;
    // do nothing
    return SUCCESS;
}
}  // namespace runtime
}  // namespace cce
