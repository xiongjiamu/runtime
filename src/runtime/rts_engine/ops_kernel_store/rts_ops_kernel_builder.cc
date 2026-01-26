/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: rts_ops_kernel_builder.cc
 * Create: 2020-01-01
 */

#include "rts_ops_kernel_builder.h"
#include "register/ops_kernel_builder_registry.h"
#include <string>
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "common/ge_inner_error_codes.h"
#include "common/constant/constant.h"
#include "common/util.h"
#include "graph/utils/tensor_utils.h"
#include "graph/utils/type_utils.h"
#include "graph/utils/node_utils.h"
#include "op/op_factory.h"
#include "proto/task.pb.h"
#include "graph/compute_graph.h"
#include "graph/debug/ge_attr_define.h"
#include "graph/utils/attr_utils.h"
#include "graph/args_format_desc.h"

using namespace ge;
namespace cce {
namespace runtime {
using domi::TaskDef;
using std::map;
using std::string;
using std::vector;

#ifdef WIN32
#define __THREAD_LOCAL__ __declspec(thread)
#else
#define __THREAD_LOCAL__ __thread
#endif

REGISTER_OPS_KERNEL_BUILDER(RTS_OP_KERNEL_LIB_NAME, RtsOpsKernelBuilder);

Status RtsOpsKernelBuilder::Initialize(const map<string, string> &options)
{
    (void)options;
    RT_LOG(RT_LOG_DEBUG, "RtsOpsKernelBuilder init start.");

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

    RT_LOG(RT_LOG_INFO, "RtsOpsKernelBuilder inited success. op num=%zu.", op_info_map_.size());

    return SUCCESS;
}

Status RtsOpsKernelBuilder::Finalize()
{
    op_info_map_.clear();
    return SUCCESS;
}

Status RtsOpsKernelBuilder::CalcOpRunningParam(Node &geNode)
{
    bool isNeedCalc = false;
    auto ret = IsNeedCalcOpRunningParam(geNode, isNeedCalc);
    if (ret != SUCCESS) {
        return ret;
    }
    if (!isNeedCalc) {
        return SUCCESS;
    }
    OpDescPtr opDesc = geNode.GetOpDesc();
    const string nodeName = geNode.GetName();
    const string nodeType = geNode.GetType();
    size_t outputSize = opDesc->GetOutputsSize();
    RT_LOG(RT_LOG_INFO, "[%s: %s] output size=%zu.",
        nodeName.c_str(), nodeType.c_str(), outputSize);

    int64_t nodeSqeNum = 0;
    for (size_t i = 0; i < outputSize; ++i) {
        int64_t outputMemSize = 0;
        GeTensorDesc outputTensor = opDesc->GetOutputDesc(i);
        GeShape outputShape = outputTensor.GetShape();
        Format format = outputTensor.GetFormat();
        DataType dataType = outputTensor.GetDataType();
        graphStatus grhStatus = ge::TensorUtils::GetTensorMemorySizeInBytes(outputTensor, outputMemSize);
        nodeSqeNum += outputMemSize / RT_MEMCPYASYNC_SPLIT_SIZE;
        if (grhStatus != GRAPH_SUCCESS) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Get op[%s: %s] out[%zu] memory size failed, "
                "format=%s, dataType=%s, retCode=%#x.",
                nodeName.c_str(), nodeType.c_str(), i, TypeUtils::FormatToAscendString(format).GetString(),
                TypeUtils::DataTypeToAscendString(dataType).GetString(), grhStatus);
            return FAILED;
        }
        if (outputMemSize < 0) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE,
                "Got op[%s:%s] out[%zu] memory size is negative(not support),"
                " format=%s, dataType=%s, outputMemSize=%" PRId64,
                nodeName.c_str(), nodeType.c_str(), i, TypeUtils::FormatToAscendString(format).GetString(),
                TypeUtils::DataTypeToAscendString(dataType).GetString(), outputMemSize);
            return FAILED;
        }
        RT_LOG(RT_LOG_INFO,
               "Calc op[%s: %s] out[%zu] mem size is %" PRId64
               " format=%s, dataType=%s.",
               nodeName.c_str(), nodeType.c_str(), i, outputMemSize,
               TypeUtils::FormatToAscendString(format).GetString(), TypeUtils::DataTypeToAscendString(dataType).GetString());
        TensorUtils::SetSize(outputTensor, outputMemSize);
        grhStatus = opDesc->UpdateOutputDesc(i, outputTensor);
        if (grhStatus != GRAPH_SUCCESS) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Update op[%s: %s] out[%zu] description failed, "
                "format=%s, dataType=%s, retCode=%#x.",
                nodeName.c_str(), nodeType.c_str(), i, TypeUtils::FormatToAscendString(format).GetString(),
                TypeUtils::DataTypeToAscendString(dataType).GetString(), grhStatus);
            return FAILED;
        }
    }

    if (nodeType == "MemcpyAsync") {
        size_t setSqeNumRes = AttrUtils::SetInt(opDesc, ATTR_NAME_NODE_SQE_NUM,
            (nodeSqeNum > RT_GENERAL_SQE_NUM) ? nodeSqeNum : RT_GENERAL_SQE_NUM);
        RT_LOG(RT_LOG_DEBUG, "setSqeNumRes is %zu, nodeSqeNum is %lld.", setSqeNumRes, nodeSqeNum);
    } else if (nodeType == "RecvMem") {
        size_t setSqeNumRes = AttrUtils::SetInt(opDesc, ATTR_NAME_NODE_SQE_NUM, MEM_WAIT_SQE_NUM);
        RT_LOG(RT_LOG_DEBUG, "setSqeNumRes is %zu, nodeSqeNum is %u.", setSqeNumRes, MEM_WAIT_SQE_NUM);
    }

    RT_LOG(RT_LOG_DEBUG, "Calc op[%s: %s] running param success.", nodeName.c_str(), nodeType.c_str());
    return SUCCESS;
}

