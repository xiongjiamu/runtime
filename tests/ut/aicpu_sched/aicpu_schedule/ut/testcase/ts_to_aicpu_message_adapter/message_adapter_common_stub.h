/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MESSAGE_ADAPTER_COMMON_STUB_H
#define MESSAGE_ADAPTER_COMMON_STUB_H
#include <functional>
#include <dlfcn.h>
#include <iostream>
#include <memory>
#include <map>
#include <thread>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sstream>
#include <dlfcn.h>
#include "gtest/gtest.h"
#include "aicpusd_worker.h"
#include "aicpu_event_struct.h"
#include "aicpu_pulse.h"
#include "aicpusd_info.h"
#include "aicpusd_cust_so_manager.h"
#include "profiling_adp.h"
#include "aicpusd_resource_manager.h"
#include "aicpusd_feature_ctrl.h"
#include "aicpusd_resource_limit.h"
#include "mockcpp/mockcpp.hpp"
#include "aicpusd_interface.h"
#include "aicpusd_status.h"
#include "task_queue.h"
#include "tdt_server.h"
#include "aicpusd_model_execute.h"
#include "adump/ide_daemon_api.h"
#include "aicpu_task_struct.h"
#include "ascend_hal.h"
#include "aicpu_context.h"
#include "dynamic_sched.pb.h"
#include "ProcMgrSysOperatorAgent.h"
#include "aicpusd_util.h"
#include "aicpusd_mc2_maintenance_thread_api.h"
#include "aicpusd_message_queue.h"
#define private public
#define protected public
#include "aicpusd_profiler.h"
#include "aicpusd_args_parser.h"
#include "aicpusd_cust_dump_process.h"
#include "aicpu_prof.h"
#include "aicpusd_args_parser.h"
#include "aicpusd_message_queue.h"
#include "aicpu_mc2_maintenance_thread.h"
#include "aicpusd_mc2_maintenance_thread.h"
#include "aicpusd_monitor.h"
#include "aicpusd_interface_process.h"
#include "aicpusd_event_process.h"
#include "aicpusd_queue_event_process.h"
#include "aicpu_sharder.h"
#include "dump_task.h"
#include "aicpusd_task_queue.h"
#include "aicpu_engine.h"
#include "aicpusd_so_manager.h"
#include "aicpusd_send_platform_Info_to_custom.h"
#include "aicpusd_model_err_process.h"
#include "aicpusd_sqe_adapter.h"
#include "aicpusd_event_manager.h"
#include "aicpusd_drv_manager.h"
#include "aicpusd_msg_send.h"
#include "aicpusd_threads_process.h"
#include "ts_msg_adapter.h"
#include "ts_aicpu_sqe_adapter.h"
#include "ts_aicpu_msg_info_adapter.h"
#include "ts_msg_adapter_factory.h"
#include "securec.h"
#undef private
#undef protected

using namespace AicpuSchedule;
using namespace aicpu;
inline TsAicpuMsgInfo expMsg_;
inline TsAicpuSqe expSqe_;
inline bool g_halTsDevRecordCalled = false;
inline uint32_t g_halTsDevRecordDevId = 0;
inline uint32_t g_halTsDevRecordTsId = 0;
inline uint32_t g_halTsDevRecordType = 0;
inline uint32_t g_halTsDevRecordId = 0;
constexpr int32_t MAX_MSG_LEN = 128;

inline void PrintMsgInfoTiemoutBytes(const char *name, const TsAicpuMsgInfo &msg)
{
    std::cout << name << " raw:";
    const auto *bytes = reinterpret_cast<const unsigned char *>(&msg);
    for (size_t i = 0; i < sizeof(TsAicpuMsgInfo); ++i) {
        if ((i % 16U) == 0U) {
            std::cout << "\n  [" << i << "]";
        }
        std::cout << " " << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<uint32_t>(bytes[i]);
    }
    std::cout << std::dec << std::setfill(' ') << std::endl;
}

inline void PrintMsgInfoTiemoutFields(const char *name, const TsAicpuMsgInfo &msg)
{
    std::cout << name
              << " pid=" << msg.pid
              << " cmd_type=" << static_cast<uint32_t>(msg.cmd_type)
              << " vf_id=" << static_cast<uint32_t>(msg.vf_id)
              << " tid=" << static_cast<uint32_t>(msg.tid)
              << " ts_id=" << static_cast<uint32_t>(msg.ts_id)
              << std::endl;
    std::cout << name
              << ".u.aicpu_resp"
              << " task_id=" << msg.u.aicpu_resp.task_id
              << " result_code=" << msg.u.aicpu_resp.result_code
              << " stream_id=" << msg.u.aicpu_resp.stream_id
              << " reserved=" << static_cast<uint32_t>(msg.u.aicpu_resp.reserved)
              << std::endl;
}
// tsDevSendMsgAsync
inline int32_t SqetsDevSendMsgAsyncStub(unsigned int devId, unsigned int tsId, char *msg, unsigned int msgLen, unsigned handleId)
{
    TsAicpuSqe *ctrlMsg = reinterpret_cast<TsAicpuSqe *>(msg);
    EXPECT_EQ(std::memcmp(ctrlMsg, &expSqe_, sizeof(TsAicpuSqe)), 0);
    return AICPU_SCHEDULE_OK;
}

