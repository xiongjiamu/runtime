/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: rts_ops_kernel_info.cc
 * Create: 2022-11-28
 */

#include "rts_ffts_plus_ops_kernel_info.h"
#include <string>
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/util.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "graph/utils/tensor_utils.h"
#include "graph/utils/type_utils.h"
#include "graph/utils/node_utils.h"
#include "op/op_ffts_plus_factory.h"
#include "proto/task.pb.h"

using namespace ge;
namespace cce {
namespace runtime {
using domi::TaskDef;
using std::map;
using std::string;

Status RtsFftsPlusOpsKernelInfoStore::Initialize(const map<string, string> &options)
{
    (void)options;
    RT_LOG(RT_LOG_INFO, "RtsOpsFftsPlusKernelInfoStore init start.");

    bool isSupportFlag = false;
    auto ret = IsSupportFftsPlus(isSupportFlag);
    if (ret != SUCCESS) {
        return FAILED;
    }

    if (!isSupportFlag) {
        return SUCCESS;
    }

    OpInfo defaultOpInfo = {};
    defaultOpInfo.engine = RTS_FFTS_PLUS_ENGINE_NAME;
    defaultOpInfo.opKernelLib = RTS_FFTS_PLUS_OP_KERNEL_LIB_NAME;
    defaultOpInfo.computeCost = 0;
    defaultOpInfo.flagPartial = false;
    defaultOpInfo.flagAsync = false;
    defaultOpInfo.isAtomic = false;

    // init op_info_map_
    auto allOps = OpFftsPlusFactory::Instance().GetAllOps();
    for (auto &op : allOps) {
        opInfoMap_[op] = defaultOpInfo;
    }

    RT_LOG(RT_LOG_INFO, "RtsFftsPlusOpsKernelInfoStore inited success. op num=%zu", opInfoMap_.size());

    return SUCCESS;
}

Status RtsFftsPlusOpsKernelInfoStore::Finalize()
{
    opInfoMap_.clear();
    return SUCCESS;
}

void RtsFftsPlusOpsKernelInfoStore::GetAllOpsKernelInfo(map<string, OpInfo> &infos) const
{
    infos = opInfoMap_;
}

bool RtsFftsPlusOpsKernelInfoStore::CheckSupported(const OpDescPtr &opDesc, std::string &) const
{
    return opInfoMap_.count(opDesc->GetType()) > 0;
}

Status RtsFftsPlusOpsKernelInfoStore::CreateSession(const map<string, string> &sessionOptions)
{
    (void)sessionOptions;
    // do nothing
    return SUCCESS;
}

Status RtsFftsPlusOpsKernelInfoStore::DestroySession(const map<string, string> &sessionOptions)
{
    (void)sessionOptions;
    // do nothing
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
