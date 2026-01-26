/**
 * @file cpu_detect_utest.cc
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include <thread>
#include <future>
#include <unistd.h>
#include <sys/syscall.h>
#include "cpu_detect.h"
#include "cpu_detect_types.h"
#include "cpu_detect_core.h"
#include "mmpa_api.h"
#include "ascend_hal.h"
#include "slog.h"

extern "C" {
    extern pid_t g_pid;
    extern pid_t CpuDetectCreateProcess(uint32_t timeout);
}

class CpuDetectUtest: public testing::Test {
protected:
    virtual void SetUp()
    {
        system("rm -rf " LLT_TEST_DIR "/*");
        system("mkdir -p " LLT_TEST_DIR );
        system("echo [DBG][CpuDetect][`date +%Y-%m-%d-%H-%M-%S`] Start test case");
    }

    virtual void TearDown()
    {
        system("rm -rf " LLT_TEST_DIR "/*");
        system("echo [DBG][CpuDetect][`date +%Y-%m-%d-%H-%M-%S`] End test case");
        GlobalMockObject::verify();
    }

    static void SetUpTestCase()
    {
        system("echo [DBG][CpuDetect][`date +%Y-%m-%d-%H-%M-%S`] Start test suite");
    }

    static void TearDownTestCase()
    {
        system("echo [DBG][CpuDetect][`date +%Y-%m-%d-%H-%M-%S`] End test suite");
    }
};

TEST_F(CpuDetectUtest, UtestCpuDetectStart)
{
    // CPUD_SUCCESS
    g_pid = 0;
    MOCKER(CpuDetectProcess).stubs().will(returnValue(0));
    CpudStatus ret = CpuDetectStart(1);
    EXPECT_EQ(ret, CPUD_SUCCESS);
    EXPECT_EQ(g_pid, 0);

    // CPUD_ERROR_BUSY
    g_pid = 10000;
    ret = CpuDetectStart(1);
    EXPECT_EQ(ret, CPUD_ERROR_BUSY);
    EXPECT_EQ(g_pid, 10000);

    // CPUD_ERROR_CREATE_PROCESS
    g_pid = 0;
    MOCKER(fork).stubs().will(returnValue(-1));
    ret = CpuDetectStart(1);
    EXPECT_EQ(ret, CPUD_ERROR_CREATE_PROCESS);
    EXPECT_EQ(g_pid, 0);
}

TEST_F(CpuDetectUtest, UtestCpuDetectStop)
{
    g_pid = 0;
    CpuDetectStop();

    MOCKER(kill).stubs().will(returnValue(0));

    g_pid = 10000;
    CpuDetectStop();
    EXPECT_EQ(g_pid, 10000);

    GlobalMockObject::verify();
    MOCKER(kill).stubs().will(returnValue(10));

    g_pid = 10000;
    CpuDetectStop();
    EXPECT_EQ(g_pid, 10000);
}

TEST_F(CpuDetectUtest, UtestCpuDetectStart_WaitPidFail)
{
    // CPUD_SUCCESS
    g_pid = 0;
    MOCKER(CpuDetectCreateProcess).stubs().will(returnValue(10));
    MOCKER(waitpid).stubs().will(returnValue(-1)).then(returnValue(0));
    CpudStatus ret = CpuDetectStart(1);
    EXPECT_EQ(ret, CPUD_FAILURE);
    EXPECT_EQ(g_pid, 0);
    ret = CpuDetectStart(1);
    EXPECT_EQ(ret, CPUD_SUCCESS);
    EXPECT_EQ(g_pid, 0);
}