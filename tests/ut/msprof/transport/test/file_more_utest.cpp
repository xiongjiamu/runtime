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
#include <fstream>
#include <memory>
#include <sys/stat.h>

#define protected public
#define private public
#include "transport/file_slice.h"
#include "transport/file_ageing.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "config/config.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::config;
using namespace analysis::dvvp;

namespace {
const std::string kDir = "/tmp/transport_file_more";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class FILE_MORE_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kDir, true);
        EnsureDir(kDir);
    }
    void TearDown() override
    {
        Utils::RemoveDir(kDir, true);
        GlobalMockObject::verify();
    }
};

TEST_F(FILE_MORE_TEST, FileSlice_SaveDataLastChunk_EmptyChunk)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "x.data";
    req->isLastChunk = true;
    req->chunkSize = 0;
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_SaveDataNotLastChunk_EmptyChunk)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "x.data";
    req->isLastChunk = false;
    req->chunkSize = 0;
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    EXPECT_EQ(PROFILING_FAILED, r);

    // empty fileName
    req->fileName = "";
    req->chunkSize = 0;
    req->isLastChunk = false;
    EXPECT_EQ(PROFILING_FAILED, slice.SaveDataToLocalFiles(req, kDir + "/"));
}

TEST_F(FILE_MORE_TEST, FileSlice_HostHostData)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "host.data";
    req->chunk = "hello";
    req->chunkSize = 5;
    req->isLastChunk = false;
    req->chunkModule = static_cast<int32_t>(PROFILING_IS_FROM_MSPROF_HOST);
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_LastChunk)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "last.data";
    req->chunk = "hello";
    req->chunkSize = 5;
    req->isLastChunk = true;
    req->chunkModule = static_cast<int32_t>(PROFILING_DEFAULT_DATA_MODULE);
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_CaptureOpInfo)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "capture_op_info.data";
    req->chunk = "hello";
    req->chunkSize = 5;
    req->isLastChunk = true;
    req->chunkModule = static_cast<int32_t>(PROFILING_DEFAULT_DATA_MODULE);
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_StarsSocData_SmallSize)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "stars_soc.data";
    req->chunk = "x";
    req->chunkSize = 1;
    req->isLastChunk = false;
    req->chunkModule = static_cast<int32_t>(PROFILING_DEFAULT_DATA_MODULE);
    int32_t r = slice.SaveDataToLocalFiles(req, kDir + "/");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_WriteCtrl_AlreadyExist)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));
    std::string path = kDir + "/ctrl.data";
    WriteText(path, "existing");
    EXPECT_EQ(PROFILING_SUCCESS, slice.WriteCtrlDataToFile(path, "new", 3));
}

TEST_F(FILE_MORE_TEST, FileSlice_WriteCtrl_TooLong)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));
    std::string path = kDir + "/big.data";
    int32_t r = slice.WriteCtrlDataToFile(path, "x", MSVP_SMALL_FILE_MAX_LEN + 1);
    EXPECT_EQ(PROFILING_FAILED, r);
}

TEST_F(FILE_MORE_TEST, FileSlice_FlushByJobID_NoMatch)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));
    slice.sliceNum_["random.key"] = 0;
    int32_t r = slice.FileSliceFlushByJobID("/path/job", "0");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_FlushByJobID_Match)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    std::string keyName = kDir + "/job.0.slice_";
    WriteText(keyName + "0", "data");
    slice.sliceNum_[keyName] = 0;

    int32_t r = slice.FileSliceFlushByJobID(kDir + "/job", "0");
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileSlice_Flush_NoSlice)
{
    FileSlice slice(1, kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(false));
    EXPECT_TRUE(slice.FileSliceFlush());

    EXPECT_EQ(PROFILING_SUCCESS, slice.FileSliceFlushByJobID("/path", "0"));
}

TEST_F(FILE_MORE_TEST, FileAgeing_WithLowStorageLimit)
{
    FileAgeing ageing(kDir, "10MB");  // below DOWN_THD path
    int32_t r = ageing.Init();
    (void)r;
}

TEST_F(FILE_MORE_TEST, FileAgeing_RealRemoval)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // Create real files
    for (int i = 0; i < 3; ++i) {
        std::string name = kDir + "/data.slice_" + std::to_string(i);
        std::string done = name + ".done";
        WriteText(name, "data");
        WriteText(done, "done");
        ageing.AppendAgeingFile(name, done, 10, 10);
    }

    ageing.overThdSize_ = 100;
    ageing.storagedFileSize_ = 1000;
    ageing.RemoveAgeingFile();
}

TEST_F(FILE_MORE_TEST, FileAgeing_PairInsert)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // First add HWTS (without AICORE pair waiting), then AICORE (find HWTS pair)
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + ".x", kDir + "/" + HWTS_DATA + ".x.done", 10, 5);
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + ".y", kDir + "/" + HWTS_DATA + ".y.done", 10, 5);
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + ".x", kDir + "/" + AICORE_DATA + ".x.done", 10, 5);
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + ".y", kDir + "/" + AICORE_DATA + ".y.done", 10, 5);

    // Set unPairCount to trigger the unpair branch
    ageing.unPairCount_[HWTS_DATA] = 1;
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + ".z", kDir + "/" + AICORE_DATA + ".z.done", 10, 5);
}

TEST_F(FILE_MORE_TEST, FileAgeing_AfterMaxSize)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());
    // simulate state where storagedFileSize exceeds threshold
    ageing.storagedFileSize_ = ageing.storageVolumeUpThd_ + 100;
    (void)ageing.IsNeedAgeingFile();
}
