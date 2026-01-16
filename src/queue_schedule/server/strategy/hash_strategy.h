/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2021. All rights reserved.
 * Description: hash strategy
 */

#ifndef DGW_HASH_STRATEGY_H
#define DGW_HASH_STRATEGY_H

#include "strategy/strategy.h"

namespace dgw {
class HashStrategy : public Strategy {
public:
    explicit HashStrategy() = default;
    ~HashStrategy() override = default;
public:
    /**
     * hash search strategy
     * @param groupId group id
     * @param transId transaction id
     * @param selEntities selected entities from group
     * @return FSM_SUCCESS: success, other: failed
     */
    FsmStatus Search(const uint32_t groupId, const uint64_t transId, std::vector<EntityPtr> &selEntities,
        const uint32_t resIndex) override;
};
}
#endif