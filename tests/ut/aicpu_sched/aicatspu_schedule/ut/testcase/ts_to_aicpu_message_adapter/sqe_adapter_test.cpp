/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "message_adapter_common_stub.h"
#include "ts_aicatspu_sqe_adapter.h"

using namespace AicpuSchedule;
using namespace aicpu;

class TsAicpuSqeAdapterTEST : public ::testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "TsAicpuSqeAdapterTEST SetUpTestCase" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "TsAicpuSqeAdapterTEST TearDownTestCase" << std::endl;
    }

    virtual void SetUp()
    {
        std::cout << "TsAicpuSqeAdapterTEST SetUP" << std::endl;
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
        std::cout << "TsAicpuSqeAdapterTEST TearDown" << std::endl;
    }
};

TEST_F(TsAicpuSqeAdapterTEST, ConstructorWithSqe)
{
    TsAicpuSqe sqe = {};
    sqe.pid = 1;
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    sqe.vf_id = 2;
    sqe.tid = 3;
    sqe.ts_id = 4;
    
    TsAicpuSqeAdapter adapter(sqe);
    EXPECT_EQ(adapter.pid_, 1);
    EXPECT_EQ(adapter.cmdType_, AICPU_MODEL_OPERATE);
    EXPECT_EQ(adapter.vfId_, 2);
    EXPECT_EQ(adapter.tid_, 3);
    EXPECT_EQ(adapter.tsIdId_, 4);
    EXPECT_FALSE(adapter.IsAdapterInvaildParameter());
}

TEST_F(TsAicpuSqeAdapterTEST, DefaultConstructor)
{
    TsAicpuSqeAdapter adapter;
    EXPECT_TRUE(adapter.IsAdapterInvaildParameter());
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuModelOperateInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    sqe.u.aicpu_model_operate.arg_ptr = 0x5A5A;
    sqe.u.aicpu_model_operate.cmd_type = TS_AICPU_MODEL_LOAD;
    sqe.u.aicpu_model_operate.model_id = 63;
    sqe.u.aicpu_model_operate.sq_id = 1;
    sqe.u.aicpu_model_operate.task_id = 2;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuModelOperateInfo info = {};
    adapter.GetAicpuModelOperateInfo(info);
    
    EXPECT_EQ(info.arg_ptr, 0x5A5A);
    EXPECT_EQ(info.cmd_type, TS_AICPU_MODEL_LOAD);
    EXPECT_EQ(info.model_id, 63);
    EXPECT_EQ(info.stream_id, 1);
    EXPECT_EQ(info.task_id, 2);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuTaskReportInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AIC_TASK_REPORT;
    sqe.u.ts_to_aicpu_task_report.task_id = 8;
    sqe.u.ts_to_aicpu_task_report.model_id = 8;
    sqe.u.ts_to_aicpu_task_report.result_code = 8;
    sqe.u.ts_to_aicpu_task_report.stream_id = 8;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuTaskReportInfo info = {};
    adapter.GetAicpuTaskReportInfo(info);
    
    EXPECT_EQ(info.task_id, 8);
    EXPECT_EQ(info.model_id, 8);
    EXPECT_EQ(info.result_code, 8);
    EXPECT_EQ(info.stream_id, 8);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuDataDumpInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_DATADUMP_REPORT;
    sqe.u.ts_to_aicpu_datadump.model_id = 2;
    sqe.u.ts_to_aicpu_datadump.stream_id = 8;
    sqe.u.ts_to_aicpu_datadump.task_id = 8;
    sqe.u.ts_to_aicpu_datadump.stream_id1 = 9;
    sqe.u.ts_to_aicpu_datadump.task_id1 = 9;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuDataDumpInfo info = {};
    adapter.GetAicpuDataDumpInfo(info);
    
    EXPECT_EQ(info.dump_task_id, 8);
    EXPECT_EQ(info.dump_stream_id, 8);
    EXPECT_EQ(info.debug_dump_task_id, 9);
    EXPECT_EQ(info.debug_dump_stream_id, 9);
    EXPECT_EQ(info.is_model, true);
    EXPECT_EQ(info.is_debug, true);
    EXPECT_EQ(info.file_name_stream_id, 9);
    EXPECT_EQ(info.file_name_task_id, 9);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuDumpFFTSPlusDataInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_FFTS_PLUS_DATADUMP_REPORT;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.model_id = 1;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.stream_id = 2;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuDumpFFTSPlusDataInfo info = {};
    adapter.GetAicpuDumpFFTSPlusDataInfo(info);
    
    EXPECT_EQ(info.i.model_id, 1);
    EXPECT_EQ(info.i.stream_id, 2);
}

