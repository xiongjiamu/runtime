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
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <sys/stat.h>

#define protected public
#define private public
#include "transport/file_ageing.h"
#include "transport/file_slice.h"
#include "message/codec.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "config/config.h"
#include "proto/profiler.pb.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::config;
using namespace analysis::dvvp::message;

namespace {
const std::string kMTmpDir = "/tmp/transport_misc_extra";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class EXTRA_MISC_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kMTmpDir, true);
        EnsureDir(kMTmpDir);
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        Utils::RemoveDir(kMTmpDir, true);
    }
};

TEST_F(EXTRA_MISC_TEST, FileAgeing_AppendAndPair)
{
    FileAgeing ageing(kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // append AICORE_DATA & HWTS_DATA to trigger PairInsertList
    ageing.AppendAgeingFile(kMTmpDir + "/" + AICORE_DATA + ".slice_0",
                            kMTmpDir + "/" + AICORE_DATA + ".slice_0.done", 100, 50);
    ageing.AppendAgeingFile(kMTmpDir + "/" + HWTS_DATA + ".slice_0",
                            kMTmpDir + "/" + HWTS_DATA + ".slice_0.done", 100, 50);

    ageing.AppendAgeingFile(kMTmpDir + "/" + AICORE_DATA + ".slice_1",
                            kMTmpDir + "/" + AICORE_DATA + ".slice_1.done", 100, 50);
    ageing.AppendAgeingFile(kMTmpDir + "/" + HWTS_DATA + ".slice_1",
                            kMTmpDir + "/" + HWTS_DATA + ".slice_1.done", 100, 50);

    ageing.AppendAgeingFile(kMTmpDir + "/normal.slice_0",
                            kMTmpDir + "/normal.slice_0.done", 100, 50);

    // empty paths skipped
    ageing.AppendAgeingFile("", "x", 100, 50);
    ageing.AppendAgeingFile("x", "", 100, 50);

    // noAgeing file
    ageing.AppendAgeingFile(kMTmpDir + "/info.json",
                            kMTmpDir + "/info.json.done", 100, 50);

    // file without "." extension fails CutSliceNum
    ageing.AppendAgeingFile(kMTmpDir + "/noslicebadname",
                            kMTmpDir + "/noslicebadname.done", 100, 50);
}

TEST_F(EXTRA_MISC_TEST, FileAgeing_StorageLimitOverNormalRange)
{
    FileAgeing ageing(kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());
    ageing.storagedFileSize_ = static_cast<uint64_t>(1) << 51;  // > maxStoragedFileSize
    ageing.AppendAgeingFile(kMTmpDir + "/x.slice_0", kMTmpDir + "/x.slice_0.done", 100, 50);
}

TEST_F(EXTRA_MISC_TEST, FileAgeing_IsNeedAgeing)
{
    FileAgeing ageing(kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());
    EXPECT_FALSE(ageing.IsNeedAgeingFile());

    ageing.storagedFileSize_ = ageing.storageVolumeUpThd_ + 10;
    (void)ageing.IsNeedAgeingFile();

    // not inited
    FileAgeing notInit(kMTmpDir, "300MB");
    EXPECT_FALSE(notInit.IsNeedAgeingFile());
}

TEST_F(EXTRA_MISC_TEST, FileAgeing_RemoveAgeing)
{
    FileAgeing ageing(kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // Create real files so remove() succeeds
    WriteText(kMTmpDir + "/a.slice_0", "1");
    WriteText(kMTmpDir + "/a.slice_0.done", "2");
    WriteText(kMTmpDir + "/a.slice_1", "1");
    WriteText(kMTmpDir + "/a.slice_1.done", "2");
    ageing.AppendAgeingFile(kMTmpDir + "/a.slice_0", kMTmpDir + "/a.slice_0.done", 1, 1);
    ageing.AppendAgeingFile(kMTmpDir + "/a.slice_1", kMTmpDir + "/a.slice_1.done", 1, 1);
    ageing.overThdSize_ = 1;
    ageing.RemoveAgeingFile();
}

TEST_F(EXTRA_MISC_TEST, FileSlice_SaveValidData)
{
    FileSlice slice(1, kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    req->fileName = "abc.data";
    req->chunk = "abc";
    req->chunkSize = 3;
    req->offset = 0;
    req->isLastChunk = false;
    req->chunkModule = static_cast<int32_t>(PROFILING_DEFAULT_DATA_MODULE);
    int32_t r = slice.SaveDataToLocalFiles(req, kMTmpDir);
    (void)r;

    // last chunk to trigger HandleFileCompletion
    req->isLastChunk = true;
    r = slice.SaveDataToLocalFiles(req, kMTmpDir);
    (void)r;

    // ctrl module
    req->chunkModule = static_cast<int32_t>(PROFILING_IS_CTRL_DATA);
    req->fileName = "ctrl.data";
    req->offset = static_cast<size_t>(-1);
    r = slice.SaveDataToLocalFiles(req, kMTmpDir);
    (void)r;
}

TEST_F(EXTRA_MISC_TEST, FileSlice_FlushByJobID)
{
    FileSlice slice(1, kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    int32_t r = slice.FileSliceFlushByJobID("relpath", "0");
    (void)r;
}

TEST_F(EXTRA_MISC_TEST, FileSlice_DoneFile)
{
    FileSlice slice(1, kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    bool b = slice.CreateDoneFile(kMTmpDir + "/x.data", "100", "1", "2", "k");
    (void)b;
    b = slice.CreateDoneFile("/no/path/x.data", "100", "1", "2", "k");
    (void)b;
}

TEST_F(EXTRA_MISC_TEST, FileSlice_CheckDirAndMessage)
{
    FileSlice slice(1, kMTmpDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<analysis::dvvp::ProfileFileChunk>();
    req->fileName = "f.data";
    req->chunkSize = 100;
    int32_t r = slice.CheckDirAndMessage(req, kMTmpDir);
    (void)r;
    // nullptr request -> deterministic PROFILING_FAILED (see file_slice.cpp:218)
    r = slice.CheckDirAndMessage(nullptr, kMTmpDir);
    EXPECT_EQ(PROFILING_FAILED, r);
}

TEST_F(EXTRA_MISC_TEST, Codec_EncodeNullMessage)
{
    std::string s = EncodeMessage(nullptr);
    EXPECT_TRUE(s.empty());

    auto sp = EncodeMessageShared(nullptr);
    EXPECT_EQ(nullptr, sp);
}

TEST_F(EXTRA_MISC_TEST, Codec_DecodeBuf_TooLargeOrTooSmall)
{
    std::string tooBig(MSVP_DECODE_MESSAGE_MAX_LEN + 100, 'a');
    EXPECT_EQ(nullptr, DecodeMessage(tooBig));

    std::string tooSmall = "ab";
    EXPECT_EQ(nullptr, DecodeMessage(tooSmall));
}

TEST_F(EXTRA_MISC_TEST, Codec_EncodeDecode_Roundtrip)
{
    auto msg = CreateMessage("profiler.PROFILER_DATA");
    if (msg != nullptr) {
        std::string s = EncodeMessage(msg);
        (void)s;
        auto sp = EncodeMessageShared(msg);
        (void)sp;
        if (!s.empty()) {
            auto m2 = DecodeMessage(s);
            (void)m2;
        }
    }
}

TEST_F(EXTRA_MISC_TEST, Codec_CreateMessage_Invalid)
{
    auto msg = CreateMessage("no.such.type");
    EXPECT_EQ(nullptr, msg);
}

TEST_F(EXTRA_MISC_TEST, Codec_AppendMessage_Null)
{
    std::string out;
    EXPECT_FALSE(AppendMessage(out, nullptr));
}

TEST_F(EXTRA_MISC_TEST, Codec_DecodeMessage_BadNameLen)
{
    // Construct buffer with bad nameLen
    std::string buf;
    uint32_t bigLen = htonl(MSVP_MESSAGE_TYPE_NAME_MAX_LEN + 100);
    buf.append(reinterpret_cast<char *>(&bigLen), sizeof(bigLen));
    EXPECT_EQ(nullptr, DecodeMessage(buf));
}
