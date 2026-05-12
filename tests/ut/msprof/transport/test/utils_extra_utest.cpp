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
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string>
#include <vector>

#define protected public
#define private public
#include "utils/utils.h"
#include "errno/error_code.h"

using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::error;

namespace {
const std::string kTmpDir = "/tmp/transport_extra_utils";

void EnsureDir(const std::string &p)
{
    (void)mkdir(p.c_str(), 0755);
}

void RemoveTree(const std::string &p)
{
    Utils::RemoveDir(p, true);
}

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class UTILS_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        RemoveTree(kTmpDir);
        EnsureDir(kTmpDir);
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        RemoveTree(kTmpDir);
    }
};

TEST_F(UTILS_EXTRA_TEST, StringHelpers)
{
    EXPECT_EQ("ABC", Utils::ToUpper("abc"));
    EXPECT_EQ("abc", Utils::ToLower("ABC"));
    EXPECT_EQ("hello", Utils::Trim("   hello   "));
    EXPECT_EQ("", Utils::Trim("     "));
    EXPECT_EQ("xy", Utils::LeftTrim("##xy", "#"));
    EXPECT_EQ("", Utils::LeftTrim("####", "#"));
    EXPECT_EQ("abc", Utils::LeftTrim("abc", ""));
    EXPECT_EQ("", Utils::LeftTrim("", "#"));

    std::vector<std::string> paths = {"a", "b", "c"};
    EXPECT_NE("", Utils::JoinPath(paths));
    EXPECT_EQ("", Utils::JoinPath({}));

    EXPECT_TRUE(Utils::IsAllDigit("01234"));
    EXPECT_FALSE(Utils::IsAllDigit("12a34"));
    EXPECT_FALSE(Utils::IsAllDigit(""));

    std::string s = "hello\n";
    Utils::RemoveEndCharacter(s);
    EXPECT_EQ("hello", s);
    std::string s2 = "hello";
    Utils::RemoveEndCharacter(s2);
    EXPECT_EQ("hello", s2);
    std::string s3;
    Utils::RemoveEndCharacter(s3);
    EXPECT_TRUE(s3.empty());

    std::string p;
    Utils::EnsureEndsInSlash(p);
    EXPECT_TRUE(p.empty());
    p = "abc";
    Utils::EnsureEndsInSlash(p);
    EXPECT_EQ("abc/", p);
    p = "abc/";
    Utils::EnsureEndsInSlash(p);
    EXPECT_EQ("abc/", p);
}

TEST_F(UTILS_EXTRA_TEST, NumberConversions)
{
    EXPECT_TRUE(Utils::CheckStringIsUnsignedIntNum("1234"));
    EXPECT_FALSE(Utils::CheckStringIsUnsignedIntNum(""));
    EXPECT_FALSE(Utils::CheckStringIsUnsignedIntNum("12a"));
    EXPECT_FALSE(Utils::CheckStringIsUnsignedIntNum("99999999999999"));

    EXPECT_TRUE(Utils::CheckStringIsNonNegativeIntNum("100"));
    EXPECT_FALSE(Utils::CheckStringIsNonNegativeIntNum("-1"));
    EXPECT_FALSE(Utils::CheckStringIsNonNegativeIntNum("abc"));
    EXPECT_FALSE(Utils::CheckStringIsNonNegativeIntNum(""));

    EXPECT_TRUE(Utils::CheckStringNumRange("100", "1000"));
    EXPECT_TRUE(Utils::CheckStringNumRange("999", "999"));
    EXPECT_FALSE(Utils::CheckStringNumRange("1000", "999"));
    EXPECT_FALSE(Utils::CheckStringNumRange("99a", "1000"));

    uint64_t u64 = 0;
    EXPECT_TRUE(Utils::StrToUint64(u64, "42"));
    EXPECT_EQ(42U, u64);
    EXPECT_FALSE(Utils::StrToUint64(u64, ""));
    EXPECT_FALSE(Utils::StrToUint64(u64, "abc"));
    EXPECT_FALSE(Utils::StrToUint64(u64, "-1"));

    uint32_t u32 = 0;
    EXPECT_TRUE(Utils::StrToUint32(u32, "1234"));
    EXPECT_EQ(1234U, u32);
    EXPECT_FALSE(Utils::StrToUint32(u32, ""));
    EXPECT_FALSE(Utils::StrToUint32(u32, "x"));

    int32_t i32 = 0;
    EXPECT_TRUE(Utils::StrToInt32(i32, "100"));
    EXPECT_EQ(100, i32);
    EXPECT_TRUE(Utils::StrToInt32(i32, "-100"));
    EXPECT_EQ(-100, i32);
    EXPECT_FALSE(Utils::StrToInt32(i32, ""));
    EXPECT_FALSE(Utils::StrToInt32(i32, "abc"));
    EXPECT_FALSE(Utils::StrToInt32(i32, "12a"));

    double d = 0.0;
    EXPECT_TRUE(Utils::StrToDouble(d, "3.14"));
    EXPECT_DOUBLE_EQ(3.14, d);
    EXPECT_FALSE(Utils::StrToDouble(d, ""));
    EXPECT_FALSE(Utils::StrToDouble(d, "abc"));
    EXPECT_FALSE(Utils::StrToDouble(d, "12abc"));

    EXPECT_NE("", Utils::ConvertIntToStr(100));
    EXPECT_NE("", Utils::ConvertIntToStr(1));

    EXPECT_EQ("ff", Utils::Int2HexStr<uint32_t>(0xFFU));
    EXPECT_EQ("0", Utils::Int2HexStr<uint32_t>(0U));
    EXPECT_EQ("100", Utils::Int2HexStr<uint32_t>(0x100U));
}

