/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_impl.hpp"
#include "runtime.hpp"
#include "context_manage.hpp"
#include "global_state_manager.hpp"

namespace cce {
namespace runtime {
rtError_t ApiImpl::SnapShotProcessLock()
{
    rtError_t error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_LOCK_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = GlobalStateManager::GetInstance().Locked();
    return error;
}

rtError_t ApiImpl::SnapShotProcessUnlock()
{
    rtError_t error = GlobalStateManager::GetInstance().Unlocked();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_UNLOCK_POST);
    return error;
}

rtError_t ApiImpl::SnapShotProcessBackup()
{
    rtError_t error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_BACKUP_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = ContextManage::SnapShotProcessBackup();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_BACKUP_POST);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    GlobalStateManager::GetInstance().SetCurrentState(RT_PROCESS_STATE_BACKED_UP);
    return RT_ERROR_NONE;
}

rtError_t ApiImpl::SnapShotProcessRestore()
{
    rtError_t error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_RESTORE_PRE);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = ContextManage::SnapShotProcessRestore();
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    error = Runtime::Instance()->SnapShotCallback(RT_SNAPSHOT_RESTORE_POST);
    COND_RETURN_WITH_NOLOG((error != RT_ERROR_NONE), error);
    GlobalStateManager::GetInstance().SetCurrentState(RT_PROCESS_STATE_LOCKED);
    return RT_ERROR_NONE;
}

rtError_t ApiImpl::SnapShotCallbackRegister(rtSnapShotStage stage, rtSnapShotCallBack callback, void *args)
{
    return Runtime::Instance()->SnapShotCallbackRegister(stage, callback, args);
}

rtError_t ApiImpl::SnapShotCallbackUnregister(rtSnapShotStage stage, rtSnapShotCallBack callback)
{
    return Runtime::Instance()->SnapShotCallbackUnregister(stage, callback);
}
}  // namespace runtime
}  // namespace cce
