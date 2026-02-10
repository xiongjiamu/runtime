/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ts_aicpu_sqe_adapter.h"
#include "aicpusd_event_manager.h"
#include "aicpusd_event_process.h"
#include "aicpusd_msg_send.h"
#include "dump_task.h"
namespace AicpuSchedule {
TsAicpuSqeAdapter::TsAicpuSqeAdapter(const TsAicpuSqe& sqe)
    : TsMsgAdapter(sqe.pid, sqe.cmd_type, sqe.vf_id, sqe.tid, sqe.ts_id), aicpuSqe_(sqe), invalidSqe_(false)
{
    aicpusd_info("TsAicpuSqeAdapter initialization by TsAicpuSqe.");
}

TsAicpuSqeAdapter::TsAicpuSqeAdapter() : TsMsgAdapter(), aicpuSqe_({}), invalidSqe_(true)
{
    aicpusd_info("TsAicpuSqeAdapter not use TsAicpuSqe initialization, sqe is invalid.");
}

bool TsAicpuSqeAdapter::IsAdapterInvaildParameter() const
{
    return invalidSqe_;
}

void TsAicpuSqeAdapter::GetAicpuDataDumpInfo(AicpuDataDumpInfo& info)
{
    TsToAicpuDataDump tmpInfo = aicpuSqe_.u.ts_to_aicpu_datadump;
    aicpusd_info(
        "Data dump info: model_id[%u], stream_id[%u], task_id[%u], stream_id1[%u], task_id1[%u],"
        "ack_stream_id[%u], ack_task_id[%u].",
        tmpInfo.model_id, tmpInfo.stream_id, tmpInfo.task_id, tmpInfo.stream_id1, tmpInfo.task_id1,
        tmpInfo.ack_stream_id, tmpInfo.ack_task_id);
    info.dump_task_id = tmpInfo.task_id;
    info.dump_stream_id = tmpInfo.stream_id;
    info.debug_dump_task_id = tmpInfo.task_id1;
    info.debug_dump_stream_id = tmpInfo.stream_id1;
    info.is_model = (tmpInfo.model_id != INVALID_VALUE16);
    info.is_debug = ((tmpInfo.task_id1 != INVALID_VALUE16) && (tmpInfo.stream_id1 != INVALID_VALUE16));
    info.file_name_stream_id = info.is_debug ? tmpInfo.stream_id1 : tmpInfo.stream_id;
    info.file_name_task_id = info.is_debug ? tmpInfo.task_id1 : tmpInfo.task_id;
}

void TsAicpuSqeAdapter::GetAicpuDumpFFTSPlusDataInfo(AicpuDumpFFTSPlusDataInfo& info)
{
    aicpusd_info("Get aicpu dump FFTSPlus data Info.");
    info.i = aicpuSqe_.u.ts_to_aicpu_ffts_plus_datadump;
    return;
}

bool TsAicpuSqeAdapter::IsOpMappingDumpTaskInfoVaild(const AicpuOpMappingDumpTaskInfo& info) const
{
    bool isOutOfRange = (info.proto_info_task_id > INVALID_VALUE16) || (info.proto_info_stream_id > INVALID_VALUE16) ||
                        (info.stream_id > INVALID_VALUE16) || (info.task_id > INVALID_VALUE16);
    return !isOutOfRange;
}

void TsAicpuSqeAdapter::GetAicpuDumpTaskInfo(AicpuOpMappingDumpTaskInfo& opmappingInfo, AicpuDumpTaskInfo& dumpTaskInfo)
{
    opmappingInfo.proto_info_task_id &= 0xFFFF;
    aicpusd_info(
        "Dump data from proto: task id[%u], stream id[%u], form adapter: task id[%u], stream id[%u]",
        opmappingInfo.proto_info_task_id, opmappingInfo.proto_info_stream_id, opmappingInfo.task_id,
        opmappingInfo.stream_id);
    dumpTaskInfo.task_id =
        opmappingInfo.proto_info_task_id == INVALID_VALUE16 ? opmappingInfo.task_id : opmappingInfo.proto_info_task_id;
    dumpTaskInfo.stream_id = opmappingInfo.proto_info_stream_id == INVALID_VALUE16 ? opmappingInfo.stream_id :
                                                                                     opmappingInfo.proto_info_stream_id;
    dumpTaskInfo.context_id = INVALID_VALUE16;
    dumpTaskInfo.thread_id = INVALID_VALUE16;
}

void TsAicpuSqeAdapter::GetAicpuDataDumpInfoLoad(AicpuDataDumpInfoLoad& info)
{
    TsToAicpuDataDumpInfoLoad tmpinfo = aicpuSqe_.u.ts_to_aicpu_datadumploadinfo;
    aicpusd_info(
        "Get aicpu data dump load info: dumpinfoPtr[%p], length[%u], task_id[%u],stream_id[%u].", tmpinfo.dumpinfoPtr,
        tmpinfo.length, tmpinfo.task_id, tmpinfo.stream_id);
    info.dumpinfoPtr = tmpinfo.dumpinfoPtr;
    info.length = tmpinfo.length;
    info.task_id = tmpinfo.task_id;
    info.stream_id = tmpinfo.stream_id;
}

int32_t TsAicpuSqeAdapter::AicpuDumpResponseToTs(const int32_t ret)
{
    TsAicpuSqe aicpuSqe{};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = tid_;
    aicpuSqe.ts_id = tsId_;
    aicpuSqe.cmd_type = AICPU_DATADUMP_RESPONSE;
    aicpuSqe.u.aicpu_dump_resp.result_code = static_cast<uint16_t>(ret);
    aicpuSqe.u.aicpu_dump_resp.cmd_type = AICPU_DATADUMP_REPORT;
    uint32_t handleId = 0U;
    if (cmdType_ == AICPU_FFTS_PLUS_DATADUMP_REPORT) {
        aicpusd_info("Ffts plus dump response.");
        TsToAicpuFFTSPlusDataDump info = aicpuSqe_.u.ts_to_aicpu_ffts_plus_datadump;
        uint32_t ackStreamId = info.stream_id;
        uint32_t ackTaskId = info.task_id;
        if ((info.task_id1 != INVALID_VALUE16) && (info.stream_id1 != INVALID_VALUE16)) {
            ackStreamId = info.stream_id1;
            ackTaskId = info.task_id1;
        }
        aicpuSqe.u.aicpu_dump_resp.task_id = ackTaskId;
        aicpuSqe.u.aicpu_dump_resp.stream_id = ackStreamId;
        aicpuSqe.u.aicpu_dump_resp.reserved = info.reserved[0];
        handleId = info.model_id;
    } else {
        aicpuSqe.u.aicpu_dump_resp.task_id = aicpuSqe_.u.ts_to_aicpu_datadump.ack_task_id;
        aicpuSqe.u.aicpu_dump_resp.stream_id = aicpuSqe_.u.ts_to_aicpu_datadump.ack_stream_id;
        aicpuSqe.u.aicpu_dump_resp.reserved = aicpuSqe_.u.ts_to_aicpu_datadump.reserved[0];
        handleId = aicpuSqe_.u.ts_to_aicpu_datadump.model_id;
    }
    aicpusd_info(
        "Aicpu dump response info: cmd_type[%u], ret[%u], ack_stream_id[%u], ack_task_id[%u].", aicpuSqe.cmd_type, ret,
        aicpuSqe.u.aicpu_dump_resp.stream_id, aicpuSqe.u.aicpu_dump_resp.task_id);
    return ResponseToTs(aicpuSqe, handleId, AicpuDrvManager::GetInstance().GetDeviceId(), aicpuSqe.ts_id);
}

int32_t TsAicpuSqeAdapter::AicpuDataDumpLoadResponseToTs(const int32_t ret)
{
    TsAicpuSqe aicpuSqe{};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = tid_;
    aicpuSqe.ts_id = tsId_;
    aicpuSqe.cmd_type = AICPU_DATADUMP_RESPONSE;
    aicpuSqe.u.aicpu_dump_resp.result_code = static_cast<uint16_t>(ret);
    aicpuSqe.u.aicpu_dump_resp.cmd_type = AICPU_DATADUMP_LOADINFO;
    aicpuSqe.u.aicpu_dump_resp.task_id = aicpuSqe_.u.ts_to_aicpu_datadumploadinfo.task_id;
    aicpuSqe.u.aicpu_dump_resp.stream_id = aicpuSqe_.u.ts_to_aicpu_datadumploadinfo.stream_id;
    aicpuSqe.u.aicpu_dump_resp.reserved = STARS_DATADUMP_LOAD_INFO;
    aicpusd_info(
        "Aicpu data dump load response info: cmd_type[%u], ret[%u], streamid[%u], taskid[%u].", aicpuSqe.cmd_type, ret,
        aicpuSqe.u.aicpu_dump_resp.stream_id, aicpuSqe.u.aicpu_dump_resp.task_id);
    return ResponseToTs(aicpuSqe, 0U, AicpuDrvManager::GetInstance().GetDeviceId(), aicpuSqe.ts_id);
}

void TsAicpuSqeAdapter::GetAicpuModelOperateInfo(AicpuModelOperateInfo& info)
{
    TsAicpuModelOperate tmpInfo = aicpuSqe_.u.aicpu_model_operate;
    aicpusd_info("Aicpu model operator info: arg_ptr[%p], cmd_type[%u], model_id[%u], task_id[%u].",
        tmpInfo.arg_ptr,
        tmpInfo.cmd_type,
        tmpInfo.model_id,
        tmpInfo.task_id);
    info.arg_ptr = tmpInfo.arg_ptr;
    info.cmd_type = tmpInfo.cmd_type;
    info.model_id = tmpInfo.model_id;
    info.stream_id = tmpInfo.sq_id;  // sq_id in rts actually is stream id
    info.task_id = tmpInfo.task_id;
    info.reserved[0] = tmpInfo.reserved;
    return;
}

int32_t TsAicpuSqeAdapter::AicpuModelOperateResponseToTs(const int32_t ret, const uint32_t subEvent) 
{
    TsAicpuModelOperate tmpInfo = aicpuSqe_.u.aicpu_model_operate;
    TsAicpuSqe aicpuSqe = {};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.cmd_type = AICPU_MODEL_OPERATE_RESPONSE;
    aicpuSqe.vf_id = vfId_;
    aicpuSqe.tid = tid_;
    aicpuSqe.ts_id = tsId_;
    aicpuSqe.u.aicpu_model_operate_resp.cmd_type = AICPU_MODEL_OPERATE;
    aicpuSqe.u.aicpu_model_operate_resp.sub_cmd_type = tmpInfo.cmd_type;
    aicpuSqe.u.aicpu_model_operate_resp.model_id = tmpInfo.model_id;
    aicpuSqe.u.aicpu_model_operate_resp.result_code = static_cast<uint16_t>(ret);
    aicpuSqe.u.aicpu_model_operate_resp.task_id = tmpInfo.task_id;
    aicpuSqe.u.aicpu_model_operate_resp.sq_id = tmpInfo.sq_id;
    aicpusd_info("Aicpu model operate response info: cmd_type[%u], ret[%u]", cmdType_, ret);
    hwts_response_t hwtsResp = {};
    hwtsResp.result = static_cast<uint32_t>(ret);
    hwtsResp.status = (ret == AICPU_SCHEDULE_OK) ? static_cast<uint32_t>(TASK_SUCC) : static_cast<uint32_t>(TASK_FAIL);
    hwtsResp.msg = PtrToPtr<TsAicpuSqe, char_t>(&aicpuSqe);
    hwtsResp.len = static_cast<int32_t>(sizeof(TsAicpuSqe));
    return ResponseToTs(hwtsResp, AicpuDrvManager::GetInstance().GetDeviceId(), EVENT_TS_CTRL_MSG, subEvent);

}

void TsAicpuSqeAdapter::AicpuActiveStreamSetMsg(ActiveStreamInfo& info) 
{
    TsAicpuSqe aicpuSqe = {};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.cmd_type = AICPU_ACTIVE_STREAM;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = 0U;  // no need tid
    aicpuSqe.ts_id = info.ts_id;
    aicpuSqe.u.aicpu_active_stream.stream_id = info.stream_id;
    aicpuSqe.u.aicpu_active_stream.aicpu_stamp = info.aicpu_stamp;
    aicpusd_info("Active stream set sqe info: cmd_type[%u], stream id[%u], stamp[%u].",
        aicpuSqe.cmd_type,
        aicpuSqe.u.aicpu_active_stream.stream_id,
        aicpuSqe.u.aicpu_active_stream.aicpu_stamp);
    AicpuMsgSend::SetTsDevSendMsgAsync(info.device_id, info.ts_id, aicpuSqe, info.handle_id);
}

void TsAicpuSqeAdapter::GetAicpuMsgVersionInfo(AicpuMsgVersionInfo& info) 
{
    TsAicpuMsgVersion tmpInfo = aicpuSqe_.u.aicpu_msg_version;
    aicpusd_info("Get msg: magic num[%u], version[%hu].", tmpInfo.magic_num, tmpInfo.version);
    info.magic_num = tmpInfo.magic_num;
    info.version = tmpInfo.version;
}

int32_t TsAicpuSqeAdapter::AicpuMsgVersionResponseToTs(const int32_t ret) 
{
    TsAicpuMsgInfo msgInfo{};
    msgInfo.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    msgInfo.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    msgInfo.tid = tid_;
    msgInfo.ts_id = tsId_;
    msgInfo.cmd_type = cmdType_;
    msgInfo.u.aicpu_resp.result_code = static_cast<uint16_t>(ret);
    msgInfo.u.aicpu_resp.task_id = INVALID_VALUE32;
    aicpusd_info("Msg version response info: cmd_type[%u], ret code[%u], stream id[%u], task id[%u].",
        msgInfo.cmd_type,
        msgInfo.u.aicpu_resp.result_code,
        msgInfo.u.aicpu_resp.stream_id,
        msgInfo.u.aicpu_resp.task_id);
    return ResponseToTs(msgInfo, 0U, AicpuDrvManager::GetInstance().GetDeviceId(), msgInfo.ts_id);
}

void TsAicpuSqeAdapter::GetAicpuTaskReportInfo(AicpuTaskReportInfo& info) 
{
    TsToAicpuTaskReport tmpInfo = aicpuSqe_.u.ts_to_aicpu_task_report;
    aicpusd_info("Get aicpu sqe task report info: task_id[%u], model_id[%u], result_code[%u], stream_id[%u]",
        tmpInfo.task_id,
        tmpInfo.model_id,
        tmpInfo.result_code,
        tmpInfo.stream_id);
    info.task_id = tmpInfo.task_id;
    info.model_id = tmpInfo.model_id;
    info.result_code = tmpInfo.result_code;
    info.stream_id = tmpInfo.stream_id;
}
int32_t TsAicpuSqeAdapter::ErrorMsgResponseToTs(ErrMsgRspInfo& rspInfo) 
{
    TsAicpuSqe aicpuSqe{};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.cmd_type = AICPU_ERR_MSG_REPORT;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = 0U;  // no need tid
    aicpuSqe.ts_id = static_cast<uint8_t>(rspInfo.ts_id);
    aicpuSqe.u.aicpu_err_msg_report.result_code = rspInfo.err_code;
    aicpuSqe.u.aicpu_err_msg_report.stream_id = static_cast<uint16_t>(rspInfo.stream_id);
    aicpuSqe.u.aicpu_err_msg_report.task_id = static_cast<uint16_t>(rspInfo.task_id);
    aicpuSqe.u.aicpu_err_msg_report.offset = static_cast<uint16_t>(rspInfo.offset);
    aicpusd_info("Error msg response info: cmd_type[%u], result_code[%u], rsp stream id[%u], rsp task id[%u]",
        aicpuSqe.cmd_type,
        rspInfo.err_code,
        rspInfo.stream_id,
        rspInfo.task_id);
    return ResponseToTs(aicpuSqe, rspInfo.model_id, AicpuDrvManager::GetInstance().GetDeviceId(), aicpuSqe.ts_id);
}

int32_t TsAicpuSqeAdapter::AicpuNoticeTsPidResponse(const uint32_t deviceId) const 
{
    aicpusd_info("Aicpu notice ts pid response.");
    TsAicpuSqe aicpuSqe = {};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());  // host pid
    aicpuSqe.cmd_type = AICPU_NOTICE_TS_PID;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    return ResponseToTs(aicpuSqe, 0U, deviceId, 0U);
}