TEST_F(UTILS_EXTRA_TEST, PathHelpers)
{
    EXPECT_EQ("/a/b", Utils::DirName("/a/b/c.txt"));
    EXPECT_EQ("c.txt", Utils::BaseName("/a/b/c.txt"));
    EXPECT_EQ(".", Utils::DirName("file"));
    EXPECT_EQ("file", Utils::BaseName("file"));

    std::string dir, base;
    EXPECT_EQ(PROFILING_SUCCESS, Utils::SplitPath("/a/b/file", dir, base));
    EXPECT_EQ("/a/b", dir);
    EXPECT_EQ("file", base);

    EXPECT_EQ("xy.log", Utils::GetInfoPrefix("xy.log.txt"));
    EXPECT_EQ("txt", Utils::GetInfoSuffix("xy.log.txt"));
    EXPECT_EQ("", Utils::GetInfoPrefix("noext"));
    EXPECT_EQ("", Utils::GetInfoSuffix("noext"));

    EXPECT_EQ("a.b", Utils::PackDotInfo("a", "b"));

    std::string rp;
    EXPECT_EQ(PROFILING_FAILED, Utils::RelativePath("a", "/abs/", rp));
    EXPECT_EQ(PROFILING_FAILED, Utils::RelativePath("/abs/a", "rel", rp));

    EXPECT_FALSE(Utils::IsDir(""));
    EXPECT_TRUE(Utils::IsDir(kTmpDir));
    EXPECT_FALSE(Utils::IsDir("/no/such/path/here"));

    std::string filePath = kTmpDir + "/f1";
    WriteText(filePath, "abc");
    EXPECT_TRUE(Utils::IsFileExist(filePath));
    EXPECT_FALSE(Utils::IsFileExist(kTmpDir + "/no_such_file"));
    EXPECT_FALSE(Utils::IsFileExist(""));

    EXPECT_TRUE(Utils::IsDirAccessible(kTmpDir));
    EXPECT_FALSE(Utils::IsDirAccessible(kTmpDir + "/no_such_dir"));

    EXPECT_FALSE(Utils::IsSoftLink(filePath));
    (void)Utils::IsSoftLink("");

    int64_t sz = Utils::GetFileSize(filePath);
    EXPECT_GE(sz, 0);
    EXPECT_LT(Utils::GetFileSize(kTmpDir + "/no_such"), 0);

    unsigned long long volSize = 0;
    int32_t vret = Utils::GetVolumeSize(kTmpDir, volSize, VolumeSize::AVAIL_SIZE);
    (void)vret;
    (void)Utils::GetVolumeSize(kTmpDir, volSize, VolumeSize::FREE_SIZE);
    (void)Utils::GetVolumeSize(kTmpDir, volSize, VolumeSize::TOTAL_SIZE);
    (void)Utils::GetVolumeSize("/no_such_path_xyz_123", volSize, VolumeSize::AVAIL_SIZE);

    std::string canon = Utils::CanonicalizePath(filePath);
    EXPECT_FALSE(canon.empty());
    EXPECT_TRUE(Utils::CanonicalizePath(kTmpDir + "/no_such_file").empty());

    std::string nestedDir = kTmpDir + "/nested_a/nested_b";
    EXPECT_EQ(PROFILING_SUCCESS, Utils::CreateDir(nestedDir));
    EXPECT_TRUE(Utils::IsDir(nestedDir));
    EXPECT_EQ(PROFILING_SUCCESS, Utils::CreateDir(nestedDir));
}