void RtsOpsKernelBuilder::GetAllOpsKernelInfo(map<string, OpInfo> &infos) const
{
    infos = op_info_map_;
}

Status RtsOpsKernelBuilder::GenerateTask(const Node &geNode, RunContext &context, vector<TaskDef> &tasks)
{
    bool unknownShape = geNode.GetOwnerComputeGraph()->GetGraphUnknownFlag();
    if (unknownShape) {
        RT_LOG(RT_LOG_INFO, "op:%s is in unknownShape graph, does not need to generate task.",
            geNode.GetName().c_str());
        return GRAPH_SUCCESS;
    }

    string name = geNode.GetName();
    string type = geNode.GetType();

    RT_LOG(RT_LOG_INFO, "Generate task start, node:%s, node type:%s, tasks.size()=%zu.",
        name.c_str(), type.c_str(), tasks.size());

    auto op = OpFactory::Instance().CreateOp(geNode, context);
    if (op == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Create op for node:%s, node type:%s failed.",
            name.c_str(), type.c_str());
        return FAILED;
    }

    Status ret = op->Init();
    if (ret != SUCCESS) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Node:%s, node type:%s op init failed, retCode=%#x",
            name.c_str(), type.c_str(), ret);
        return ret;
    }

    bool hasSgtSliceInfo = geNode.GetOpDesc()->HasAttr("_ffts_plus");
    if (hasSgtSliceInfo) {
        RT_LOG(RT_LOG_INFO, "Generate ffts+ context def start.");
        ret = op->GenerateCtxDef(geNode);
        if (ret != SUCCESS) {
            RT_LOG(RT_LOG_INFO, "Generate ffts+ context def failed.");
            return ret;
        }
        return SUCCESS;
    }

    ret = op->Run(tasks);
    if (ret != SUCCESS) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Node:%s, node type:%s op run failed, retCode=%#x",
            name.c_str(), type.c_str(), ret);
        return ret;
    }

    RT_LOG(RT_LOG_DEBUG, "Generate task end, node:%s, node type:%s, tasks.size()=%zu.",
        name.c_str(), type.c_str(), tasks.size());
    return ret;
}

Status RtsOpsKernelBuilder::UpdateTask(const Node &geNode, vector<TaskDef> &tasks)
{
    string name = geNode.GetName();
    string type = geNode.GetType();
    RunContext runCtx; // not used
    auto op = OpFactory::Instance().CreateOp(geNode, runCtx);
    if (op == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Update Create op for node:%s, node type:%s failed.",
            name.c_str(), type.c_str());
        return FAILED;
    }

    return op->UpdateTaskDef(tasks);
}

bool RtsOpsKernelBuilder::CheckSupported(const OpDescPtr &opDesc, std::string &) const
{
    return op_info_map_.count(opDesc->GetType()) > 0;
}

Status RtsOpsKernelBuilder::CreateSession(const map<string, string> &session_options)
{
    (void)session_options;
    // do nothing
    return SUCCESS;
}

Status RtsOpsKernelBuilder::DestroySession(const map<string, string> &session_options)
{
    (void)session_options;
    // do nothing
    return SUCCESS;
}
}  // namespace runtime
}  // namespace cce
