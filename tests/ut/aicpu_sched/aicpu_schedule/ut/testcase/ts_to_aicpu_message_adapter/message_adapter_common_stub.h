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
#include "aicpusd_sqe_adapter.h"
using namespace AicpuSchedule;
using namespace aicpu;
inline TsAicpuMsgInfo expMsg_;
inline TsAicpuSqe expSqe_;
constexpr uint32_t UINT32_MAX = 0xFFFFFFFF;
constexpr uint16_t UINT16_MAX = 0xFFFF;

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
    EXPECT_EQ(std::memcmp(ctrlMsg, &expMsg_, sizeof(TsAicpuMsgInfo)), 0);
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

inline void ClearMsgAndSqe() 
{
    memset(&expSqe_, 0, sizeof(expSqe_));
    memset(&expMsg_, 0, sizeof(expMsg_));
}

#endif //MESSAGE_ADAPTER_COMMON_STUB_H