TEST_F(UTILS_EXTRA_TEST, FileListing)
{
    std::vector<std::string> files;
    Utils::GetFiles(kTmpDir, false, files, 0);
    files.clear();
    Utils::GetFiles("", true, files, 0);
    files.clear();
    Utils::GetFiles(kTmpDir, true, files, 100);

    WriteText(kTmpDir + "/a.txt", "1");
    WriteText(kTmpDir + "/b.txt", "2");
    EnsureDir(kTmpDir + "/sub");
    WriteText(kTmpDir + "/sub/c.txt", "3");

    std::vector<std::string> files2;
    Utils::GetFiles(kTmpDir, false, files2, 0);
    EXPECT_GE(files2.size(), 2U);

    std::vector<std::string> files3;
    Utils::GetFiles(kTmpDir, true, files3, 0);
    EXPECT_GE(files3.size(), 3U);

    std::vector<std::string> child;
    Utils::GetChildFilenames(kTmpDir, child);
    EXPECT_FALSE(child.empty());

    std::vector<std::string> dirs;
    Utils::GetChildDirs(kTmpDir, false, dirs, 0);
    EXPECT_FALSE(dirs.empty());
    dirs.clear();
    Utils::GetChildDirs("", true, dirs, 0);
    dirs.clear();
    Utils::GetChildDirs(kTmpDir, true, dirs, 100);
}

TEST_F(UTILS_EXTRA_TEST, ProfMallocFree)
{
    void *p = Utils::ProfMalloc(0);
    EXPECT_EQ(nullptr, p);

    p = Utils::ProfMalloc(64);
    EXPECT_NE(nullptr, p);
    Utils::ProfFree(p);
    EXPECT_EQ(nullptr, p);

    Utils::ProfFree(p);
    EXPECT_EQ(nullptr, p);
}

TEST_F(UTILS_EXTRA_TEST, CoresAndEvents)
{
    std::vector<int32_t> cores = {0, 1, 2};
    EXPECT_EQ("0,1,2", Utils::GetCoresStr(cores, ","));
    EXPECT_EQ("", Utils::GetCoresStr({}, ","));

    std::vector<std::string> events = {"e0", "e1"};
    EXPECT_EQ("e0,e1", Utils::GetEventsStr(events, ","));
    EXPECT_EQ("", Utils::GetEventsStr({}, ","));
}

TEST_F(UTILS_EXTRA_TEST, TimeRelated)
{
    unsigned long long t = Utils::GetClockRealtime();
    EXPECT_GT(t, 0U);

    unsigned long long m = Utils::GetClockMonotonicRaw();
    EXPECT_GT(m, 0U);

    Utils::GetCPUCycleCounter();

    EXPECT_EQ(PROFILING_SUCCESS, Utils::UsleepInterupt(1000));

    std::string ts = Utils::TimestampToTime("1700000000000", 1000);
    EXPECT_FALSE(ts.empty());
    ts = Utils::TimestampToTime("1700000000", 1);
    EXPECT_FALSE(ts.empty());
    ts = Utils::TimestampToTime("", 1);

    std::string hostTime = Utils::GetHostTime();
    EXPECT_FALSE(hostTime.empty());

    uint64_t mono = Utils::GreenwichToMonotonic(1700000000ULL);
    (void)mono;
}

