/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: rts_engine.h
 * Create: 2020-01-01
 */

#ifndef RTS_ENGINE_ENGINE_RTS_ENGINE_H
#define RTS_ENGINE_ENGINE_RTS_ENGINE_H

#include <map>
#include <memory>
#include <string>
#include "common/opskernel/ops_kernel_info_store.h"
#include "common/optimizer/graph_optimizer.h"

using OpsKernelInfoStorePtr = std::shared_ptr<ge::OpsKernelInfoStore>;
using GraphOptimizerPtr = std::shared_ptr<ge::GraphOptimizer>;

namespace cce {
namespace runtime {
/**
 * rts engine.
 * Used for the ops not belong to any engine. eg:netoutput
 */
class RtsEngine {
public:
    /**
     * get RtsEngine instance.
     * @return  RtsEngine instance.
     */
    static RtsEngine &Instance();

    virtual ~RtsEngine() = default;

    /**
     * When Ge start, GE will invoke this interface
     * @return The status whether initialize successfully
     */
    ge::Status Initialize(const std::map<string, string> &options);

    /**
     * After the initialize, GE will invoke this interface to get the Ops kernel Store
     * @param opsKernelMap The rts's ops kernel info
     */
    void GetOpsKernelInfoStores(std::map<std::string, OpsKernelInfoStorePtr> &opsKernelMap);

    /**
     * After the initialize, GE will invoke this interface to get the Graph Optimizer
     * @param graphOptimizers The rts's Graph Optimizer objs
     */
    void GetGraphOptimizerObjs(std::map<std::string, GraphOptimizerPtr> &graphOptimizers);

    /**
     * When the graph finished, GE will invoke this interface
     * @return The status whether initialize successfully
     */
    ge::Status Finalize();

    // Copy prohibited
    RtsEngine(const RtsEngine &rtsEngine) = delete;

    // Move prohibited
    RtsEngine(const RtsEngine &&rtsEngine) = delete;

    // Copy prohibited
    RtsEngine &operator=(const RtsEngine &rtsEngine) = delete;

    // Move prohibited
    RtsEngine &operator=(RtsEngine &&rtsEngine) = delete;

private:
    RtsEngine() = default;

private:
    OpsKernelInfoStorePtr ops_kernel_store_ = nullptr;
    GraphOptimizerPtr graph_optimizer_ptr_ = nullptr;
    OpsKernelInfoStorePtr ffts_plus_ops_kernel_store_ = nullptr;
    GraphOptimizerPtr ffts_plus_graph_optimizer_ptr_ = nullptr;
};
}  // namespace runtime
}  // namespace cce

extern "C" {
/**
 * When Ge start, GE will invoke this interface
 * @return The status whether initialize successfully
 */
ge::Status Initialize(const map<string, string> &options);

/**
 * After the initialize, GE will invoke this interface to get the Ops kernel Store
 * @param opsKernelMap The rts's ops kernel info
 */
void GetOpsKernelInfoStores(std::map<std::string, OpsKernelInfoStorePtr> &opsKernelMap);

/**
 * After the initialize, GE will invoke this interface to get the Graph Optimizer
 * @param graphOptimizers The rts's Graph Optimizer objs
 */
void GetGraphOptimizerObjs(std::map<std::string, GraphOptimizerPtr> &graphOptimizers);

/**
 * When the graph finished, GE will invoke this interface
 * @return The status whether initialize successfully
 */
ge::Status Finalize();
}

#endif // RTS_ENGINE_ENGINE_RTS_ENGINE_H