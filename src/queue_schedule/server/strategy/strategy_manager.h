/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2021. All rights reserved.
 * Description: strategy manager define
 */

#ifndef DGW_STRATEGY_MANAGER_H
#define DGW_STRATEGY_MANAGER_H

#include <map>
#include "common/type_def.h"
#include "dgw_client.h"
#include "strategy.h"

namespace dgw {

class StrategyManager {
public:
    explicit StrategyManager() = default;
    ~StrategyManager() = default;

    StrategyManager(const StrategyManager &) = delete;
    StrategyManager(const StrategyManager &&) = delete;
    StrategyManager &operator = (const StrategyManager &) = delete;
    StrategyManager &operator = (StrategyManager &&) = delete;

public:
    static StrategyManager &GetInstance();
    void RegisterStrategy(const bqs::GroupPolicy policy,
                          Strategy*  strategy,
                          const char_t * const strategyDesc);
    Strategy *GetStrategy(const bqs::GroupPolicy policy) const;
    const std::string &GetStrategyDesc(const bqs::GroupPolicy policy) const;

private:
    std::map<bqs::GroupPolicy, Strategy*> strategy_;
    std::map<bqs::GroupPolicy, std::string> strategyDesc_;
};

// strategy register
class StrategyRegister {
public:
    StrategyRegister(const bqs::GroupPolicy policy, Strategy * strategy, const char_t * const strategyDesc)
    {
        StrategyManager::GetInstance().RegisterStrategy(policy, strategy, strategyDesc);
    }

    ~StrategyRegister() = default;
    StrategyRegister(const StrategyRegister &) = delete;
    StrategyRegister(const StrategyRegister &&) = delete;
    StrategyRegister &operator = (const StrategyRegister &) = delete;
    StrategyRegister &operator = (StrategyRegister &&) = delete;
};

#define REGISTER_STRATEGY(policy, strategy)       \
    strategy g_##strategy;                        \
    StrategyRegister g_##strategy##_register(bqs::GroupPolicy::policy, &g_##strategy, #policy)
}
#endif