TEST_F(UTILS_EXTRA_TEST, EnvAndHome)
{
    EXPECT_EQ("", Utils::HandleEnvString(nullptr));
    const char *envv = "TESTVAL";
    EXPECT_EQ(std::string("TESTVAL"), Utils::HandleEnvString(envv));

    std::string home = Utils::IdeGetHomedir();
    (void)home;

    std::string pathOnly = "/no/wave";
    EXPECT_EQ(pathOnly, Utils::IdeReplaceWaveWithHomedir(pathOnly));
    EXPECT_EQ("~", Utils::IdeReplaceWaveWithHomedir("~"));
    std::string wavePath = "~/x";
    std::string expanded = Utils::IdeReplaceWaveWithHomedir(wavePath);
    EXPECT_FALSE(expanded.empty());

    Utils::PrintSysErrorMsg();
    char *err = Utils::GetErrno();
    (void)err;

    EXPECT_FALSE(Utils::IsDynProfMode());
}

TEST_F(UTILS_EXTRA_TEST, ProfDirCreation)
{
    EXPECT_NE("", Utils::CreatePidStr("123"));
    EXPECT_NE("", Utils::CreatePidStr("12345678901234"));

    std::string pdir = Utils::CreateProfDir(0);
    EXPECT_FALSE(pdir.empty());

    std::string pdir2 = Utils::CreateProfDir(999999);
    EXPECT_FALSE(pdir2.empty());

    std::string hdir = Utils::CreateHelperDir(1, "123");
    EXPECT_FALSE(hdir.empty());

    std::string sdir = Utils::CreateProfDirSuffix(2, "SUF", "PROF_");
    EXPECT_FALSE(sdir.empty());

    EXPECT_EQ("host", Utils::CreateResultPath("64"));
    EXPECT_EQ("device_0", Utils::CreateResultPath("0"));

    std::string traceId = Utils::ProfCreateId(0x123456);
    EXPECT_FALSE(traceId.empty());

    uint8_t data[10] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A};
    uint32_t sig = Utils::GenerateSignature(data, sizeof(data));
    EXPECT_NE(0U, sig);
    EXPECT_EQ(~0U, Utils::GenerateSignature(nullptr, 10));
}

TEST_F(UTILS_EXTRA_TEST, ChecksAndBin)
{
    EXPECT_TRUE(Utils::IsAppName("/usr/bin/myapp"));
    EXPECT_FALSE(Utils::IsAppName("/usr/bin/bash"));
    EXPECT_FALSE(Utils::IsAppName("/usr/bin/sh"));
    EXPECT_FALSE(Utils::IsAppName("/usr/bin/python3"));
    EXPECT_FALSE(Utils::IsAppName("/usr/bin/pmupload"));

    EXPECT_TRUE(Utils::CheckDuplicateStrings("abcabc", "x"));
    EXPECT_FALSE(Utils::CheckDuplicateStrings("abcabc", "abc"));
    EXPECT_TRUE(Utils::CheckDuplicateStrings("abc", "abc"));
    EXPECT_FALSE(Utils::CheckDuplicateStrings("abc", ""));

    EXPECT_TRUE(Utils::CheckPathWithInvalidChar("/usr/bin/ok"));
    EXPECT_FALSE(Utils::CheckPathWithInvalidChar("/usr/bin/<bad>"));
    EXPECT_FALSE(Utils::CheckPathWithInvalidChar("/usr/bin/with\n"));

    const char *argv[2] = {"prog", nullptr};
    EXPECT_TRUE(Utils::CheckInputArgsLength(1, argv));
    EXPECT_FALSE(Utils::CheckInputArgsLength(1000, argv));
    EXPECT_FALSE(Utils::CheckInputArgsLength(1, nullptr));

    EXPECT_FALSE(Utils::CheckBinValid("/no/such/binary/xx"));
    EXPECT_FALSE(Utils::CheckBinValid(""));
    EXPECT_FALSE(Utils::CheckBinValid(kTmpDir));

    std::string fpath = kTmpDir + "/myfile";
    WriteText(fpath, "ok");
    chmod(fpath.c_str(), 0644);
    EXPECT_FALSE(Utils::CheckBinValid(fpath));
    chmod(fpath.c_str(), 0755);
    EXPECT_TRUE(Utils::CheckBinValid(fpath));
}

