/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <iostream>
#include <unistd.h>

#include "driver/ascend_hal.h"
#include "runtime/rt.h"
#include "rts_dqs.h"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "engine.hpp"
#include "cond_c.hpp"
#include "task_res.hpp"
#include "stream.hpp"
#include "stream_sqcq_manage.hpp"
#include "scheduler.hpp"
#include "runtime.hpp"
#include "event.hpp"
#include "event_david.hpp"
#include "raw_device.hpp"
#include "task_info.hpp"
#include "context.hpp"
#include "stream_david.hpp"
#include "stars_david.hpp"
#include "task_david.hpp"
#include "event_c.hpp"
#include "notify_c.hpp"
#include "stream_c.hpp"
#include "cond_c.hpp"
#include "memcpy_c.hpp"
#include "model_c.hpp"
#include "task_recycle.hpp"
#include "securec.h"
#include "npu_driver.hpp"
#include "task_submit.hpp"
#include "thread_local_container.hpp"
#include "config_define.hpp"
#include "task_res_da.hpp"
#include "task_manager_david.h"
#include "stars_model_execute_cond_isa_define.hpp"
#include "stars_cond_isa_helper.hpp"
#include "stars_dqs_cond_isa_helper.hpp"
#include "stream_creator_c.hpp"
#include "stream_with_dqs.hpp"
#include "dqs_c.hpp"
#include "task_info.hpp"
#include "dqs_task_info.hpp"
#include "ioctl_utils.hpp"
#include "notify.hpp"
#include "config_define_adc.hpp"
#include "driver/ascend_hal.h"
#include "api_impl_david.hpp"
#include "aicpu_c.hpp"
#include "aix_c.hpp"
#include "para_convertor.hpp"
#include "api_decorator.hpp"

using namespace testing;
using namespace cce::runtime;
extern int64_t g_device_driver_version_stub;
static rtChipType_t g_chipType;

static drvError_t halGetDeviceInfoStubF(uint32_t devId, int32_t moduleType, int32_t infoType, int64_t *value)
{
    if (value) {
        if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_VERSION) {
            *value = PLATFORMCONFIG_MC62CM12A;
        } else if (moduleType == MODULE_TYPE_SYSTEM && infoType == INFO_TYPE_CORE_NUM) { // tsnum
            *value = 2;
        } else if (moduleType == MODULE_TYPE_AICORE && infoType == INFO_TYPE_DIE_NUM) {  // dienum
            *value = 0;
        } else {
        }
    }
    return DRV_ERROR_NONE;
}

rtError_t TmpCloseFd()
{
    throw std::runtime_error("close exception");
    return RT_ERROR_NONE;
}

// Developers can stub the IoctlByCmd calls for different commands here.
rtError_t IoctlByCmdMockRes(IoctlUtil *that, const stars_ioctl_cmd_t cmd, const stars_ioctl_cmd_args_t *args)
{
    static stars_dqs_ctrl_space_t ctrlSpace = {};
    stars_dqs_ctrl_space_result_t *csResult = nullptr;
    stars_dqs_queue_mbuf_pool_result_t *mbufPoolRes = nullptr;
    stars_get_queue_mbuf_pool_info_param_t *mbufPoolInfoParam = nullptr;
    switch (cmd) {
        case STARS_IOCTL_CMD_DQS_CONTROL_SPACE:
            csResult = static_cast<stars_dqs_ctrl_space_result_t *>(args->output_ptr);
            if (csResult == nullptr) {
                return RT_ERROR_INVALID_VALUE;
            }
            csResult->cs_va = &ctrlSpace;
            break;
        case STARS_IOCTL_CMD_GET_QUEUE_MBUF_POOL:
            mbufPoolRes = static_cast<stars_dqs_queue_mbuf_pool_result_t *>(args->output_ptr);
            mbufPoolInfoParam = static_cast<stars_get_queue_mbuf_pool_info_param_t *>(args->input_ptr);
            mbufPoolRes->count = mbufPoolInfoParam->count;
            if ((mbufPoolRes == nullptr) || (mbufPoolInfoParam == nullptr) ||
                (mbufPoolInfoParam->count > STARS_DQS_MAX_OUTPUT_QUEUE_NUM)) {
                return RT_ERROR_INVALID_VALUE;
            }
            for (uint32_t i = 0; i < mbufPoolRes->count; i++) {
                mbufPoolRes->queue_mbuf_pool_list[i].qid = mbufPoolInfoParam->queue_list[i];
            }
            break; 
        default:
            break;
    }

    return RT_ERROR_NONE;
}

