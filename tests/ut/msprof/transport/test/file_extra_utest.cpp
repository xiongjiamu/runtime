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
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#define protected public
#define private public
#include "transport/file_slice.h"
#include "transport/file_ageing.h"
#include "transport/uploader_mgr.h"
#include "transport/file_manager.h"
#include "transport/file_interface.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "message/message.h"
#include "config/config.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::config;
using namespace analysis::dvvp;

namespace {
const std::string kFTmpDir = "/tmp/transport_file_extra";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class FILE_EXTRA_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kFTmpDir, true);
        EnsureDir(kFTmpDir);
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        Utils::RemoveDir(kFTmpDir, true);
    }
};

TEST_F(FILE_EXTRA_TEST, FileSliceBasic)
{
    FileSlice slice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    EXPECT_EQ(PROFILING_FAILED, FileSlice(1, "/no/such/path", "200MB").Init(true));

    std::string fileName = "test.data";
    std::string key = slice.GetSliceKey(kFTmpDir, fileName);
    EXPECT_FALSE(key.empty());

    EXPECT_EQ(PROFILING_FAILED, slice.SetChunkTime("", 1, 2));
    EXPECT_EQ(PROFILING_SUCCESS, slice.SetChunkTime(key, 100, 200));
    EXPECT_EQ(PROFILING_SUCCESS, slice.SetChunkTime(key, 100, 200));

    FileSlice noSlice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, noSlice.Init(false));
    std::string fn2 = "x.data";
    EXPECT_EQ(PROFILING_SUCCESS, noSlice.SetChunkTime(noSlice.GetSliceKey(kFTmpDir, fn2), 0, 0));
}

TEST_F(FILE_EXTRA_TEST, FileSliceSaveData_BadInputs)
{
    FileSlice slice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    EXPECT_EQ(PROFILING_FAILED, slice.SaveDataToLocalFiles(nullptr, kFTmpDir));

    auto req = std::make_shared<ProfileFileChunk>();
    req->fileName = "";
    req->chunk = "abc";
    req->chunkSize = 3;
    EXPECT_EQ(PROFILING_FAILED, slice.SaveDataToLocalFiles(req, "/no/such/dir"));

    req->fileName = "test.data";
    req->chunk = "data_content";
    req->chunkSize = req->chunk.size();
    req->offset = 0;
    req->isLastChunk = false;
    req->chunkModule = static_cast<int32_t>(PROFILING_DEFAULT_DATA_MODULE);
    (void)slice.SaveDataToLocalFiles(req, kFTmpDir);
}

TEST_F(FILE_EXTRA_TEST, FileSliceWriteToLocal)
{
    FileSlice slice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    std::string fname = "wf.data";
    std::string key = slice.GetSliceKey(kFTmpDir, fname);
    std::string fnRet;
    const char *data = "hello";
    int32_t r = slice.WriteToLocalFiles(key, data, 5, 0, false, fnRet);
    (void)r;

    r = slice.WriteToLocalFiles(key, nullptr, 0, 0, true, fnRet);
    (void)r;

    int32_t r2 = slice.WriteDataToFile(key, data, 5, 0);
    (void)r2;

    r2 = slice.WriteDataToFile("/no/path/abc", data, 5, 0);
    EXPECT_EQ(PROFILING_FAILED, r2);

    int32_t hc = slice.HandleFileCompletion(key, fname, false);
    (void)hc;
}

TEST_F(FILE_EXTRA_TEST, FileSliceFlush)
{
    FileSlice slice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    EXPECT_TRUE(slice.FileSliceFlush());
}

TEST_F(FILE_EXTRA_TEST, FileSliceWriteCtrl)
{
    FileSlice slice(1, kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, slice.Init(true));

    std::string path = kFTmpDir + "/ctrl.data";
    int32_t ret = slice.WriteCtrlDataToFile(path, "abc", 3);
    (void)ret;

    ret = slice.WriteCtrlDataToFile("/no/path/ctrl.data", "abc", 3);
    EXPECT_EQ(PROFILING_FAILED, ret);
}

