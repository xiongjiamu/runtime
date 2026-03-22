/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api.hpp"
#include "api_c.h"
#include "rts/rts.h"
#include "global_state_manager.hpp"
#include "snapshot_manager.hpp"
#include "context_manage.hpp"

using namespace cce::runtime;

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

static rtError_t CheckSnapShotFeatureSupport()
{
    const Runtime* const rtInstance = Runtime::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(rtInstance);
    const rtChipType_t chipType = rtInstance->GetChipType();
    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RtOptionalFeatureType::RT_FEATURE_DFX_PROCESS_SNAPSHOT)) {
        RT_LOG(
            RT_LOG_WARNING, "chip type(%d) does not support, return.", static_cast<int32_t>(rtInstance->GetChipType()));
        return GetRtExtErrCodeAndSetGlobalErr(RT_ERROR_FEATURE_NOT_SUPPORT);
    }
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotProcessLock()
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    GlobalStateManager& stateManager = GlobalStateManager::GetInstance();
    std::unique_lock<std::mutex> lock(stateManager.GetStateMtx());
    rtProcessState state = stateManager.GetCurrentState();
    if (state != RT_PROCESS_STATE_RUNNING) {
        RT_LOG(
            RT_LOG_ERROR, "current state is not the running state, current state is %s",
            stateManager.StateToString(state));
        ERROR_RETURN_WITH_EXT_ERRCODE(RT_ERROR_SNAPSHOT_LOCK_FAILED);
    }
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_LOCK_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = stateManager.Locked();
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotProcessUnlock()
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    error = GlobalStateManager::GetInstance().Unlocked();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_UNLOCK_POST);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotProcessGetState(rtProcessState* state)
{
    const rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }
    PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(state, RT_ERROR_INVALID_VALUE);
    *state = GlobalStateManager::GetInstance().GetCurrentState();
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotProcessBackup()
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    GlobalStateManager& stateManager = GlobalStateManager::GetInstance();
    std::unique_lock<std::mutex> lock(stateManager.GetStateMtx());
    rtProcessState state = stateManager.GetCurrentState();
    if (state != RT_PROCESS_STATE_LOCKED) {
        RT_LOG(
            RT_LOG_ERROR, "current state is not the locked state, current state is %s",
            stateManager.StateToString(state));
        ERROR_RETURN_WITH_EXT_ERRCODE(RT_ERROR_SNAPSHOT_BACKUP_FAILED);
    }
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_BACKUP_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = ContextManage::SnapShotProcessBackup();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_BACKUP_POST);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    stateManager.SetCurrentState(RT_PROCESS_STATE_BACKED_UP);
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotProcessRestore()
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    GlobalStateManager& stateManager = GlobalStateManager::GetInstance();
    std::unique_lock<std::mutex> lock(stateManager.GetStateMtx());
    rtProcessState state = stateManager.GetCurrentState();
    if (state != RT_PROCESS_STATE_BACKED_UP) {
        RT_LOG(
            RT_LOG_ERROR, "current state is not the backed up state, current state is %s",
            stateManager.StateToString(state));
        ERROR_RETURN_WITH_EXT_ERRCODE(RT_ERROR_SNAPSHOT_RESTORE_FAILED);
    }
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_RESTORE_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = ContextManage::SnapShotProcessRestore();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = SnapshotManager::GetInstance().SnapShotCallback(RT_SNAPSHOT_RESTORE_POST);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    stateManager.SetCurrentState(RT_PROCESS_STATE_LOCKED);
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
rtError_t rtSnapShotCallbackRegister(rtSnapShotStage stage, rtSnapShotCallBack callback, void* args)
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    error = SnapshotManager::GetInstance().SnapShotCallbackRegister(stage, callback, args);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return RT_ERROR_NONE;
}

VISIBILITY_DEFAULT
RTS_API rtError_t rtSnapShotCallbackUnregister(rtSnapShotStage stage, rtSnapShotCallBack callback)
{
    rtError_t error = CheckSnapShotFeatureSupport();
    if (error != RT_ERROR_NONE) {
        return error;
    }

    error = SnapshotManager::GetInstance().SnapShotCallbackUnregister(stage, callback);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return RT_ERROR_NONE;
}

#ifdef __cplusplus
}
#endif // __cplusplus
