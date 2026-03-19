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
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "mockcpp/ChainingMockHelper.h"
#include <unistd.h>
#include <fstream>
#define private public
#define protected public
#include "inc/internal_api.h"
#include "driver/ascend_hal_define.h"
#include "inc/process_util_common.h"
#undef private
#undef protected
#include "driver/ascend_hal.h"
#include "driver/ascend_inpackage_hal.h"
#include "inc/tsd_feature_ctrl.h"

using namespace tsd;
using namespace std;
class ProcessUtilTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        setenv("RUN_MODE", "1", 1);
        cout << "Before ProcessUtilTest" << endl;
    }

    virtual void TearDown()
    {
        cout << "After ProcessUtilTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

TEST_F(ProcessUtilTest, RestoreThreadAffinity)
{
    pthread_t threadId = pthread_self();
    cpu_set_t cpusetSaved;
    CPU_ZERO(&cpusetSaved);
    MOCKER(pthread_setaffinity_np)
    .stubs()
    .will(returnValue(1));
    TSD_StatusT ret = ProcessUtilCommon::RestoreThreadAffinity(threadId, &cpusetSaved);
    EXPECT_EQ(ret, tsd::TSD_BIND_CPUCORE_FAILED);
}

TEST_F(ProcessUtilTest, SaveThreadAffinity)
{
    pthread_t threadId = pthread_self();
    cpu_set_t cpusetSaved;
    CPU_ZERO(&cpusetSaved);
    MOCKER(pthread_getaffinity_np)
    .stubs()
    .will(returnValue(1));
    TSD_StatusT ret = ProcessUtilCommon::SaveThreadAffinity(threadId, &cpusetSaved);
    EXPECT_EQ(ret, tsd::TSD_BIND_CPUCORE_FAILED);
}

void GetScheduleEnvFake1(const char_t * const envName, std::string &envValue)
{
    return;
}

TEST_F(ProcessUtilTest, GetCurHomePath_01)
{
    MOCKER(&tsd::GetScheduleEnv).stubs().will(invoke(GetScheduleEnvFake1));
    std::string curHomePath;
    ProcessUtilCommon::GetCurHomePath(curHomePath);
    EXPECT_EQ(curHomePath.empty(), true);
    GlobalMockObject::verify();
}

TEST_F(ProcessUtilTest, GetCurHomePath_02)
{
    MOCKER(&tsd::CheckValidatePath).stubs().will(returnValue(false));
    std::string curHomePath;
    ProcessUtilCommon::GetCurHomePath(curHomePath);
    EXPECT_EQ(curHomePath.empty(), true);
    GlobalMockObject::verify();
}

TEST_F(ProcessUtilTest, GetCurHomePath_03)
{
    MOCKER(&tsd::CheckRealPath).stubs().will(returnValue(false));
    std::string curHomePath;
    ProcessUtilCommon::GetCurHomePath(curHomePath);
    EXPECT_EQ(curHomePath.empty(), true);
    GlobalMockObject::verify();
}

int pthread_setaffinity_np_fake(pthread_t thread, size_t cpusetsize, const cpu_set_t *cpuset)
{
    std::cout<<"enter pthread_setaffinity_np_fake" <<std::endl;
    return 0;
}

int pthread_setaffinity_np_fake_fail(pthread_t thread, size_t cpusetsize, const cpu_set_t *cpuset)
{
    std::cout<<"enter pthread_setaffinity_np_fake_fail" <<std::endl;
    return 1;
}

int pthread_getaffinity_np_fake(pthread_t thread, size_t cpusetsize, cpu_set_t *cpuset)
{
    std::cout<<"enter pthread_getaffinity_np_fake" <<std::endl;
    return 1;
}

TEST_F(ProcessUtilTest, SetThreadAffinity_001)
{
    pthread_t threadId = pthread_self();
    std::vector<uint32_t> cpuIds;
    cpuIds.push_back(0);
    cpuIds.push_back(1);
    MOCKER(pthread_setaffinity_np).stubs().will(invoke(pthread_setaffinity_np_fake_fail));
    auto ret = ProcessUtilCommon::SetThreadAffinity(threadId, cpuIds);
    EXPECT_EQ(ret, TSD_INTERNAL_ERROR);
    GlobalMockObject::verify();
}

TEST_F(ProcessUtilTest, SetThreadAffinity_002)
{
    pthread_t threadId = pthread_self();
    std::vector<uint32_t> cpuIds;
    cpuIds.push_back(0);
    MOCKER(pthread_setaffinity_np).stubs().will(invoke(pthread_setaffinity_np_fake));
    MOCKER(pthread_getaffinity_np).stubs().will(invoke(pthread_getaffinity_np_fake));
    auto ret = ProcessUtilCommon::SetThreadAffinity(threadId, cpuIds);
    EXPECT_EQ(ret, TSD_INTERNAL_ERROR);
    GlobalMockObject::verify();
}

TEST_F(ProcessUtilTest, ReadCuIsInBlackEnvList_Yes)
{
    EXPECT_TRUE(ProcessUtilCommon::IsInBlackEnvList("LD_PRELOAD"));
}

TEST_F(ProcessUtilTest, ReadCuIsInBlackEnvList_No)
{
    EXPECT_FALSE(ProcessUtilCommon::IsInBlackEnvList("Unknown"));
}

TEST_F(ProcessUtilTest, TransformTest)
{
    // 1. 测试已知的SHA256初始块处理（空字符串的第一个块）
    uint32_t state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    // 空字符串的预处理后的数据块（补1 + 补0 + 长度0）
    uint8_t emptyBlock[64] = {0};
    emptyBlock[0] = 0x80;  // 补1
    // 长度为0（64位大端序），最后8字节为0
    for (int i = 56; i < 64; ++i) {
        emptyBlock[i] = 0x00;
    }

    // 执行transform
    ProcessUtilCommon::transform(state, emptyBlock);

    // 验证空字符串SHA256的中间状态（已知标准值）
    uint32_t expectedEmptyState[8] = {
        0xe3b0c442, 0x98fc1c14, 0x9afbf4c8, 0x996fb924,
        0x27ae41e4, 0x649b934c, 0xa495991b, 0x7852b855
    };
    for (int i = 0; i < 8; ++i) {
        EXPECT_EQ(state[i], expectedEmptyState[i]) << "State index " << i << " mismatch";
    }

    // 2. 测试单个块数据（"abc"的预处理块）
    uint32_t abcState[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    // "abc"的ASCII：0x61 0x62 0x63，预处理后的数据块
    uint8_t abcBlock[64] = {0};
    abcBlock[0] = 0x61;
    abcBlock[1] = 0x62;
    abcBlock[2] = 0x63;
    abcBlock[3] = 0x80;  // 补1
    // 长度为24（0x18），64位大端序填充到最后8字节
    abcBlock[63] = 0x18;

    // 执行transform
    ProcessUtilCommon::transform(abcState, abcBlock);

    // 验证"abc"处理后的中间状态（已知标准值）
    uint32_t expectedAbcState[8] = {
        0xba7816bf, 0x8f01cfea, 0x414140de, 0x5dae2223,
        0xb00361a3, 0x96177a9c, 0xb410ff61, 0xf20015ad
    };
    for (int i = 0; i < 8; ++i) {
        EXPECT_EQ(abcState[i], expectedAbcState[i]) << "ABC state index " << i << " mismatch";
    }
}

// 测试 ProcessUtilCommon::CalSha256Hash 完整哈希计算
TEST_F(ProcessUtilTest, CalSha256HashTest)
{
    // 测试1：空字符串
    std::string emptyInput = "";
    std::string emptyHash = ProcessUtilCommon::CalSha256Hash(emptyInput);
    // 空字符串的标准SHA256值：e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
    EXPECT_EQ(emptyHash, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    // 测试2："abc"
    std::string abcInput = "abc";
    std::string abcHash = ProcessUtilCommon::CalSha256Hash(abcInput);
    // "abc"的标准SHA256值：ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
    EXPECT_EQ(abcHash, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    // 测试3：长字符串（超过64字节）
    std::string longInput = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    std::string longHash = ProcessUtilCommon::CalSha256Hash(longInput);
    // 该字符串的标准SHA256值：248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c10
    EXPECT_EQ(longHash, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

    // 测试4：边界场景（刚好56字节，补1后刚好64字节）
    std::string boundaryInput(56, 'a');  // 56个'a'
    std::string boundaryHash = ProcessUtilCommon::CalSha256Hash(boundaryInput);
    // 56个'a'的SHA256：计算基准值（可通过openssl dgst -sha256 验证）
    // echo -n 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa' | openssl dgst -sha256
    std::cout << boundaryHash << std::endl;
    EXPECT_EQ(boundaryHash, "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a");
}

// 测试辅助函数 rotr（循环右移）
TEST_F(ProcessUtilTest, RotrTest)
{
    // 测试1：x=0x80000000, n=1 → 0x40000000
    EXPECT_EQ(ProcessUtilCommon::rotr(0x80000000, 1), 0x40000000);
    // 测试2：x=0x00000001, n=31 → 0x80000000
    EXPECT_EQ(ProcessUtilCommon::rotr(0x00000001, 31), 0x00000002);
    // 测试3：x=0x12345678, n=8 → 0x78123456
    EXPECT_EQ(ProcessUtilCommon::rotr(0x12345678, 8), 0x78123456);
}

// 测试空文件的SHA256计算
TEST_F(ProcessUtilTest, CalFileSha256HashValue_EmptyFile)
{
    std::string emptyFilePath = "/tmp/test_empty_file.txt";
    std::ofstream emptyFile(emptyFilePath);
    emptyFile.close();
    std::string emptyFileHash = ProcessUtilCommon::CalFileSha256HashValue(emptyFilePath);
    // 空字符串SHA256
    EXPECT_EQ(emptyFileHash, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    std::remove(emptyFilePath.c_str());
}

// 测试大文件的SHA256计算
TEST_F(ProcessUtilTest, CalFileSha256HashValue_LargeFile)
{
    std::string largeFilePath = "/tmp/test_large_file.txt";
    std::ofstream largeFile(largeFilePath, std::ios::binary);
    std::string testData(100 *1024 * 1024, 'A');  // 100MB的'A'
    largeFile.write(testData.c_str(), testData.size());
    largeFile.close();
    std::string largeFileHash = ProcessUtilCommon::CalFileSha256HashValue(largeFilePath);
    std::string realHash = "cd1f2a4b7893d1c70893ed2ba347e140d34bdcd2794097424083d9367fa5caa6";
    EXPECT_EQ(largeFileHash, realHash);
    std::remove(largeFilePath.c_str());
}

// 测试不存在的文件
TEST_F(ProcessUtilTest, CalFileSha256HashValue_NonExistentFile)
{
    std::string nonExistentPath = "/tmp/non_existent_file_12345.txt";
    std::string hash = ProcessUtilCommon::CalFileSha256HashValue(nonExistentPath);
    EXPECT_TRUE(hash.empty());
}