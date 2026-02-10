/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TS_AICPU_SQE_ADAPTER_H
#define TS_AICPU_SQE_ADAPTER_H
#include "ts_msg_adapter.h"
namespace AicpuSchedule {
class TsAicpuSqeAdapter : public TsMsgAdapter {
public:
    TsAicpuSqeAdapter(const TsAicpuSqeAdapter&) = delete;
    TsAicpuSqeAdapter(TsAicpuSqeAdapter&&) = delete;
    TsAicpuSqeAdapter& operator=(const TsAicpuSqeAdapter&) = delete;
    TsAicpuSqeAdapter& operator=(TsAicpuSqeAdapter&&) = delete;
    ~TsAicpuSqeAdapter() = default;
    TsAicpuSqeAdapter(const TsAicpuSqe& sqe);
    TsAicpuSqeAdapter();

    // invaild parameter
    bool IsAdapterInvaildParameter() const overdide;

    // dump
    void GetAicpuDataDumpInfo(AicpuDataDumpInfo& info) overdide;
    void GetAicpuDumpFFTSPlusDataInfo(AicpuDumpFFTSPlusDataInfo& info) overdide;
    bool IsOpMappingDumpTaskInfoVaild(const AicpuOpMappingDumpTaskInfo& info) const overdide;
    void GetAicpuDumpTaskInfo(AicpuOpMappingDumpTaskInfo& opmappingInfo, AicpuDumpTaskInfo& dumpTaskInfo);
    void GetAicpuDataDumpInfoLoad(AicpuDataDumpInfoLoad& info) overdide;
    int32_t AicpuDumpResponseToTs(const int32_t ret) overdide;
    int32_t AicpuDataDumpLoadResponseToTs(const int32_t ret) overdide;

    // model operator
    void GetAicpuModelOperateInfo(AicpuModelOperateInfo& info) overdide;
    int32_t AicpuModelOperateResponseToTs(const int32_t ret, const uint32_t subEvent);
    void AicpuActiveStreamSetMsg(ActiveStreamInfo& info) overdide;

    // version set
    void GetAicpuMsgVersionInfo(AicpuMsgVersionInfo& info) overdide;
    int32_t AicpuMsgVersionResponseToTs(const int32_t ret) overdide;

    // task report
    void GetAicpuTaskReportInfo(AicpuTaskReportInfo& info) overdide;
    int32_t ErrorMsgResponseToTs(ErrMsgRspInfo& rspInfo) overdide;

    // pid notice
    int32_t AicpuNoticeTsPidResponse(const uint32_t deviceId) const overdide;

    // timeout
    void GetAicpuTimeOutConfigInfo(AicpuTimeOutConfigInfo& info) overdide;
    int32_t AicpuTimeOutConfigResponseToTs(const int32_t ret) overdide;

    // info load
    void GetAicpuInfoLoad(AicpuInfoLoad& info) overdide;
    int32_t AicpuInfoLoadResponseToTs(const int32_t ret) overdide;

    // err report
    void GetAicErrReportInfo(AicErrReportInfo& info) overdide;

    // record
    int32_t AicpuRecordResponseToTs(AicpuRecordInfo& info) overdide;
private:
    TsAicpuSqe aicpuSqe_;
    bool invalidSqe_;
};
} // namespace AicpuSchedule
#endif // TS_AICPU_SQE_ADAPTER_H