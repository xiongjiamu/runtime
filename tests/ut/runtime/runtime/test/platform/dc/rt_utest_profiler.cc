/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 * Description: rt_utest_profiler.cc
 * Create: 2025-12-15
 */
#define private public

#include "driver/ascend_hal.h"
#include "event.hpp"
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "driver.hpp"
#include "api_impl.hpp"
#include "profiler.hpp"
#include "api_profile_decorator.hpp"
#include "api_profile_log_decorator.hpp"
#include "profiler_struct.hpp"
#include "runtime/dev.h"
#include "runtime/mem.h"
#include "runtime.hpp"
#include "config.hpp"
#include "cmodel_driver.h"
#include "raw_device.hpp"
#include "thread_local_container.hpp"
#undef private

using namespace testing;
using namespace cce::runtime;

class ProfilerTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        (void)rtSetDevice(0);
        std::cout<<"Profiler test start -- dc"<<std::endl;
    }

    static void TearDownTestCase()
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
        std::cout<<"Profiler test start end -- dc"<<std::endl;
    }

    virtual void SetUp()
    {
        GlobalMockObject::verify();
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();

    }
};

TEST_F(ProfilerTest, ReduceAsyncV2)
{
    ApiImpl* apiImpl_ = new ApiImpl();
    MOCKER_CPP_VIRTUAL(apiImpl_, &ApiImpl::ReduceAsyncV2).stubs().will(returnValue(RT_ERROR_NONE));
    Runtime *rtInstance = (Runtime *)Runtime::Instance();
    Profiler *profiler = rtInstance->profiler_;
    profiler->SetApiProfEnable(true);


    Device *device = ((Runtime *)Runtime::Instance())->DeviceRetain(0, 0);
    int32_t version = device->GetTschVersion();
    device->SetTschVersion(TS_VERSION_REDUCV2_SUPPORT_DC);

    auto error = profiler->apiProfileDecorator_->ReduceAsyncV2(NULL, NULL, 1, RT_MEMCPY_SDMA_AUTOMATIC_ADD, RT_DATA_TYPE_FP32, NULL, NULL);
    profiler->SetApiProfEnable(false);
    EXPECT_EQ(error, RT_ERROR_NONE);
    device->SetTschVersion(version);
    ((Runtime *)Runtime::Instance())->DeviceRelease(device);
    delete apiImpl_;
}