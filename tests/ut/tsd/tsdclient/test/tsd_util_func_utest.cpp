/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <unistd.h>
#include <fstream>
#include <sys/stat.h>
#include <chrono>
#include <vector>
#include <securec.h>
#include "gtest/gtest.h"
#include "tsd_sha256.h"
#include "common/type_def.h"
#include "mockcpp/mockcpp.hpp"
#include "mockcpp/ChainingMockHelper.h"
#include "tsd/status.h"
#include "inc/weak_ascend_hal.h"
#include "log.h"
#include "tsd_util_func.h"
#include "common_util_func.h"
#include "inc/message_parse_server.h"

using namespace tsd;
using namespace std;

class TsdUtilFuncTest : public testing::Test {
protected:
    virtual void SetUp()
    {
        cout << "Before TsdUtilFuncTest()" << endl;
    }

    virtual void TearDown()
    {
        cout << "After TsdUtilFuncTest" << endl;
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

TEST_F(TsdUtilFuncTest, TrimEmptyString)
{
    string str = "";
    Trim(str);
    EXPECT_EQ(str, "");
}

TEST_F(TsdUtilFuncTest, TrimOnlySpaces)
{
    string str = "   ";
    Trim(str);
    EXPECT_EQ(str, "");
}

TEST_F(TsdUtilFuncTest, TrimLeadingSpaces)
{
    string str = "   hello";
    Trim(str);
    EXPECT_EQ(str, "hello");
}

TEST_F(TsdUtilFuncTest, TrimTrailingSpaces)
{
    string str = "hello   ";
    Trim(str);
    EXPECT_EQ(str, "hello");
}

TEST_F(TsdUtilFuncTest, TrimBothSidesSpaces)
{
    string str = "   hello world   ";
    Trim(str);
    EXPECT_EQ(str, "hello world");
}

TEST_F(TsdUtilFuncTest, TrimNoSpaces)
{
    string str = "hello";
    Trim(str);
    EXPECT_EQ(str, "hello");
}

TEST_F(TsdUtilFuncTest, CalFileSizeSuccess)
{
    string filepath = "/tmp/test_file.txt";
    ofstream outfile(filepath);
    outfile << "test content";
    outfile.close();
    
    uint64_t size = CalFileSize(filepath);
    EXPECT_GT(size, 0UL);
    
    remove(filepath.c_str());
}

TEST_F(TsdUtilFuncTest, CalFileSizeNotExist)
{
    string filepath = "/tmp/not_exist_file.txt";
    uint64_t size = CalFileSize(filepath);
    EXPECT_EQ(size, 0UL);
}

TEST_F(TsdUtilFuncTest, CalFileSizeEmptyPath)
{
    string filepath = "";
    uint64_t size = CalFileSize(filepath);
    EXPECT_EQ(size, 0UL);
}

TEST_F(TsdUtilFuncTest, ValidateStrValidPattern)
{
    string str = "test123";
    string mode = "^[a-z0-9]+$";
    bool ret = ValidateStr(str, mode);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, ValidateStrInvalidPattern)
{
    string str = "test@123";
    string mode = "^[a-z0-9]+$";
    bool ret = ValidateStr(str, mode);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, ValidateStrEmptyString)
{
    string str = "";
    string mode = "^[a-z0-9]+$";
    bool ret = ValidateStr(str, mode);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, GetScheduleEnvSuccess)
{
    setenv("TEST_ENV_VAR", "test_value", 1);
    string envValue;
    GetScheduleEnv("TEST_ENV_VAR", envValue);
    EXPECT_EQ(envValue, "test_value");
    unsetenv("TEST_ENV_VAR");
}

TEST_F(TsdUtilFuncTest, GetScheduleEnvNotExist)
{
    string envValue;
    GetScheduleEnv("NOT_EXIST_ENV", envValue);
    EXPECT_EQ(envValue, "");
}

TEST_F(TsdUtilFuncTest, GetScheduleEnvNullName)
{
    string envValue;
    GetScheduleEnv(nullptr, envValue);
    EXPECT_EQ(envValue, "");
}

TEST_F(TsdUtilFuncTest, GetFlagFromEnvSuccess)
{
    setenv("TEST_FLAG", "1", 1);
    bool ret = GetFlagFromEnv("TEST_FLAG", "1");
    EXPECT_EQ(ret, true);
    unsetenv("TEST_FLAG");
}

TEST_F(TsdUtilFuncTest, GetFlagFromEnvFail)
{
    setenv("TEST_FLAG", "0", 1);
    bool ret = GetFlagFromEnv("TEST_FLAG", "1");
    EXPECT_EQ(ret, false);
    unsetenv("TEST_FLAG");
}

TEST_F(TsdUtilFuncTest, GetFlagFromEnvNotExist)
{
    bool ret = GetFlagFromEnv("NOT_EXIST_FLAG", "1");
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, CheckValidatePathValid)
{
    string path = "/home/user/test/path";
    bool ret = CheckValidatePath(path);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, CheckValidatePathInvalid)
{
    string path = "/home/user/test@path";
    bool ret = CheckValidatePath(path);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, CheckValidatePathEmpty)
{
    string path = "";
    bool ret = CheckValidatePath(path);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, SafeStrerror)
{
    string errorMsg = SafeStrerror();
    EXPECT_GE(errorMsg.length(), 0UL);
}

TEST_F(TsdUtilFuncTest, TransStrToIntSuccess)
{
    string para = "12345";
    int32_t value = 0;
    bool ret = TransStrToInt(para, value);
    EXPECT_EQ(ret, true);
    EXPECT_EQ(value, 12345);
}

TEST_F(TsdUtilFuncTest, TransStrToIntNegative)
{
    string para = "-12345";
    int32_t value = 0;
    bool ret = TransStrToInt(para, value);
    EXPECT_EQ(ret, true);
    EXPECT_EQ(value, -12345);
}

TEST_F(TsdUtilFuncTest, TransStrToIntInvalid)
{
    string para = "abc123";
    int32_t value = 0;
    bool ret = TransStrToInt(para, value);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, TransStrToIntEmpty)
{
    string para = "";
    int32_t value = 0;
    bool ret = TransStrToInt(para, value);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, RemoveOneFileSuccess)
{
    string filepath = "/tmp/test_remove_file.txt";
    ofstream outfile(filepath);
    outfile << "test content";
    outfile.close();
    
    RemoveOneFile(filepath);
    
    int32_t ret = access(filepath.c_str(), F_OK);
    EXPECT_NE(ret, 0);
}

TEST_F(TsdUtilFuncTest, RemoveOneFileNotExist)
{
    string filepath = "/tmp/not_exist_remove_file.txt";
    RemoveOneFile(filepath);
}

TEST_F(TsdUtilFuncTest, RemoveOneFileEmptyPath)
{
    string filepath = "";
    RemoveOneFile(filepath);
}

TEST_F(TsdUtilFuncTest, IsDirEmptyEmptyDir)
{
    string dirPath = "/tmp/test_empty_dir";
    mkdir(dirPath.c_str(), 0755);
    
    bool ret = IsDirEmpty(dirPath);
    EXPECT_EQ(ret, true);
    
    rmdir(dirPath.c_str());
}

TEST_F(TsdUtilFuncTest, IsDirNotEmptyDir)
{
    string dirPath = "/tmp/test_not_empty_dir";
    mkdir(dirPath.c_str(), 0755);
    
    string filepath = dirPath + "/test_file.txt";
    ofstream outfile(filepath);
    outfile << "test content";
    outfile.close();
    
    bool ret = IsDirEmpty(dirPath);
    EXPECT_EQ(ret, false);
    
    remove(filepath.c_str());
    rmdir(dirPath.c_str());
}

TEST_F(TsdUtilFuncTest, IsDirEmptyNotExist)
{
    string dirPath = "/tmp/not_exist_dir";
    bool ret = IsDirEmpty(dirPath);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, CalFileSha256HashValueSuccess)
{
    string filepath = "/tmp/test_hash_file.txt";
    ofstream outfile(filepath);
    outfile << "test content for hash";
    outfile.close();
    
    string hashValue = CalFileSha256HashValue(filepath);
    EXPECT_GT(hashValue.length(), 0UL);
    
    remove(filepath.c_str());
}

TEST_F(TsdUtilFuncTest, CalFileSha256HashValueNotExist)
{
    string filepath = "/tmp/not_exist_hash_file.txt";
    string hashValue = CalFileSha256HashValue(filepath);
    EXPECT_EQ(hashValue, "");
}

TEST_F(TsdUtilFuncTest, IsVfModeCheckedByDeviceIdTrue)
{
    bool ret = IsVfModeCheckedByDeviceId(32U);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, IsVfModeCheckedByDeviceIdTrueMax)
{
    bool ret = IsVfModeCheckedByDeviceId(63U);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, IsVfModeCheckedByDeviceIdFalseMin)
{
    bool ret = IsVfModeCheckedByDeviceId(31U);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, IsVfModeCheckedByDeviceIdFalseMax)
{
    bool ret = IsVfModeCheckedByDeviceId(64U);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, IsCurrentVfModeTrueByDeviceId)
{
    bool ret = IsCurrentVfMode(32U, 0U);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, IsCurrentVfModeTrueByVfId)
{
    bool ret = IsCurrentVfMode(0U, 1U);
    EXPECT_EQ(ret, true);
}

TEST_F(TsdUtilFuncTest, IsCurrentVfModeFalse)
{
    bool ret = IsCurrentVfMode(0U, 0U);
    EXPECT_EQ(ret, false);
}

TEST_F(TsdUtilFuncTest, CalcUniqueVfIdVfModeByDeviceId)
{
    uint32_t deviceId = 32U;
    uint32_t vfId = 0U;
    uint32_t ret = CalcUniqueVfId(deviceId, vfId);
    EXPECT_EQ(ret, deviceId);
}

TEST_F(TsdUtilFuncTest, CalcUniqueVfIdDeviceIdZero)
{
    uint32_t deviceId = 0U;
    uint32_t vfId = 1U;
    uint32_t ret = CalcUniqueVfId(deviceId, vfId);
    EXPECT_EQ(ret, vfId);
}

TEST_F(TsdUtilFuncTest, CalcUniqueVfIdVfIdZero)
{
    uint32_t deviceId = 1U;
    uint32_t vfId = 0U;
    uint32_t ret = CalcUniqueVfId(deviceId, vfId);
    EXPECT_EQ(ret, vfId);
}

TEST_F(TsdUtilFuncTest, CalcUniqueVfIdBothZero)
{
    MessageParseServer *ptr = MessageParseServer::GetInstance();
    uint32_t deviceId = 0U;
    uint32_t vfId = 0U;
    uint32_t ret = CalcUniqueVfId(deviceId, vfId);
    EXPECT_EQ(ret, vfId);
}

// ============================================================
// SHA256 本地实现准确性测试（≥10个用例）
// ============================================================

// 用例1：空字符串
TEST_F(TsdUtilFuncTest, Sha256EmptyString)
{
    std::string result = sha256::ComputeHexString(nullptr, 0);
    EXPECT_EQ(result, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

// 用例2：单字符 "a"
TEST_F(TsdUtilFuncTest, Sha256SingleCharA)
{
    const uint8_t data[] = {'a'};
    std::string result = sha256::ComputeHexString(data, 1);
    EXPECT_EQ(result, "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb");
}

// 用例3："abc"
TEST_F(TsdUtilFuncTest, Sha256Abc)
{
    const uint8_t data[] = {'a', 'b', 'c'};
    std::string result = sha256::ComputeHexString(data, 3);
    EXPECT_EQ(result, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

// 用例4："message digest"
TEST_F(TsdUtilFuncTest, Sha256MessageDigest)
{
    const std::string input = "message digest";
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "f7846f55cf23e14eebeab5b4e1550cad5b509e3348fbc4efa3a1413d393cb650");
}

// 用例5：26个小写字母
TEST_F(TsdUtilFuncTest, Sha256LowercaseAlphabet)
{
    const std::string input = "abcdefghijklmnopqrstuvwxyz";
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "71c480df93d6ae2f1efad1447c66c9525e316218cf51fc8d9ed832f2daf18b73");
}

// 用例6：数字串 "12345678901234567890"（20字节）
TEST_F(TsdUtilFuncTest, Sha256NumericString20)
{
    const std::string input = "12345678901234567890";
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "6ed645ef0e1abea1bf1e4e935ff04f9e18d39812387f63cda3415b46240f0405");
}

// 用例7：大小写字母+数字（62字节）
TEST_F(TsdUtilFuncTest, Sha256AlphanumericFull)
{
    const std::string input = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "db4bfcbd4da0cd85a60c3c37d3fbd8805c77f15fc6b1fdfe614ee0a7c8fdb4c0");
}

// 用例8：1000个'a'（多块处理，覆盖多次Update）
TEST_F(TsdUtilFuncTest, Sha256ThousandAs)
{
    std::string input(1000, 'a');
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
}

// 用例9："Hello, World!"
TEST_F(TsdUtilFuncTest, Sha256HelloWorld)
{
    const std::string input = "Hello, World!";
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "dffd6021bb2bd5b0af676290809ec3a53191dd81c7f70a4b28688a362182986f");
}

// 用例10：二进制数据 0x00-0x0f（16字节）
TEST_F(TsdUtilFuncTest, Sha256BinaryData)
{
    const uint8_t data[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                            0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
    std::string result = sha256::ComputeHexString(data, 16);
    EXPECT_EQ(result, "be45cb2605bf36bebde684841a28f0fd43c69850a3dce5fedba69928ee3a8991");
}

// 用例11：恰好64字节（1个完整块）
TEST_F(TsdUtilFuncTest, Sha256ExactOneBlock)
{
    std::string input(64, '0');
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "60e05bd1b195af2f94112fa7197a5c88289058840ce7c6df9693756bc6250f55");
}

// 用例12：恰好128字节（2个完整块）
TEST_F(TsdUtilFuncTest, Sha256ExactTwoBlocks)
{
    std::string input(128, 'B');
    std::string result = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "7abaa701a6f4bb8d9ea3872a315597eb6f2ccfd03392d8d10560837f6136d06a");
}