inline int32_t MsgInfotsDevSendMsgAsyncStub(unsigned int devId, unsigned int tsId, char *msg, unsigned int msgLen, unsigned handleId)
{
    TsAicpuMsgInfo *ctrlMsg = reinterpret_cast<TsAicpuMsgInfo *>(msg);
    if ((ctrlMsg->cmd_type == TS_AICPU_TIMEOUT_CONFIG) &&
        (std::memcmp(ctrlMsg, &expMsg_, sizeof(TsAicpuMsgInfo)) != 0)) {
        PrintMsgInfoTiemoutFields("actual", *ctrlMsg);
        PrintMsgInfoTiemoutFields("expect", expMsg_);
        PrintMsgInfoTiemoutBytes("actual", *ctrlMsg);
        PrintMsgInfoTiemoutBytes("expect", expMsg_);
    }
    EXPECT_EQ(std::memcmp(ctrlMsg, &expMsg_, sizeof(TsAicpuMsgInfo)), 0);
    return AICPU_SCHEDULE_OK;
}

inline int32_t SqeRecordTsDevSendMsgAsyncStub(unsigned int devId, unsigned int tsId, char *msg,
    unsigned int msgLen, unsigned handleId)
{
    TsAicpuSqe *ctrlMsg = reinterpret_cast<TsAicpuSqe *>(msg);
    EXPECT_EQ(ctrlMsg->pid, expSqe_.pid);
    EXPECT_EQ(ctrlMsg->vf_id, expSqe_.vf_id);
    EXPECT_EQ(ctrlMsg->tid, expSqe_.tid);
    EXPECT_EQ(ctrlMsg->ts_id, expSqe_.ts_id);
    EXPECT_EQ(ctrlMsg->cmd_type, expSqe_.cmd_type);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.record_type, expSqe_.u.aicpu_record.record_type);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.record_id, expSqe_.u.aicpu_record.record_id);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.fault_task_id, expSqe_.u.aicpu_record.fault_task_id);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.fault_stream_id, expSqe_.u.aicpu_record.fault_stream_id);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.ret_code, expSqe_.u.aicpu_record.ret_code);
    return AICPU_SCHEDULE_OK;
}

inline int32_t MsgInfoRecordTsDevSendMsgAsyncStub(unsigned int devId, unsigned int tsId, char *msg,
    unsigned int msgLen, unsigned handleId)
{
    TsAicpuMsgInfo *ctrlMsg = reinterpret_cast<TsAicpuMsgInfo *>(msg);
    EXPECT_EQ(ctrlMsg->pid, expMsg_.pid);
    EXPECT_EQ(ctrlMsg->vf_id, expMsg_.vf_id);
    EXPECT_EQ(ctrlMsg->tid, expMsg_.tid);
    EXPECT_EQ(ctrlMsg->ts_id, expMsg_.ts_id);
    EXPECT_EQ(ctrlMsg->cmd_type, expMsg_.cmd_type);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.record_type, expMsg_.u.aicpu_record.record_type);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.record_id, expMsg_.u.aicpu_record.record_id);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.fault_task_id, expMsg_.u.aicpu_record.fault_task_id);
    EXPECT_EQ(ctrlMsg->u.aicpu_record.ret_code, expMsg_.u.aicpu_record.ret_code);
    return AICPU_SCHEDULE_OK;
}

// halEschedAckEvent

inline int32_t SqehalEschedAckEventStub(uint32_t devId, EVENT_ID eventId, uint32_t subeventId, char *msg, uint32_t msgLen)
{
    hwts_response_t *hwtsResp = reinterpret_cast<hwts_response_t *>(msg);
    TsAicpuSqe *ctrlMsg = reinterpret_cast<TsAicpuSqe *>(hwtsResp->msg);
    EXPECT_EQ(std::memcmp(ctrlMsg, &expSqe_, sizeof(TsAicpuSqe)), 0);
    return AICPU_SCHEDULE_OK;
}

inline int32_t MsgInfohalEschedAckEventStub(uint32_t devId, EVENT_ID eventId, uint32_t subeventId, char *msg, uint32_t msgLen)
{
    hwts_response_t *hwtsResp = reinterpret_cast<hwts_response_t *>(msg);
    TsAicpuMsgInfo *ctrlMsg = reinterpret_cast<TsAicpuMsgInfo *>(hwtsResp->msg);
    EXPECT_EQ(std::memcmp(ctrlMsg, &expMsg_, sizeof(TsAicpuMsgInfo)), 0);
    return AICPU_SCHEDULE_OK;
}

inline int32_t HalTsDevRecordStub(uint32_t devId, uint32_t tsId, uint32_t recordType, uint32_t recordId)
{
    g_halTsDevRecordCalled = true;
    g_halTsDevRecordDevId = devId;
    g_halTsDevRecordTsId = tsId;
    g_halTsDevRecordType = recordType;
    g_halTsDevRecordId = recordId;
    return AICPU_SCHEDULE_OK;
}

inline void ClearMsgAndSqe() 
{
    memset_s(&expSqe_, sizeof(expSqe_), 0, sizeof(expSqe_));
    memset_s(&expMsg_, sizeof(expMsg_), 0, sizeof(expMsg_));
    g_halTsDevRecordCalled = false;
    g_halTsDevRecordDevId = 0;
    g_halTsDevRecordTsId = 0;
    g_halTsDevRecordType = 0;
    g_halTsDevRecordId = 0;
}

#endif //MESSAGE_ADAPTER_COMMON_STUB_H