void TsAicpuSqeAdapter::GetAicpuTimeOutConfigInfo(AicpuTimeOutConfigInfo& info) 
{
    aicpusd_info("Get aicpu timeout config Info.");
    info.i = aicpuSqe_.u.ts_to_aicpu_timeout_cfg;
    return;
}

int32_t TsAicpuSqeAdapter::AicpuTimeOutConfigResponseToTs(const int32_t ret) 
{
    TsAicpuSqe aicpuSqe{};
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.cmd_type = AICPU_TIMEOUT_CONFIG_RESPONSE;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = tid_;
    aicpuSqe.ts_id = tsId_;
    aicpuSqe.u.aicpu_timeout_cfg_resp.result = ret;
    aicpusd_info("Aicpu time out config response info: cmd_type[%u], ret[%u].", aicpuSqe.cmd_type, ret);
    return ResponseToTs(aicpuSqe, 0U, AicpuDrvManager::GetInstance().GetDeviceId(), aicpuSqe.ts_id);
}

void TsAicpuSqeAdapter::GetAicpuInfoLoad(AicpuInfoLoad& info) 
{
    TsToAicpuInfoLoad tmpinfo = aicpuSqe_.u.ts_to_aicpu_info;
    aicpusd_info("Get aicpu info: aicpuInfoPtr[%p], length[%u], stream_id[%u], task_id[%u]",
        tmpinfo.aicpuInfoPtr,
        tmpinfo.length,
        tmpinfo.stream_id,
        tmpinfo.task_id);
    info.aicpuInfoPtr = tmpinfo.aicpuInfoPtr;
    info.length = tmpinfo.length;
    info.stream_id = tmpinfo.stream_id;
    info.task_id = tmpinfo.task_id;
}