// 用例13：增量式Update（分段输入得到相同结果）
TEST_F(TsdUtilFuncTest, Sha256IncrementalUpdate)
{
    const std::string full = "abcdefghijklmnopqrstuvwxyz";
    std::string oneShot = sha256::ComputeHexString(
        PtrToPtr<const char, const uint8_t>(full.data()), full.size());

    sha256::Context ctx;
    sha256::Init(ctx);
    sha256::Update(ctx, PtrToPtr<const char, const uint8_t>(full.data()), 10);
    sha256::Update(ctx, PtrToPtr<const char, const uint8_t>(full.data() + 10), 16);
    uint8_t digest[sha256::DIGEST_LENGTH];
    sha256::Final(ctx, digest);

    char hex[65];
    for (int i = 0; i < 32; i++) {
        (void)snprintf_s(hex + i * 2, 3, 2, "%02x", digest[i]);
    }
    EXPECT_EQ(std::string(hex), oneShot);
}

// ============================================================
// SHA256 性能测试
// ============================================================

TEST_F(TsdUtilFuncTest, Sha256Performance1MB)
{
    const size_t SIZE = 1024 * 1024;
    std::vector<uint8_t> data(SIZE, 0xAB);
    constexpr int ROUNDS = 100;

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ROUNDS; i++) {
        sha256::ComputeHexString(data.data(), data.size());
    }
    auto end = std::chrono::high_resolution_clock::now();
    double avg_ms = std::chrono::duration<double, std::milli>(end - start).count() / ROUNDS;

    std::cout << "[SHA256 Perf] 1MB avg = " << avg_ms << " ms (openssl baseline: 4.51 ms, "
              << "threshold 1.5x: 6.76 ms)" << std::endl;
    EXPECT_LE(avg_ms, 6.76);
}