rtError_t StubGetDqsQueInfo(NpuDriver *drv, const uint32_t devId, const uint32_t qid, DqsQueueInfo *queInfo)
{
    queInfo->queType = QMNGR_ENTITY_TYPE;
    if (qid >= 512) {
        queInfo->queType = GQM_ENTITY_TYPE;
    }

    return RT_ERROR_NONE;
}

class TaskTestV201F : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        MOCKER(halGetDeviceInfo).stubs().will(invoke(halGetDeviceInfoStubF));
        MOCKER_CPP(&IoctlUtil::CloseFd).stubs().will(invoke(TmpCloseFd));
        char *socVer = "MC62CM12AA";
        MOCKER(halGetSocVersion)
            .stubs()
            .with(mockcpp::any(), outBoundP(socVer, strlen("MC62CM12AA")))
            .will(returnValue(DRV_ERROR_NONE));
        MOCKER(halSqTaskSend).stubs().will(returnValue(RT_ERROR_NONE));
        std::cout << "TaskTestV201 SetUP" << std::endl;
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetDisableThread(true);
        g_chipType = rtInstance->GetChipType();
        rtInstance->SetChipType(CHIP_MC62CM12A);
        GlobalContainer::SetRtChipType(CHIP_MC62CM12A);
        rtInstance->SetConnectUbFlag(false);
        std::cout << "TaskTestDavid start" << std::endl;
    }

    static void TearDownTestCase()
    {
        MOCKER(halGetDeviceInfo).stubs().will(invoke(halGetDeviceInfoStubF));
        MOCKER_CPP(&IoctlUtil::CloseFd).stubs().will(invoke(TmpCloseFd));
        Runtime *rtInstance = (Runtime *)Runtime::Instance();
        rtInstance->SetChipType(g_chipType);
        GlobalContainer::SetRtChipType(g_chipType);
        rtInstance->SetDisableThread(false);
        rtInstance->SetConnectUbFlag(false);
        std::cout << "UbStreamTest end" << std::endl;
    }

    virtual void SetUp()
    {
        return;
    }

    virtual void TearDown()
    {
        return;
    }

public:
    Device *device_ = nullptr;
    Stream *stream_ = nullptr;
    Engine *engine_ = nullptr;
    rtStream_t streamHandle_ = 0;
};

TEST_F(TaskTestV201F, TestCpuKernelLaunch)
{
    rtError_t error;
    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    ApiImplDavid apiImpl;
    void *args[] = {&error, NULL};
    rtAicpuArgsEx_t argsInfo = {};
    argsInfo.args = args;
    argsInfo.argsSize = sizeof(args);
    char_t* opName = "testOp";
    MOCKER(StreamLaunchCpuKernelExWithArgs).stubs().will(returnValue(RT_ERROR_NONE));
    error = apiImpl.CpuKernelLaunchExWithArgs(opName, 1, &argsInfo, NULL, NULL,2,2);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(TaskTestV201F, TestSetdevice)
{
    rtError_t error;
    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    Runtime *rtInstance = Runtime::Instance();
    error = rtSetTSDevice(0);
    EXPECT_EQ(error, ACL_ERROR_RT_PARAM_INVALID);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}

TEST_F(TaskTestV201F, TestSetdevice2)
{
    rtError_t error;
    Runtime *rtInstance = Runtime::Instance();
    error = rtSetTSDevice(1);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtSetDevice(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
    error = rtDeviceReset(0);
    EXPECT_EQ(error, RT_ERROR_NONE);
}