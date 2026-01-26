/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: rts_ffts_plus_graph_optimeizer
 * Create: 2022-11-28
 */

#ifndef RTS_ENGINE_GRAPH_OPTIMIZER_RTS_FFTS_PLUS_GRAPH_OPTIMIZER_H
#define RTS_ENGINE_GRAPH_OPTIMIZER_RTS_FFTS_PLUS_GRAPH_OPTIMIZER_H

#include "common/optimizer/graph_optimizer.h"
#include "common/optimizer/graph_optimizer_types.h"
#include "graph/compute_graph.h"

namespace cce {
namespace runtime {

class RtsFftsPlusGraphOptimizer : public ge::GraphOptimizer {
public:

    RtsFftsPlusGraphOptimizer();

    ~RtsFftsPlusGraphOptimizer();

    ge::Status Initialize(const map<std::string, std::string> &options,
                          ge::OptimizeUtility * const optimizeUtility) override;

    ge::Status Finalize() override;

    ge::Status OptimizeGraphPrepare(ge::ComputeGraph &graph) override;

    ge::Status OptimizeWholeGraph(ge::ComputeGraph &graph) override;

    ge::Status GetAttributes(ge::GraphOptimizerAttribute &attrs) const override;

    ge::Status OptimizeOriginalGraph(ge::ComputeGraph &graph) override;

    ge::Status OptimizeFusedGraph(ge::ComputeGraph &graph) override;

    ge::Status OptimizeGraphBeforeBuild(ge::ComputeGraph &graph) override;
};
}
}

#endif  // RTS_ENGINE_GRAPH_OPTIMIZER_RTS_FFTS_PLUS_GRAPH_OPTIMIZER_H