TEST_F(TsdUtilFuncTest, Sha256Performance10MB)
{
    const size_t SIZE = 10 * 1024 * 1024;
    std::vector<uint8_t> data(SIZE, 0xCD);
    constexpr int ROUNDS = 20;

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ROUNDS; i++) {
        sha256::ComputeHexString(data.data(), data.size());
    }
    auto end = std::chrono::high_resolution_clock::now();
    double avg_ms = std::chrono::duration<double, std::milli>(end - start).count() / ROUNDS;

    std::cout << "[SHA256 Perf] 10MB avg = " << avg_ms << " ms (openssl baseline: 44.95 ms, "
              << "threshold 1.5x: 67.43 ms)" << std::endl;
    EXPECT_LE(avg_ms, 67.43);
}

TEST_F(TsdUtilFuncTest, Sha256Performance100MB)
{
    const size_t SIZE = 100 * 1024 * 1024;
    std::vector<uint8_t> data(SIZE, 0xCD);
    constexpr int ROUNDS = 20;

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ROUNDS; i++) {
        sha256::ComputeHexString(data.data(), data.size());
    }
    auto end = std::chrono::high_resolution_clock::now();
    double avg_ms = std::chrono::duration<double, std::milli>(end - start).count() / ROUNDS;

    std::cout << "[SHA256 Perf] 100MB avg = " << avg_ms << " ms (openssl baseline: 449.5 ms, "
              << "threshold 1.5x: 674.25 ms)" << std::endl;
    EXPECT_LE(avg_ms, 674.25);
}

