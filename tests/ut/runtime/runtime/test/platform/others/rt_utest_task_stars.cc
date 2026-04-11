/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "securec.h"
#define protected public
#define private public
#include "base.hpp"
#include "task.hpp"
#include "stars.hpp"
#include "hwts.hpp"
#include "notify.hpp"
#include "count_notify.hpp"
#undef protected
#undef private
#include "ffts_task.h"
#include "rdma_task.h"
#include "context.hpp"
#include "runtime.hpp"
#include "uma_arg_loader.hpp"
#include "stars_cond_isa_define.hpp"
#include "thread_local_container.hpp"
#include "raw_device.hpp"
#include "task_execute_time.h"
#include "capture_model_utils.hpp"
#include "../../rt_utest_config_define.hpp"
using namespace testing;
using namespace cce::runtime;

class StarsTaskTest : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "StarsTaskTest start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "StarsTaskTest end" << std::endl;
    }

    virtual void SetUp()
    {
        oriChipType = GlobalContainer::GetRtChipType();
        int32_t devId = -1;
        rtSetDevice(0);
        rtGetDevice(&devId);
        dev_ = ((Runtime *)Runtime::Instance())->DeviceRetain(devId, 0);
        old = dev_->GetChipType();

        rtStreamCreate((rtStream_t*)&stream_, 0);
        ctx_ = Runtime::Instance()->CurrentContext();
        std::cout<<"RtsStApi test start start. old chiptype="<<old<<std::endl;
    }
    virtual void TearDown()
    {
        GlobalMockObject::verify();
        rtStreamDestroy(stream_);
        dev_->SetChipType(old);
        ((Runtime *)Runtime::Instance())->DeviceRelease(dev_);
        rtDeviceReset(0);
        stream_ = nullptr;
        dev_ = nullptr;
        GlobalContainer::SetRtChipType(oriChipType);
        std::cout<<"RtsStApi test start end"<<std::endl;
    }

protected:
    rtChipType_t oriChipType;
    Stream *stream_ = nullptr;
    Device *dev_ = nullptr;
    Context *ctx_ = nullptr;
    rtChipType_t old;
    static bool flag;
};
