/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "inc/i_process_lifecycle.h"
#include "inc/i_communication_channel.h"
#include "inc/i_logger.h"
#include "tsd/status.h"

namespace tsd {

class ProcessLifecycleManager : public IProcessLifecycle {
public:
    ProcessLifecycleManager(std::shared_ptr<ICommunicationChannel> comm,
                         std::shared_ptr<ILogger> logger)
        : commChannel_(comm)
        , logger_(logger)
        , state_(ProcessState::UNKNOWN)
        , processInfo_() {
        if (logger_) {
            logger_->Info("ProcessLifecycleManager constructed for device");
        }
    }
    
    ~ProcessLifecycleManager() override {
        if (logger_) {
            logger_->Info("ProcessLifecycleManager destructed");
        }
    }
    
    TSD_StatusT Start(const ProcessStartInfo& info) override {
        if (logger_) {
            logger_->Info("ProcessLifecycleManager::Start called, startHccp=%d, startCp=%d, startQs=%d",
                     info.startHccp_, info.startCp_, info.startQs_);
        }
        
        std::lock_guard<std::mutex> lk(stateMutex_);
        
        if (state_ != ProcessState::STOPPED && state_ != ProcessState::ERROR) {
            logger_->Warn("Process is not in stopped state, current state=%d", 
                      static_cast<int>(state_));
            return TSD_INVALID_STATE;
        }
        
        state_ = ProcessState::STARTING;
        processInfo_.processName = "TSD_Process";
        processInfo_.startTime = GetCurrentTime();
        
        auto result = SendStartCommand(info);
        if (result != TSD_OK) {
            state_ = ProcessState::ERROR;
            return result;
        }
        
        state_ = ProcessState::RUNNING;
        return TSD_OK;
    }
    
    TSD_StatusT Stop(const ProcessStopInfo& info) override {
        if (logger_) {
            logger_->Info("ProcessLifecycleManager::Stop called, forceStop=%d, timeoutMs=%u",
                     info.forceStop_, info.timeoutMs_);
        }
        
        std::lock_guard<std::mutex> lk(stateMutex_);
        
        if (state_ == ProcessState::UNKNOWN || state_ == ProcessState::STOPPED) {
            logger_->Warn("Process is not in running state, current state=%d", 
                      static_cast<int>(state_));
            return TSD_INVALID_STATE;
        }
        
        state_ = ProcessState::STOPPING;
        
        auto result = SendStopCommand(info);
        if (result != TSD_OK) {
            state_ = ProcessState::ERROR;
            return result;
        }
        
        WaitProcessStop(info.timeoutMs_);
        
        state_ = ProcessState::STOPPED;
        processInfo_.processName = "";
        processInfo_.startTime = 0;
        return TSD_OK;
    }
    
    void Destroy() override {
        if (logger_) {
            logger_->Info("ProcessLifecycleManager::Destroy called");
        }
        
        std::lock_guard<std::mutex> lk(stateMutex_);
        
        if (state_ == ProcessState::RUNNING) {
            ProcessStopInfo info;
            info.forceStop = true;
            Stop(info);
        }
        
        state_ = ProcessState::UNKNOWN;
    }
    
    ProcessState GetState() const override {
        std::lock_guard<std::mutex> lk(stateMutex_);
        return state_;
    }
    
    bool IsHealthy() const override {
        std::lock_guard<std::mutex> lk(stateMutex_);
        return state_ == ProcessState::RUNNING;
    }
    
    ProcessInfo GetProcessInfo() const override {
        std::lock_guard<std::mutex> lk(stateMutex_);
        return processInfo_;
    }

private:
    TSD_StatusT SendStartCommand(const ProcessStartInfo& info) {
        if (!commChannel_ || !commChannel_->IsConnected()) {
            if (logger_) {
                logger_->Error("Communication channel not connected");
            }
            return TSD_COMMUNICATION_ERROR;
        }
        
        HDCMessage startMsg;
        startMsg.set_type(HDCMessage::TSD_START_PROC_REQ);
        startMsg.set_device_id(processInfo_.processId);
        startMsg.set_start_hccp(info.startHccp_);
        startMsg.set_start_cp(info.startCp_);
        startMsg.set_start_qs(info.startQs_);
        
        auto result = commChannel_->SendMessage(startMsg);
        if (result != TSD_OK) {
            if (logger_) {
                logger_->Error("Failed to send start command, result=%u", result);
            }
            return result;
        }
        
        return TSD_OK;
    }
    
    TSD_StatusT SendStopCommand(const ProcessStopInfo& info) {
        if (!commChannel_ || !commChannel_->IsConnected()) {
            if (logger_) {
                logger_->Error("Communication channel not connected");
            }
            return TSD_COMMUNICATION_ERROR;
        }
        
        HDCMessage stopMsg;
        stopMsg.set_type(HDCMessage::TSD_CLOSE_PROC_REQ);
        stopMsg.set_device_id(processInfo_.processId);
        stopMsg.set_force_stop(info.forceStop);
        
        auto result = commChannel_->SendMessage(stopMsg);
        if (result != TSD_OK) {
            if (logger_) {
                logger_->Error("Failed to send stop command, result=%u", result);
            }
            return result;
        }
        
        return TSD_OK;
    }
    
    void WaitProcessStop(uint32_t timeoutMs) {
        if (!commChannel_) {
            return;
        }
        
        HDCMessage waitMsg;
        waitMsg.set_type(HDCMessage::TSD_PROC_STOP_RSP);
        waitMsg.set_device_id(processInfo_.processId);
        
        auto startTime = std::chrono::steady_clock::now();
        uint32_t elapsed = 0;
        
        while (elapsed < timeoutMs) {
            auto result = commChannel_->ReceiveMessage(waitMsg, 1000);
            if (result == TSD_OK && 
                waitMsg.type() == HDCMessage::TSD_PROC_STOP_RSP) {
                if (logger_) {
                    logger_->Info("Received stop response for process %d", processInfo_.processId);
                }
                return;
            }
            
            elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - startTime).count();
            
            if (logger_) {
                logger_->Debug("Waiting for process stop response, elapsed=%u ms", elapsed);
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        if (logger_) {
            logger_->Warn("Timeout waiting for process stop response");
        }
    }
    
    uint64_t GetCurrentTime() {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count();
    }
    
    std::mutex stateMutex_;
};

} // namespace tsd