int32_t TsAicpuSqeAdapter::AicpuInfoLoadResponseToTs(const int32_t ret) 
{
    TsAicpuSqe aicpuSqe{};
    TsToAicpuInfoLoad tmpInfo = aicpuSqe_.u.ts_to_aicpu_info;
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.tid = tid_;
    aicpuSqe.ts_id = tsId_;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.cmd_type = AICPU_INFO_LOAD_RESPONSE;
    aicpuSqe.u.aicpu_resp.cmd_type = AICPU_INFO_LOAD;
    aicpuSqe.u.aicpu_resp.task_id = tmpInfo.task_id;
    aicpuSqe.u.aicpu_resp.result_code = static_cast<uint16_t>(ret);
    aicpuSqe.u.aicpu_resp.stream_id = tmpInfo.stream_id;
    aicpusd_info("Aicpu load info response info: cmd_type[%u], ret[%u], stream id[%u], task id[%u].",
        aicpuSqe.cmd_type,
        ret,
        tmpInfo.stream_id,
        tmpInfo.task_id);
    return ResponseToTs(aicpuSqe, 0U, AicpuDrvManager::GetInstance().GetDeviceId(), aicpuSqe.ts_id);
}

void TsAicpuSqeAdapter::GetAicErrReportInfo(AicErrReportInfo& info) 
{
    aicpusd_info("Info is aic error.");
    info.u.aicError = aicpuSqe_.u.ts_to_aicpu_aic_err_report;
    return;
}

