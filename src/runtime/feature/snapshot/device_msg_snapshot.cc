/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "device_msg_handler.hpp"
#include <sstream>
#include "runtime.hpp"
#include "task.hpp"
#include "stub_task.hpp"

namespace cce {
namespace runtime {
rtError_t DeviceStreamSnapshotHandler::HandleMsgInHostBuf(const char_t * const msgBuff, const uint32_t msgBuffSize)
{
    if ((msgBuffSize % sizeof(rtStreamSnapshot_t)) != 0U) {
        RT_LOG(RT_LOG_ERROR, "msgBuffSize=%u (bytes) is not an integer multiple of "
               "sizeof(rtStreamSnapshot_t)=%zu (bytes).", msgBuffSize, sizeof(rtStreamSnapshot_t));
        return RT_ERROR_INVALID_VALUE;
    }

    const auto streamSnapshots = RtPtrToPtr<const rtStreamSnapshot_t *, const char_t *>(msgBuff);
    const uint32_t streamSnapshotCount = msgBuffSize / static_cast<uint32_t>(sizeof(rtStreamSnapshot_t));
    const std::string snapshotMsg = GetActiveStreamSnapshot(streamSnapshots, streamSnapshotCount);
    MsgNotify(snapshotMsg.c_str(), static_cast<uint32_t>(snapshotMsg.length()));
    return RT_ERROR_NONE;
}

std::string DeviceStreamSnapshotHandler::GetActiveStreamSnapshot(const rtStreamSnapshot_t * const streamSnapshots,
                                                                 const uint32_t cnt) const
{
    std::ostringstream outStream;
    uint32_t realDeviceId = dev_->Id_();
    (void)Runtime::Instance()->GetUserDevIdByDeviceId(dev_->Id_(), &realDeviceId);
    outStream << "Device[" << realDeviceId << "] total running stream num=" << cnt << std::endl;
    for (uint32_t i = 0U; i < cnt; ++i) {
        auto &streamSnapshot = streamSnapshots[i];
        TaskInfo *tsk = GetTaskInfo(
            dev_, static_cast<uint32_t>(streamSnapshot.streamId), static_cast<uint32_t>(streamSnapshot.taskId));
        outStream << "\t"
                  << "[" << i << "] streamId=" << streamSnapshot.streamId << ", " << TaskIdCamelbackNaming() << "="
                  << streamSnapshot.taskId;
        if (tsk == nullptr) {
            outStream << ", no task info found in runtime." << std::endl;
            continue;
        }
        outStream << ", taskType=" << tsk->type;
        if (Runtime::Instance()->ChipIsHaveStars()) {
            outStream << ", sq_id=" << streamSnapshot.sqId << ", sq_fsm=" << streamSnapshot.sqFsm
                << ", acsq_id=" << streamSnapshot.acsqId << ", acsq_fsm=" << streamSnapshot.acsqFsm
                << ", is_swap_in=" << streamSnapshot.isSwapIn;
        }

        std::string taskTag = tsk->stream->GetTaskTag(tsk->id);
        if (taskTag.empty()) {
            outStream << ", no task tag is set." << std::endl;
            continue;
        }
        outStream << ", taskTag=" << taskTag << "." << std::endl;
    }
    return outStream.str();
}
}  // namespace runtime
}  // namespace cce
