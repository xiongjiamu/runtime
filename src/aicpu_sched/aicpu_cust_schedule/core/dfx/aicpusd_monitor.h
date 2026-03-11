/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CORE_AICPUSD_MONITOR_H
#define CORE_AICPUSD_MONITOR_H

#include <atomic>
#include <mutex>
#include <functional>
#include <memory>
#include <thread>
#include <sstream>
#include <string>
#include <semaphore.h>
#include "aicpusd_status.h"
#include "aicpusd_common.h"

namespace AicpuSchedule {
    class TaskTimer {
    public:
        TaskTimer() : startTick_(0ULL), runFlag_(false),
                      eventStartCnt_(0UL), eventFinishCnt_(0UL), lastUnfinishedStamp_(0UL),
                      lastStreamId_(0U), lastTaskId_(0UL) {}
        TaskTimer(const uint64_t tick, const bool flag) :
            startTick_(tick), runFlag_(flag), eventStartCnt_(0UL), eventFinishCnt_(0UL), lastUnfinishedStamp_(0UL),
            lastStreamId_(0U), lastTaskId_(0UL) {}
        ~TaskTimer() = default;

        inline uint64_t GetStartTick() const
        {
            return startTick_.load();
        }

        inline void SetStartTick(const uint64_t tick)
        {
            startTick_ = tick;
        }

        inline bool GetRunFlag() const
        {
            return runFlag_.load();
        }

        inline void SetRunFlag(const bool flag)
        {
            runFlag_ = flag;
        }

        inline uint64_t GetEventStartCnt() const
        {
            return eventStartCnt_;
        }

        inline uint64_t GetEventFinishCnt() const
        {
            return eventFinishCnt_;
        }

        inline void UpdateEventFinishCnt()
        {
            eventFinishCnt_++;
            lastUnfinishedStamp_ = 0UL;
        }

        inline uint64_t GetLastUnfinishedStamp() const
        {
            return lastUnfinishedStamp_;
        }

        inline uint64_t GetLastStreamId() const
        {
            return lastStreamId_;
        }

        inline uint64_t GetLastTaskId() const
        {
            return lastTaskId_;
        }

        void UpdateEventStartCnt(const uint32_t streamId, const uint64_t taskId);
    private:
        std::atomic<uint64_t> startTick_;
        std::atomic<bool> runFlag_;
        uint64_t eventStartCnt_;
        uint64_t eventFinishCnt_;
        uint64_t lastUnfinishedStamp_;
        uint32_t lastStreamId_;
        uint64_t lastTaskId_;
    };

    struct TaskInfoForMonitor {
        uint64_t serialNo;
        uint64_t taskId;
        uint32_t streamId;
        bool isHwts;
        std::string DebugString() const
        {
            std::ostringstream oss;
            oss << "serialNo=" << serialNo
                << ", stream_id=" << streamId
                << ", task_id=" << taskId;
            return oss.str();
        }
    };

    class AicpuMonitor {
    public:
        static AicpuMonitor &GetInstance();

        int32_t InitAicpuMonitor(const uint32_t deviceId, const bool online);

        void SetTaskInfo(const uint64_t taskIndex, const TaskInfoForMonitor &taskInfo);
        void SetTaskStartTime(const uint64_t taskIndex);
        void SetTaskEndTime(const uint64_t taskIndex);
        void RecordEventStart(const uint64_t taskIndex, const uint32_t streamId, const uint64_t taskId);
        void RecordEventFinish(const uint64_t taskIndex);

        int32_t Run();

        void Stop();

        ~AicpuMonitor();
    private:
        AicpuMonitor();

        AicpuMonitor(const AicpuMonitor &) = delete;

        AicpuMonitor &operator=(const AicpuMonitor &) = delete;

        int32_t SetTaskTimeoutFlag();

        static void Work(AicpuMonitor *const monitor);

        void HandleTaskTimeout();

        void SendKillMsgToTsd() const;

        void EventStatistic() const;

        uint32_t deviceId_;
        bool taskTimeoutFlag_;
        std::unique_ptr<TaskInfoForMonitor[]> taskInfo_;

        // aicpu-cust-sd need too
        std::mutex mutex_;
        std::atomic<bool> done_;

        uint64_t taskTimeout_;
        uint64_t taskTimeoutTick_;
        std::unique_ptr<TaskTimer[]> taskTimer_;
        sem_t sem_;
        bool running_;
        uint32_t aicpuCoreNum_;
        bool online_;  // true when exist in process mode; false when exist in thread mode
    };
}
#endif // CORE_AICPUSD_MONITOR_H
