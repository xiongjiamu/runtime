/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: rts_ffts_plus_graph_optimizer.cc
 * Create: 2022-11-28
 */

#include "rts_ffts_plus_graph_optimizer.h"
#include "common/constant/constant.h"

using namespace ge;
namespace cce {
namespace runtime {

RtsFftsPlusGraphOptimizer::RtsFftsPlusGraphOptimizer()
{
}

RtsFftsPlusGraphOptimizer::~RtsFftsPlusGraphOptimizer()
{
}

ge::Status RtsFftsPlusGraphOptimizer::Initialize(const map<std::string, std::string> &options,
    ge::OptimizeUtility * const optimizeUtility)
{
    (void)options;
    (void)optimizeUtility;
    // do nothing
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::Finalize()
{
    // do nothing
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::OptimizeGraphPrepare(ComputeGraph& graph)
{
    (void)graph;
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::OptimizeWholeGraph(ComputeGraph &graph)
{
    (void)graph;
    // do nothing
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::GetAttributes(GraphOptimizerAttribute &attrs) const
{
    attrs.scope = ge::UNIT;
    attrs.engineName = RTS_FFTS_PLUS_ENGINE_NAME;
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::OptimizeOriginalGraph(ComputeGraph &graph)
{
    (void)graph;
    // do nothing
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::OptimizeFusedGraph(ComputeGraph &graph)
{
    (void)graph;
    // do nothing
    return SUCCESS;
}

ge::Status RtsFftsPlusGraphOptimizer::OptimizeGraphBeforeBuild(ComputeGraph &graph)
{
    (void)graph;
    // do nothing
    return SUCCESS;
}

}  // namespace runtime
}  // namespace cce