TEST_F(TsAicpuSqeAdapterTEST, IsOpMappingDumpTaskInfoVaild)
{
    TsAicpuSqe sqe = {};
    TsAicpuSqeAdapter adapter(sqe);
    
    AicpuOpMappingDumpTaskInfo info(1, 2, 3, 4);
    EXPECT_TRUE(adapter.IsOpMappingDumpTaskInfoVaild(info));
    
    AicpuOpMappingDumpTaskInfo infoInvalid(0xFFFF + 1, 2, 3, 4);
    EXPECT_FALSE(adapter.IsOpMappingDumpTaskInfoVaild(infoInvalid));
    
    AicpuOpMappingDumpTaskInfo infoInvalid2(1, 0xFFFF + 1, 3, 4);
    EXPECT_FALSE(adapter.IsOpMappingDumpTaskInfoVaild(infoInvalid2));
    
    AicpuOpMappingDumpTaskInfo infoInvalid3(1, 2, 0xFFFF + 1, 4);
    EXPECT_FALSE(adapter.IsOpMappingDumpTaskInfoVaild(infoInvalid3));
    
    AicpuOpMappingDumpTaskInfo infoInvalid4(1, 2, 3, 0xFFFF + 1);
    EXPECT_FALSE(adapter.IsOpMappingDumpTaskInfoVaild(infoInvalid4));
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuDumpTaskInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_DATADUMP_REPORT;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuOpMappingDumpTaskInfo opmappingInfo(100, 200, 300, 400);
    AicpuDumpTaskInfo dumpTaskInfo = {};
    adapter.GetAicpuDumpTaskInfo(opmappingInfo, dumpTaskInfo);
    
    EXPECT_EQ(dumpTaskInfo.task_id, 100);
    EXPECT_EQ(dumpTaskInfo.stream_id, 200);
    EXPECT_EQ(dumpTaskInfo.context_id, INVALID_VALUE16);
    EXPECT_EQ(dumpTaskInfo.thread_id, INVALID_VALUE16);
    
    AicpuOpMappingDumpTaskInfo opmappingInfo2(INVALID_VALUE16, INVALID_VALUE16, 300, 400);
    AicpuDumpTaskInfo dumpTaskInfo2 = {};
    adapter.GetAicpuDumpTaskInfo(opmappingInfo2, dumpTaskInfo2);
    
    EXPECT_EQ(dumpTaskInfo2.task_id, 300);
    EXPECT_EQ(dumpTaskInfo2.stream_id, 400);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuDataDumpInfoLoad)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_DATADUMP_LOADINFO;
    sqe.u.ts_to_aicpu_datadumploadinfo.dumpinfoPtr = 8;
    sqe.u.ts_to_aicpu_datadumploadinfo.length = 8;
    sqe.u.ts_to_aicpu_datadumploadinfo.task_id = 8;
    sqe.u.ts_to_aicpu_datadumploadinfo.stream_id = = 8;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuDataDumpInfoLoad info = {};
    adapter.GetAicpuDataDumpInfoLoad(info);
    
    EXPECT_EQ(info.dumpinfoPtr, 8);
    EXPECT_EQ(info.length, 8);
    EXPECT_EQ(info.task_id, 8);
    EXPECT_EQ(info.stream_id, 8);
}

