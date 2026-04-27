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

extern "C" {
#include "msnpureport_report.h"
#include "msnpureport_utils.h"
#include "msnpureport_print.h"
#include "mmpa_api.h"
#include "log_common.h"

#define UB_SUPPORT
#define _LOG_UT_
#define STATIC

extern int32_t ExportAoLog(const ThreadArgInfo* threadArgInfo);
extern char g_logPath[MMPA_MAX_PATH + 1];
}

#define AO_LOG_TEST_DIR "/tmp/ao_log_test"
#define AO_LOG_BUFFER_SIZE (2 * 1024 * 1024)

class ExportAoLogTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
};

void ExportAoLogTest::SetUp()
{
    system("mkdir -p " AO_LOG_TEST_DIR "/slog/dev-os-0");
    snprintf_s(g_logPath, MMPA_MAX_PATH + 1, MMPA_MAX_PATH, AO_LOG_TEST_DIR);
    GlobalMockObject::reset();
}

void ExportAoLogTest::TearDown()
{
    system("rm -rf " AO_LOG_TEST_DIR);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_NullThreadArgInfo)
{
    int32_t ret = ExportAoLog(NULL);
    EXPECT_EQ(EN_ERROR, ret);
}

TEST_F(ExportAoLogTest, ExportAoLog_DlopenFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    MOCKER(dlopen).stubs().will(returnValue((void*)NULL));
    MOCKER(dlerror).stubs().will(returnValue((char*)"mock error"));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_DlsymFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)NULL));
    MOCKER(dlerror).stubs().will(returnValue((char*)"mock error"));
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_MallocFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)0x2));
    MOCKER(MsnMalloc).stubs().will(returnValue((void*)NULL));
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_DsmiAoCollectLogFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    void* mockBuffer = malloc(1024);
    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)0x2));
    MOCKER(MsnMalloc).stubs().will(returnValue(mockBuffer));

    typedef int32_t (*DsmiAoCollectLogFunc)(int, void*, unsigned int*);
    DsmiAoCollectLogFunc mockFunc = (DsmiAoCollectLogFunc)0x2;

    MOCKER(mockFunc).stubs().will(returnValue(-1));
    MOCKER(XFREE).stubs();
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);

    free(mockBuffer);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_FopenFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    void* mockBuffer = malloc(1024);
    memset(mockBuffer, 'A', 1024);

    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)0x2));
    MOCKER(MsnMalloc).stubs().will(returnValue(mockBuffer));

    typedef int32_t (*DsmiAoCollectLogFunc)(int, void*, unsigned int*);
    DsmiAoCollectLogFunc mockFunc = (DsmiAoCollectLogFunc)0x2;
    MOCKER(mockFunc).stubs().will(returnValue(0)).with(eq(0), any(), outBoundP((unsigned int*)1024));

    MOCKER(fopen).stubs().will(returnValue((FILE*)NULL));
    MOCKER(XFREE).stubs();
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);

    free(mockBuffer);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_FwriteFailed)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    void* mockBuffer = malloc(1024);
    memset(mockBuffer, 'A', 1024);
    FILE* mockFile = (FILE*)0x3;

    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)0x2));
    MOCKER(MsnMalloc).stubs().will(returnValue(mockBuffer));

    typedef int32_t (*DsmiAoCollectLogFunc)(int, void*, unsigned int*);
    DsmiAoCollectLogFunc mockFunc = (DsmiAoCollectLogFunc)0x2;
    unsigned int size = 1024;
    MOCKER(mockFunc).stubs().will(returnValue(0));

    MOCKER(fopen).stubs().will(returnValue(mockFile));
    MOCKER(fwrite).stubs().will(returnValue((size_t)0));
    MOCKER(fclose).stubs().will(returnValue(0));
    MOCKER(XFREE).stubs();
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_ERROR, ret);

    free(mockBuffer);
    GlobalMockObject::reset();
}

TEST_F(ExportAoLogTest, ExportAoLog_Success)
{
    ThreadArgInfo threadArgInfo = {0};
    threadArgInfo.phyId = 0;
    threadArgInfo.devOsId = 0;

    void* mockBuffer = malloc(1024);
    memset(mockBuffer, 'A', 1024);
    FILE* mockFile = (FILE*)0x3;

    MOCKER(dlopen).stubs().will(returnValue((void*)0x1));
    MOCKER(dlsym).stubs().will(returnValue((void*)0x2));
    MOCKER(MsnMalloc).stubs().will(returnValue(mockBuffer));

    typedef int32_t (*DsmiAoCollectLogFunc)(int, void*, unsigned int*);
    DsmiAoCollectLogFunc mockFunc = (DsmiAoCollectLogFunc)0x2;
    unsigned int size = 1024;
    MOCKER(mockFunc).stubs().will(returnValue(0));

    MOCKER(fopen).stubs().will(returnValue(mockFile));
    MOCKER(fwrite).stubs().will(returnValue((size_t)1024));
    MOCKER(fclose).stubs().will(returnValue(0));
    MOCKER(XFREE).stubs();
    MOCKER(dlclose).stubs().will(returnValue(0));

    int32_t ret = ExportAoLog(&threadArgInfo);
    EXPECT_EQ(EN_OK, ret);

    free(mockBuffer);
    GlobalMockObject::reset();
}