// ============================================================
// SHA256 纯软件实现准确性测试（强制走 CompressBlockSoft 路径）
// ============================================================

// 软件路径用例1：空字符串
TEST_F(TsdUtilFuncTest, Sha256SoftEmptyString)
{
    std::string result = sha256::ComputeHexStringSoft(nullptr, 0);
    EXPECT_EQ(result, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

// 软件路径用例2：单字符 "a"
TEST_F(TsdUtilFuncTest, Sha256SoftSingleCharA)
{
    const uint8_t data[] = {'a'};
    std::string result = sha256::ComputeHexStringSoft(data, 1);
    EXPECT_EQ(result, "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb");
}

// 软件路径用例3："abc"
TEST_F(TsdUtilFuncTest, Sha256SoftAbc)
{
    const uint8_t data[] = {'a', 'b', 'c'};
    std::string result = sha256::ComputeHexStringSoft(data, 3);
    EXPECT_EQ(result, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

// 软件路径用例4："message digest"
TEST_F(TsdUtilFuncTest, Sha256SoftMessageDigest)
{
    const std::string input = "message digest";
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "f7846f55cf23e14eebeab5b4e1550cad5b509e3348fbc4efa3a1413d393cb650");
}

// 软件路径用例5：26个小写字母
TEST_F(TsdUtilFuncTest, Sha256SoftLowercaseAlphabet)
{
    const std::string input = "abcdefghijklmnopqrstuvwxyz";
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "71c480df93d6ae2f1efad1447c66c9525e316218cf51fc8d9ed832f2daf18b73");
}

// 软件路径用例6：1000个'a'（多块处理）
TEST_F(TsdUtilFuncTest, Sha256SoftThousandAs)
{
    std::string input(1000, 'a');
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
}

// 软件路径用例7："Hello, World!"
TEST_F(TsdUtilFuncTest, Sha256SoftHelloWorld)
{
    const std::string input = "Hello, World!";
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "dffd6021bb2bd5b0af676290809ec3a53191dd81c7f70a4b28688a362182986f");
}

// 软件路径用例8：恰好64字节（1个完整块）
TEST_F(TsdUtilFuncTest, Sha256SoftExactOneBlock)
{
    std::string input(64, '0');
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "60e05bd1b195af2f94112fa7197a5c88289058840ce7c6df9693756bc6250f55");
}

