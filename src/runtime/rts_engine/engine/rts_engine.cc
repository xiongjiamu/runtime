/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: rts_engine.cc
 * Create: 2020-01-01
 */

#include "rts_engine.h"
#include <map>
#include <memory>
#include <string>
#include "common/constant/constant.h"
#include "feature/inc/base.hpp"
#include "common/ge_inner_error_codes.h"
#include "ops_kernel_store/rts_ops_kernel_info.h"
#include "graph_optimizer/rts_graph_optimizer.h"
#include "ops_kernel_store/rts_ffts_plus_ops_kernel_info.h"
#include "graph_optimizer/rts_ffts_plus_graph_optimizer.h"

using namespace ge;
namespace cce {
namespace runtime {
RtsEngine &RtsEngine::Instance()
{
    static RtsEngine instance;
    return instance;
}

ge::Status RtsEngine::Initialize(const std::map<string, string> &options)
{
    UNUSED(options);
    if (ops_kernel_store_ == nullptr) {
        try {
            ops_kernel_store_ = std::make_shared<RtsOpsKernelInfoStore>();
        } catch (...) {
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "make_shared RtsOpsKernelInfoStore exception.");
            return FAILED;
        }
        if (ops_kernel_store_ == nullptr) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Make RtsOpsKernelInfoStore failed.");
            return FAILED;
        }
    }

    if (graph_optimizer_ptr_ == nullptr) {
        try {
            graph_optimizer_ptr_ = std::make_shared<RtsGraphOptimizer>();
        } catch (...) {
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "make_shared RtsGraphOptimizer exception.");
            return FAILED;
        }
        if (graph_optimizer_ptr_ == nullptr) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Make RtsGraphOptimizer failed.");
            return FAILED;
        }
    }

    if (ffts_plus_ops_kernel_store_ == nullptr) {
        try {
            ffts_plus_ops_kernel_store_ = std::make_shared<RtsFftsPlusOpsKernelInfoStore>();
        } catch (...) {
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "make_shared RtsFftsPlusOpsKernelInfoStore exception.");
            return FAILED;
        }
        if (ffts_plus_ops_kernel_store_ == nullptr) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Make RtsFftsPlusOpsKernelInfoStore failed.");
            return FAILED;
        }
    }

    if (ffts_plus_graph_optimizer_ptr_ == nullptr) {
        try {
            ffts_plus_graph_optimizer_ptr_ = std::make_shared<RtsFftsPlusGraphOptimizer>();
        } catch (...) {
            RT_LOG_INNER_MSG(RT_LOG_ERROR, "make_shared RtsFftsPlusGraphOptimizer exception.");
            return FAILED;
        }
        if (ffts_plus_graph_optimizer_ptr_ == nullptr) {
            RT_LOG_CALL_MSG(ERR_MODULE_GE, "Make RtsFftsPlusGraphOptimizer failed.");
            return FAILED;
        }
    }

    return SUCCESS;
}

void RtsEngine::GetOpsKernelInfoStores(std::map<std::string, OpsKernelInfoStorePtr> &opsKernelMap)
{
    if (ops_kernel_store_ != nullptr) {
        // add buildin opsKernel to opsKernelInfoMap
        opsKernelMap[RTS_OP_KERNEL_LIB_NAME] = ops_kernel_store_;
    }

    if (ffts_plus_ops_kernel_store_ != nullptr) {
        // add buildin ffts_plus_ops_kernel_store_to opsKernelInfoMap
        opsKernelMap[RTS_FFTS_PLUS_OP_KERNEL_LIB_NAME] = ffts_plus_ops_kernel_store_;
    }
}

void RtsEngine::GetGraphOptimizerObjs(std::map<std::string, GraphOptimizerPtr> &graphOptimizers)
{
    if (graph_optimizer_ptr_ != nullptr) {
        graphOptimizers[RTS_GRAPH_OPTIMIZER_LIB_NAME] = graph_optimizer_ptr_;
    }

    if (ffts_plus_graph_optimizer_ptr_ != nullptr) {
        graphOptimizers[RTS_FFTS_PLUS_GRAPH_OPTIMIZER_LIB_NAME] = ffts_plus_graph_optimizer_ptr_;
    }
}

ge::Status RtsEngine::Finalize()
{
    ops_kernel_store_ = nullptr;
    ffts_plus_ops_kernel_store_ = nullptr;
    return SUCCESS;
}
}  // namespace runtime
}  // namespace cce

ge::Status Initialize(const std::map<string, string> &options)
{
    return cce::runtime::RtsEngine::Instance().Initialize(options);
}

void GetOpsKernelInfoStores(std::map<std::string, OpsKernelInfoStorePtr> &opsKernelMap)
{
    cce::runtime::RtsEngine::Instance().GetOpsKernelInfoStores(opsKernelMap);
}

void GetGraphOptimizerObjs(std::map<std::string, GraphOptimizerPtr> &graphOptimizers)
{
    cce::runtime::RtsEngine::Instance().GetGraphOptimizerObjs(graphOptimizers);
}

ge::Status Finalize()
{
    return cce::runtime::RtsEngine::Instance().Finalize();
}