TEST_F(UTILS_EXTRA_TEST, FileWritersAndDumps)
{
    std::string dumpPath = kTmpDir + "/dump.bin";
    const char data[] = "abc";
    EXPECT_EQ(PROFILING_SUCCESS, Utils::DumpFile(dumpPath, data, sizeof(data) - 1));
    EXPECT_EQ(3, Utils::GetFileSize(dumpPath));
    EXPECT_EQ(PROFILING_SUCCESS, Utils::DumpFile(dumpPath, data, sizeof(data) - 1));
    EXPECT_EQ(6, Utils::GetFileSize(dumpPath));

    EXPECT_EQ(PROFILING_FAILED, Utils::DumpFile("/no/such/dir/dump.bin", data, sizeof(data) - 1));

    int32_t wr = WriteFile(dumpPath, "myrec", "profname");
    EXPECT_EQ(PROFILING_SUCCESS, wr);
    wr = WriteFile("/no/such/dir/x", "myrec", "profname");
    EXPECT_EQ(PROFILING_FAILED, wr);

    std::string jsonFile = kTmpDir + "/timeline.json";
    Utils::GenTimeLineJsonFile(jsonFile, "[1,2,3]");
    EXPECT_TRUE(Utils::IsFileExist(jsonFile));
    Utils::GenTimeLineJsonFile("/no/such/dir/x.json", "[]");
}

TEST_F(UTILS_EXTRA_TEST, CwdAndAbsolutePath)
{
    std::string cwd = Utils::GetCwdString();
    EXPECT_FALSE(cwd.empty());

    EXPECT_EQ("", Utils::RelativePathToAbsolutePath(""));
    std::string abs1 = Utils::RelativePathToAbsolutePath("rel/path");
    EXPECT_FALSE(abs1.empty());
    EXPECT_EQ("/abs/path", Utils::RelativePathToAbsolutePath("/abs/path"));

    std::string self = Utils::GetSelfPath();
    (void)self;

    EXPECT_EQ(getpid(), Utils::GetPid());
}

TEST_F(UTILS_EXTRA_TEST, StringBuilderJoin)
{
    UtilsStringBuilder<int32_t> builder;
    EXPECT_EQ("", builder.Join({}, ","));
    EXPECT_EQ("1", builder.Join({1}, ","));
    EXPECT_EQ("1,2,3", builder.Join({1, 2, 3}, ","));

    UtilsStringBuilder<std::string> sbuilder;
    EXPECT_EQ("a:b", sbuilder.Join({"a", "b"}, ":"));
}

TEST_F(UTILS_EXTRA_TEST, ChangeWorkDirAndExec)
{
    int32_t r = Utils::ChangeWorkDir(kTmpDir + "/myfile_for_chdir");
    (void)r;

    ExecCmdParams ep{"echo hi", false, ""};
    EXPECT_EQ("echo hi", ep.cmd);
    EXPECT_FALSE(ep.async);

    char progBuf[] = "prog";
    char envBuf[] = "E=1";
    char *const argvArr[] = {progBuf, nullptr};
    char *const envpArr[] = {envBuf, nullptr};
    ExecCmdArgv ea{argvArr, 1, envpArr, 1};
    EXPECT_EQ(1, ea.argvCount);
    EXPECT_EQ(1, ea.envCount);
}

TEST_F(UTILS_EXTRA_TEST, RemoveDirRecursive)
{
    EnsureDir(kTmpDir + "/rd");
    EnsureDir(kTmpDir + "/rd/sub");
    WriteText(kTmpDir + "/rd/a", "1");
    WriteText(kTmpDir + "/rd/sub/b", "2");
    Utils::RemoveDir(kTmpDir + "/rd", true);
    EXPECT_FALSE(Utils::IsDir(kTmpDir + "/rd"));

    EnsureDir(kTmpDir + "/rd2");
    WriteText(kTmpDir + "/rd2/x", "1");
    Utils::RemoveDir(kTmpDir + "/rd2", false);
    EXPECT_TRUE(Utils::IsDir(kTmpDir + "/rd2"));

    Utils::RemoveDir("", true);
    Utils::RemoveDir("/no/such/dir/abc", true);
}
