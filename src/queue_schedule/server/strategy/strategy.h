/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2021. All rights reserved.
 * Description: strategy for group data transfer
 */

#ifndef DGW_STRATEGY_H
#define DGW_STRATEGY_H

#include <vector>
#include "fsm/state_define.h"

namespace dgw {
class Strategy {
public:
    explicit Strategy() = default;
    virtual ~Strategy() = default;

public:
    /**
     * search strategy
     * @param groupId group id
     * @param transId transaction id
     * @param selEntities selected entities from group
     * @return FSM_SUCCESS: success, other: failed
     */
    virtual FsmStatus Search(const uint32_t groupId, const uint64_t transId,
                             std::vector<EntityPtr> &selEntities, const uint32_t resIndex) = 0;

private:
    Strategy(const Strategy &) = delete;
    Strategy(const Strategy &&) = delete;
    Strategy &operator = (const Strategy &) = delete;
    Strategy &operator = (Strategy &&) = delete;
};
}

#endif