int32_t TsAicpuSqeAdapter::AicpuRecordResponseToTs(AicpuRecordInfo& info) 
{
    TsAicpuSqe aicpuSqe;
    aicpuSqe.pid = static_cast<uint32_t>(AicpuDrvManager::GetInstance().GetHostPid());
    aicpuSqe.cmd_type = AICPU_RECORD;
    aicpuSqe.vf_id = static_cast<uint8_t>(AicpuDrvManager::GetInstance().GetVfId());
    aicpuSqe.tid = 0U;  // notify is no need tid
    aicpuSqe.ts_id = info.ts_id;
    aicpuSqe.u.aicpu_record.record_type = info.record_type;
    aicpuSqe.u.aicpu_record.record_id = info.record_id;
    aicpuSqe.u.aicpu_record.fault_task_id = info.fault_task_id;
    aicpuSqe.u.aicpu_record.fault_stream_id = info.fault_stream_id;
    aicpuSqe.u.aicpu_record.ret_code = info.ret_code;
    const bool retSucc = info.ret_code == 0U ? true : false;
    aicpusd_info("Record response to ts : pid[%u], cmd type[%u], vf_id[%u], tid[%u], ts_id[%u], record type[%u], "
                 "record_id[%u], fault_task_id[%u], fault_stream_id[%u], ret[%u]",
        aicpuSqe.pid,
        aicpuSqe.cmd_type,
        aicpuSqe.vf_id,
        aicpuSqe.tid,
        aicpuSqe.ts_id,
        aicpuSqe.u.aicpu_record.record_type,
        aicpuSqe.u.aicpu_record.record_id,
        aicpuSqe.u.aicpu_record.fault_task_id,
        aicpuSqe.u.aicpu_record.fault_stream_id,
        aicpuSqe.u.aicpu_record.ret_code);
    if (!retSucc) {
        return ResponseToTs(aicpuSqe, 0U, info.dev_id, info.ts_id);
    }
    aicpusd_info("Use hal ts dev record response.");
    int32_t ret = halTsDevRecord(info.dev_id, info.ts_id, static_cast<uint32_t>(info.record_type), info.record_id);
    if (ret != static_cast<uint32_t>(DRV_ERROR_NONE)) {
        aicpusd_err(
            "Send event notify to ts failed, sendRet=%d, notifyId=%u, retVal=%d.", ret, info.record_id, info.ret_code);
        return AICPU_SCHEDULE_ERROR_FROM_DRV;
    }
    return AICPU_SCHEDULE_OK;
}
} // namespace AicpuSchedule