TEST_F(FILE_EXTRA_TEST, FileAgeing)
{
    FileAgeing ageing(kFTmpDir, "");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    FileAgeing ag2(kFTmpDir, "MB");
    (void)ag2.Init();

    FileAgeing ag3(kFTmpDir, "200MB");
    EXPECT_EQ(PROFILING_SUCCESS, ag3.Init());

    EXPECT_FALSE(ag3.IsNeedAgeingFile());

    ag3.AppendAgeingFile("a.slice_0", "a.slice_0.done", 100, 50);
    ag3.AppendAgeingFile("b.slice_1", "b.slice_1.done", 100, 50);

    EXPECT_GE(ag3.GetStorageLimit(), 0U);

    std::string cut;
    EXPECT_EQ(PROFILING_SUCCESS, ag3.CutSliceNum("file.slice_5", cut));
    EXPECT_EQ(PROFILING_FAILED, ag3.CutSliceNum("filename", cut));

    (void)ag3.IsLastFile("file.slice_0");

    EXPECT_FALSE(ag3.IsNoAgeingFile("regular.data"));

    ag3.RemoveAgeingFile();

    ag3.PrintAgeingFile();
}

TEST_F(FILE_EXTRA_TEST, UploaderMgrBasic)
{
    UploaderMgr *mgr = UploaderMgr::instance();
    EXPECT_EQ(PROFILING_SUCCESS, mgr->Init());

    EXPECT_EQ("", mgr->GetJobId(0, ""));
    EXPECT_EQ("", mgr->GetJobId(0, "task-based"));

    mgr->AddMapByDevIdMode(0, "task-based", "job_1");
    EXPECT_EQ("job_1", mgr->GetJobId(0, "task-based"));

    mgr->AddMapByDevIdMode(0, "task-based", "job_2");
    EXPECT_EQ("job_2", mgr->GetJobId(0, "task-based"));

    mgr->AddMapByDevIdMode(1, "", "job_default");
    EXPECT_EQ("job_default", mgr->GetJobId(1, ""));

    EXPECT_EQ(PROFILING_FAILED, mgr->CreateUploader("id", nullptr));

    SHARED_PTR_ALIA<Uploader> nullUp;
    mgr->GetUploader("nonexistent", nullUp);
    EXPECT_EQ(nullptr, nullUp);

    mgr->DelUploader("nonexistent");
    mgr->DelAllUploader();

    mgr->SetAllUploaderTransportStopped();

    mgr->SetUploadDataIfStart(true);
    EXPECT_TRUE(mgr->IsUploadDataStart("0", "anyfile"));

    mgr->SetUploadDataIfStart(false);
    EXPECT_TRUE(mgr->IsUploadDataStart(std::to_string(DEFAULT_HOST_ID), "anyfile"));
    EXPECT_TRUE(mgr->IsUploadDataStart("0", "data/ts_track.x"));
    EXPECT_TRUE(mgr->IsUploadDataStart("0", "data/aicpu.data.x"));
    EXPECT_FALSE(mgr->IsUploadDataStart("0", "data/foo"));
    EXPECT_TRUE(mgr->IsUploadDataStart("0", "other/file"));
    mgr->SetUploadDataIfStart(true);

    EXPECT_EQ(PROFILING_FAILED, mgr->UploadData("nonexistent_id", nullptr, 0));

    mgr->Uninit();
}

TEST_F(FILE_EXTRA_TEST, UploaderMgrUploadCtrlFileData)
{
    UploaderMgr *mgr = UploaderMgr::instance();

    auto jobCtx = std::make_shared<analysis::dvvp::message::JobContext>();
    jobCtx->job_id = "j1";
    jobCtx->dev_id = "0";

    FileDataParams params{"f.data", true, PROFILING_DEFAULT_DATA_MODULE};
    EXPECT_EQ(PROFILING_FAILED, mgr->UploadCtrlFileData("id", "", params, jobCtx));
    EXPECT_EQ(PROFILING_FAILED, mgr->UploadCtrlFileData("id", "data", params, nullptr));
    EXPECT_EQ(PROFILING_FAILED, mgr->UploadCtrlFileData("noid", "data", params, jobCtx));

    mgr->Uninit();
}

TEST_F(FILE_EXTRA_TEST, FileChunkConstruct)
{
    ProfileFileChunk chunk;
    chunk.fileName = "f.data";
    chunk.chunkModule = 0;
    chunk.chunkSize = 10;
    chunk.offset = 0;
    chunk.isLastChunk = false;
    chunk.id = "0.123";
    EXPECT_EQ("f.data", chunk.fileName);
}

TEST_F(FILE_EXTRA_TEST, FileDataParamsConstruct)
{
    FileDataParams p1{"f1", true, PROFILING_DEFAULT_DATA_MODULE};
    EXPECT_EQ("f1", p1.fileName);
    EXPECT_TRUE(p1.isLastChunk);
    EXPECT_EQ(PROFILING_DEFAULT_DATA_MODULE, p1.mode);
}
