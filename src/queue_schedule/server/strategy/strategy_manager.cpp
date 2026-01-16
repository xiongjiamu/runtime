/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2021. All rights reserved.
 * Description: implement of group strategy manager
 */
#include "strategy_manager.h"
#include "common/bqs_log.h"

namespace dgw {
namespace {
    const std::string UNKNOWN_POLICY = "";
}
StrategyManager &StrategyManager::GetInstance()
{
    static StrategyManager instance;
    return instance;
}

void StrategyManager::RegisterStrategy(const bqs::GroupPolicy policy,
                                       Strategy * strategy,
                                       const char_t * const strategyDesc)
{
    // Overwrite old when repeating
    strategy_[policy] = strategy;
    strategyDesc_[policy] = strategyDesc;
}

Strategy *StrategyManager::GetStrategy(const bqs::GroupPolicy policy) const
{
    const auto iter = strategy_.find(policy);
    if (iter != strategy_.end()) {
        return iter->second;
    }
    DGW_LOG_ERROR("[FSM] Failed policy:%d.", static_cast<int32_t>(policy));
    return nullptr;
}

const std::string &StrategyManager::GetStrategyDesc(const bqs::GroupPolicy policy) const
{
    const auto iter = strategyDesc_.find(policy);
    if (iter != strategyDesc_.end()) {
        return iter->second;
    }
    DGW_LOG_ERROR("[FSM] Failed policy:%d.", static_cast<int32_t>(policy));
    return UNKNOWN_POLICY;
}
}  // namespace dgw