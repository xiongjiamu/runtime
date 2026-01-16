/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2021. All rights reserved.
 * Description: implement of broadcast strategy
 */
#include "strategy/broadcast_strategy.h"
#include "dgw_client.h"
#include "common/bqs_log.h"
#include "entity_manager.h"
#include "strategy/strategy_manager.h"

namespace dgw {
FsmStatus BroadcastStrategy::Search(const uint32_t groupId, const uint64_t transId, std::vector<EntityPtr> &selEntities,
    const uint32_t resIndex)
{
    const std::vector<EntityPtr> &entitiesInGroup = EntityManager::Instance(resIndex).GetEntitiesInGroup(groupId);
    if (entitiesInGroup.empty()) {
        DGW_LOG_ERROR("No entities in group, groupId:%u, transId:%lu", groupId, transId);
        return FsmStatus::FSM_FAILED;
    }
    selEntities.assign(entitiesInGroup.begin(), entitiesInGroup.end());
    return FsmStatus::FSM_SUCCESS;
}

REGISTER_STRATEGY(BROADCAST, BroadcastStrategy);
}