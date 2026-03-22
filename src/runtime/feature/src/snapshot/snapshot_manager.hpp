/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_SNAPSHOT_MANAGER_HPP
#define CCE_RUNTIME_SNAPSHOT_MANAGER_HPP

#include <map>
#include <list>
#include <mutex>
#include "base.hpp"
#include "rts_snapshot.h"

namespace cce {
namespace runtime {

struct SnapshotCallBackInfo {
    rtSnapShotCallBack callback;
    void *args;
};

class SnapshotManager {
public:
    static SnapshotManager &GetInstance();

    rtError_t SnapShotCallbackRegister(const rtSnapShotStage stage, rtSnapShotCallBack callback, void *args);
    rtError_t SnapShotCallbackUnregister(const rtSnapShotStage stage, rtSnapShotCallBack callback);
    rtError_t SnapShotCallback(const rtSnapShotStage stage);

private:
    SnapshotManager(const SnapshotManager &) = delete;
    SnapshotManager &operator=(const SnapshotManager &) = delete;
    SnapshotManager() = default;
    ~SnapshotManager() = default;

    std::mutex snapShotCallBackMapMutex_;
    std::map<rtSnapShotStage, std::list<SnapshotCallBackInfo>> snapShotCallBackMap_;
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_SNAPSHOT_MANAGER_HPP