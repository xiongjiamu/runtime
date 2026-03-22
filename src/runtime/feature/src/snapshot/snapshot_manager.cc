/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "snapshot_manager.hpp"
#include "runtime.hpp"
#include "base.hpp"
#include "error_message_manage.hpp"

namespace cce {
namespace runtime {

SnapshotManager& SnapshotManager::GetInstance()
{
    static SnapshotManager instance;
    return instance;
}

rtError_t SnapshotManager::SnapShotCallbackRegister(
    const rtSnapShotStage stage, rtSnapShotCallBack callback, void* args)
{
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(
        (stage < RT_SNAPSHOT_LOCK_PRE || stage > RT_SNAPSHOT_UNLOCK_POST), RT_ERROR_INVALID_VALUE, stage,
        "[0, " + std::to_string(RT_SNAPSHOT_UNLOCK_POST) + "]");
    NULL_PTR_RETURN_MSG_OUTER(callback, RT_ERROR_INVALID_VALUE);

    const std::unique_lock<std::mutex> snapShotMapLock(snapShotCallBackMapMutex_);
    std::list<SnapshotCallBackInfo>& callBackList = snapShotCallBackMap_[stage];

    const auto& callBackIter = std::find_if(
        callBackList.begin(), callBackList.end(),
        [callback](const SnapshotCallBackInfo& info) { return info.callback == callback; });

    if (callBackIter != callBackList.end()) {
        RT_LOG(
            RT_LOG_ERROR, "this callback function already registered for this stage, stage:%d, callback=%p.", stage,
            callback);
        return RT_ERROR_SNAPSHOT_REGISTER_CALLBACK_FAILED;
    }

    callBackList.push_back({callback, args});
    RT_LOG(RT_LOG_EVENT, "register snapshot callback finish, stage:%d, callback=%p.", stage, callback);
    return RT_ERROR_NONE;
}

rtError_t SnapshotManager::SnapShotCallbackUnregister(const rtSnapShotStage stage, rtSnapShotCallBack callback)
{
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(
        (stage < RT_SNAPSHOT_LOCK_PRE || stage > RT_SNAPSHOT_UNLOCK_POST), RT_ERROR_INVALID_VALUE, stage,
        "[0, " + std::to_string(RT_SNAPSHOT_UNLOCK_POST) + "]");
    NULL_PTR_RETURN_MSG_OUTER(callback, RT_ERROR_INVALID_VALUE);

    const std::unique_lock<std::mutex> snapShotMapLock(snapShotCallBackMapMutex_);
    if (snapShotCallBackMap_.find(stage) == snapShotCallBackMap_.end()) {
        RT_LOG(RT_LOG_ERROR, "no callback function was registered for this stage, stage:%d.", stage);
        return RT_ERROR_INVALID_VALUE;
    }

    std::list<SnapshotCallBackInfo>& callBackList = snapShotCallBackMap_[stage];
    const auto& callBackIter = std::find_if(
        callBackList.begin(), callBackList.end(),
        [callback](const SnapshotCallBackInfo& info) { return info.callback == callback; });

    if (callBackIter == callBackList.end()) {
        RT_LOG(
            RT_LOG_ERROR, "this callback function was not registered for this stage, stage:%d, callback=%p.", stage,
            callback);
        return RT_ERROR_INVALID_VALUE;
    }

    (void)callBackList.erase(callBackIter);
    RT_LOG(RT_LOG_EVENT, "unregister snapshot callback successfully, stage:%d, callback=%p.", stage, callback);
    return RT_ERROR_NONE;
}

rtError_t SnapshotManager::SnapShotCallback(const rtSnapShotStage stage)
{
    const std::unique_lock<std::mutex> SnapShotMapLock(snapShotCallBackMapMutex_);
    const auto& iter = snapShotCallBackMap_.find(stage);
    if (iter == snapShotCallBackMap_.end()) {
        RT_LOG(RT_LOG_INFO, "no callback function was registered for this stage, stage:%d.", stage);
        return RT_ERROR_NONE;
    }

    for (const auto& SnapshotCallBackInfo : iter->second) {
        if (SnapshotCallBackInfo.callback == nullptr) {
            continue;
        }

        for (int32_t devId = 0; devId < static_cast<int32_t>(RT_MAX_DEV_NUM); ++devId) {
            const Device* dev = Runtime::Instance()->GetDevice(devId, 0U);
            if (dev == nullptr) {
                continue;
            }

            uint32_t userDeviceId = 0U;
            rtError_t error = Runtime::Instance()->GetUserDevIdByDeviceId(static_cast<uint32_t>(devId), &userDeviceId);
            COND_RETURN_ERROR_MSG_INNER(
                error != RT_ERROR_NONE, error, "Get userDeviceId failed, error=%#x, drv devId=%u",
                static_cast<uint32_t>(error), devId);

            error = SnapshotCallBackInfo.callback(userDeviceId, SnapshotCallBackInfo.args);
            COND_RETURN_ERROR_MSG_INNER(
                error != RT_ERROR_NONE, RT_ERROR_SNAPSHOT_CALLBACK_FAILED,
                "snapshot call back func execution failed, drv devId=%d, user devId=%u, stage:%d, error=%#x", devId,
                userDeviceId, stage, static_cast<uint32_t>(error))
        }
    }
    return RT_ERROR_NONE;
}

} // namespace runtime
} // namespace cce