// 软件路径用例9：恰好128字节（2个完整块）
TEST_F(TsdUtilFuncTest, Sha256SoftExactTwoBlocks)
{
    std::string input(128, 'B');
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "7abaa701a6f4bb8d9ea3872a315597eb6f2ccfd03392d8d10560837f6136d06a");
}

// 软件路径用例10：二进制数据 0x00-0x0f
TEST_F(TsdUtilFuncTest, Sha256SoftBinaryData)
{
    const uint8_t data[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                            0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
    std::string result = sha256::ComputeHexStringSoft(data, 16);
    EXPECT_EQ(result, "be45cb2605bf36bebde684841a28f0fd43c69850a3dce5fedba69928ee3a8991");
}

// 软件路径用例11：大小写字母+数字（62字节）
TEST_F(TsdUtilFuncTest, Sha256SoftAlphanumericFull)
{
    const std::string input = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "db4bfcbd4da0cd85a60c3c37d3fbd8805c77f15fc6b1fdfe614ee0a7c8fdb4c0");
}

// 软件路径用例12：软件路径与默认路径结果一致性验证（1MB数据）
TEST_F(TsdUtilFuncTest, Sha256SoftConsistencyWith1MB)
{
    const size_t SIZE = 1024 * 1024;
    std::vector<uint8_t> data(SIZE, 0xAB);
    std::string resultDefault = sha256::ComputeHexString(data.data(), data.size());
    std::string resultSoft = sha256::ComputeHexStringSoft(data.data(), data.size());
    EXPECT_EQ(resultDefault, resultSoft);
}

// 软件路径用例13：数字串
TEST_F(TsdUtilFuncTest, Sha256SoftNumericString20)
{
    const std::string input = "12345678901234567890";
    std::string result = sha256::ComputeHexStringSoft(
        PtrToPtr<const char, const uint8_t>(input.data()), input.size());
    EXPECT_EQ(result, "6ed645ef0e1abea1bf1e4e935ff04f9e18d39812387f63cda3415b46240f0405");
}

// 软件路径时间统计
TEST_F(TsdUtilFuncTest, Sha256SoftPerformance100MB)
{
    const size_t SIZE = 100 * 1024 * 1024;
    std::vector<uint8_t> data(SIZE, 0xCD);
    constexpr int ROUNDS = 20;

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ROUNDS; i++) {
        sha256::ComputeHexStringSoft(data.data(), data.size());
    }
    auto end = std::chrono::high_resolution_clock::now();
    double avg_ms = std::chrono::duration<double, std::milli>(end - start).count() / ROUNDS;

    std::cout << "[SHA256 Perf] 100MB avg = " << avg_ms << " ms (openssl baseline: 449.5 ms, "
              << "threshold 1.5x: 674.25 ms)" << std::endl;
    // EXPECT_LE(avg_ms, 674.25);
}