TEST_F(TsAicpuSatspuAdapterTEST, AicpuDumpResponseToTsNormal)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_DATADUMP_REPORT;
    sqe.u.ts_to_aicpu_datadump.ack_task_id = 8;
    sqe.u.ts_to_aicpu_datadump.ack_stream_id = 8;
    sqe.u.ts_to_aicpu_datadump.model_id = 1;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuDumpResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuDumpResponseToTsFftsPlus)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_FFTS_PLUS_DATADUMP_REPORT;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.task_id = 8;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.stream_id = 8;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.task_id1 = 9;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.stream_id1 = 9;
    sqe.u.ts_to_aicpu_ffts_plus_datadump.model_id = 1;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuDumpResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuDataDumpLoadResponseToTs)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_DATADUMP_LOADINFO;
    sqe.u.ts_to_aicpu_datadumploadinfo.task_id = 8;
    sqe.u.ts_to_aicpu_datadumploadinfo.stream_id = 8;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuDataDumpLoadResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuModelOperateResponseToTs)
{
    MOCKER(halEschedAckEvent).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuModelOperateResponseToTs(0, 0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuActiveStreamSetMsg)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    
    TsAicpuSqeAdapter adapter(sqe);
    ActiveStreamInfo info(1, 2, 0x12345678, 3, 4);
    adapter.AicpuActiveStreamSetMsg(info);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuMsgVersionInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MSG_VERSION;
    sqe.u.aicpu_msg_version.magic_num = 0x5A5A;
    sqe.u.aicpu_msg_version.version = 1;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuMsgVersionInfo info = {};
    adapter.GetAicpuMsgVersionInfo(info);
    
    EXPECT_EQ(info.magic_num, 0x5A5A);
    EXPECT_EQ(info.version, 1);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuMsgVersionResponseToTs)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MSG_VERSION;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuMsgVersionResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuErrReportInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_ERR_REPORT;
    sqe.u.ts_to_aicpu_aic_err_report.err.err_code = 1;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicErrReportInfo info = {};
    adapter.GetAicpuErrReportInfo(info);
    
    EXPECT_EQ(info.u.aicError.err.err_code, 1);
}

TEST_F(TsAicpuSqeAdapterTEST, ErrorMsgResponseToTs)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AIC_TASK_REPORT;
    
    TsAicpuSqeAdapter adapter(sqe);
    ErrMsgRspInfo rspInfo(1, 2, 3, 4, 5, 6);
    int32_t ret = adapter.ErrorMsgResponseToTs(rspInfo);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuNoticeTsPidResponse)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    TsAicpuSqeAdapter adapter(sqe);
    
    int32_t ret = adapter.AicpuNoticeTsPidResponse(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuTimeOutConfigInfo)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_TIMEOUT_CONFIG;
    sqe.u.ts_to_aicpu_timeout_cfg.op_execute_timeout_en = 1;
    sqe.u.ts_to_aicpu_timeout_cfg.op_execute_timeout = 500;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuTimeOutConfigInfo info = {};
    adapter.GetAicpuTimeOutConfigInfo(info);
    
    EXPECT_EQ(info.i.op_execute_timeout_en, 1);
    EXPECT_EQ(info.i.op_execute_timeout, 500);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuTimeOutConfigResponseToTs)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_TIMEOUT_CONFIG;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuTimeOutConfigResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, GetAicpuInfoLoad)
{
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_INFO_LOAD;
    sqe.u.ts_to_aicpu_info.aicpuInfoPtr = 1;
    sqe.u.ts_to_aicpuatspu_info.length = 1;
    sqe.u.ts_to_aicpu_info.stream_id = 8;
    sqe.u.ts_to_aicpu_info.task_id = 8;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuInfoLoad info = {};
    adapter.GetAicatspuInfoLoad(info);
    
    EXPECT_EQ(info.aicpuInfoPtr, 1);
    EXPECT_EQ(info.length, 1);
    EXPECT_EQ(info.stream_id, 8);
    EXPECT_EQ(info.task_id, 8);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuInfoLoadResponseToTs)
{
    MOCKER(tsDevSendMsgAsync).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_INFO_LOAD;
    sqe.u.ts_to_aicpu_info.task_id = 8;
    sqe.u.ts_to_aicpu_info.stream_id = 8;
    
    TsAicpuSqeAdapter adapter(sqe);
    int32_t ret = adapter.AicpuInfoLoadResponseToTs(0);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuRecordResponseToTsSuccess)
{
    MOCKER(halTsDevRecord).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuRecordInfo info(1, 2, 0, 3, 4, 5, 6);
    int32_t ret = adapter.AicpuRecordResponseToTs(info);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}

TEST_F(TsAicpuSqeAdapterTEST, AicpuRecordResponseToTsFail)
{
    MOCKER(halTsDevRecord).stubs().will(returnValue(DRV_ERROR_NONE));
    
    TsAicpuSqe sqe = {};
    sqe.cmd_type = AICPU_MODEL_OPERATE;
    
    TsAicpuSqeAdapter adapter(sqe);
    AicpuRecordInfo info(1, 2, 1, 3, 4, 5, 6);
    int32_t ret = adapter.AicpuRecordResponseToTs(info);
    EXPECT_EQ(ret, AICPU_SCHEDULE_OK);
}
