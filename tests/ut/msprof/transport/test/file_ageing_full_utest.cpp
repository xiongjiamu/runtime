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
#include "transport/file_ageing.h"
#include "config_manager.h"
#include "utils/utils.h"
#include "errno/error_code.h"
#include "config/config.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::config;
using namespace Analysis::Dvvp::Common::Config;

namespace {
const std::string kDir = "/tmp/file_ageing_full";

void EnsureDir(const std::string &p) { (void)mkdir(p.c_str(), 0755); }

void WriteText(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}
}  // namespace

class FILE_AGEING_FULL_TEST : public testing::Test {
protected:
    void SetUp() override
    {
        Utils::RemoveDir(kDir, true);
        EnsureDir(kDir);
        MOCKER_CPP(&ConfigManager::GetPlatformType)
            .stubs()
            .will(returnValue(PlatformType::CLOUD_TYPE));
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        Utils::RemoveDir(kDir, true);
    }
};

TEST_F(FILE_AGEING_FULL_TEST, Init_FullPath)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());
    EXPECT_TRUE(ageing.inited_);
    EXPECT_GT(ageing.storageVolumeUpThd_, 0U);
}

TEST_F(FILE_AGEING_FULL_TEST, Init_EmptyLimit_Default)
{
    FileAgeing ageing(kDir, "");
    int32_t r = ageing.Init();
    (void)r;
}

TEST_F(FILE_AGEING_FULL_TEST, IsNeedAgeing_OverThreshold)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    ageing.storagedFileSize_ = ageing.storageVolumeUpThd_ + 1000;
    EXPECT_TRUE(ageing.IsNeedAgeingFile());
}

TEST_F(FILE_AGEING_FULL_TEST, IsNoAgeingFile)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    EXPECT_TRUE(ageing.IsNoAgeingFile("info.json.x"));
    EXPECT_TRUE(ageing.IsNoAgeingFile("hash_dic.y"));
    EXPECT_FALSE(ageing.IsNoAgeingFile("regular.data"));
}

TEST_F(FILE_AGEING_FULL_TEST, AppendAgeingFile_Variants)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // AICORE_DATA file
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + ".slice_0",
                            kDir + "/" + AICORE_DATA + ".slice_0.done", 100, 50);
    EXPECT_FALSE(ageing.ageingFileList_.empty());

    // HWTS_DATA file
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + ".slice_0",
                            kDir + "/" + HWTS_DATA + ".slice_0.done", 100, 50);

    // regular file
    ageing.AppendAgeingFile(kDir + "/x.slice_0", kDir + "/x.slice_0.done", 100, 50);

    // no_aging file
    ageing.AppendAgeingFile(kDir + "/info.json", kDir + "/info.json.done", 100, 50);

    // bad filename
    ageing.AppendAgeingFile(kDir + "/noext", kDir + "/noext.done", 100, 50);

    // empty path
    ageing.AppendAgeingFile("", kDir + "/x", 100, 50);
}

TEST_F(FILE_AGEING_FULL_TEST, IsLastFile)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    EXPECT_TRUE(ageing.IsLastFile("missing"));

    ageing.fileCount_["my.slice"] = 1;
    EXPECT_TRUE(ageing.IsLastFile("my.slice"));

    ageing.fileCount_["my.slice"] = 5;
    EXPECT_FALSE(ageing.IsLastFile("my.slice"));
}

TEST_F(FILE_AGEING_FULL_TEST, RemoveAgeingFile_RealRemove)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    for (int i = 0; i < 4; ++i) {
        std::string name = kDir + "/data.slice_" + std::to_string(i);
        std::string done = name + ".done";
        WriteText(name, "d");
        WriteText(done, "x");
        ageing.AppendAgeingFile(name, done, 1, 1);
    }
    ageing.overThdSize_ = 100;
    ageing.storagedFileSize_ = 10000;
    ageing.RemoveAgeingFile();
}

TEST_F(FILE_AGEING_FULL_TEST, PairInsertList_Triggers)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // First two HWTS, then two AICORE — should trigger pairing
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + "_a", kDir + "/" + HWTS_DATA + "_a.done", 1, 1);
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + "_b", kDir + "/" + HWTS_DATA + "_b.done", 1, 1);
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + "_a", kDir + "/" + AICORE_DATA + "_a.done", 1, 1);
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + "_b", kDir + "/" + AICORE_DATA + "_b.done", 1, 1);

    // Now set unPair count > 0 to trigger that branch
    ageing.unPairCount_[HWTS_DATA] = 1;
    ageing.unPairCount_[AICORE_DATA] = 1;
    ageing.AppendAgeingFile(kDir + "/" + AICORE_DATA + "_c", kDir + "/" + AICORE_DATA + "_c.done", 1, 1);
    ageing.AppendAgeingFile(kDir + "/" + HWTS_DATA + "_c", kDir + "/" + HWTS_DATA + "_c.done", 1, 1);
}

TEST_F(FILE_AGEING_FULL_TEST, RemoveAgeing_WithPair)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    // Add files that will not be last (count > 1)
    for (int i = 0; i < 3; ++i) {
        std::string baseName = kDir + "/" + HWTS_DATA + "_b" + std::to_string(i);
        WriteText(baseName, "d");
        WriteText(baseName + ".done", "x");
        ageing.AppendAgeingFile(baseName, baseName + ".done", 1, 1);
    }
    for (int i = 0; i < 3; ++i) {
        std::string baseName = kDir + "/" + AICORE_DATA + "_b" + std::to_string(i);
        WriteText(baseName, "d");
        WriteText(baseName + ".done", "x");
        ageing.AppendAgeingFile(baseName, baseName + ".done", 1, 1);
    }
    ageing.overThdSize_ = 1;
    ageing.storagedFileSize_ = 1000;
    ageing.RemoveAgeingFile();
}

TEST_F(FILE_AGEING_FULL_TEST, PrintAgeingFile)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());
    ageing.AppendAgeingFile(kDir + "/x.slice_0", kDir + "/x.slice_0.done", 10, 5);
    ageing.PrintAgeingFile();
}

TEST_F(FILE_AGEING_FULL_TEST, CutSliceNum)
{
    FileAgeing ageing(kDir, "300MB");
    EXPECT_EQ(PROFILING_SUCCESS, ageing.Init());

    std::string cut;
    EXPECT_EQ(PROFILING_SUCCESS, ageing.CutSliceNum("file.slice_5", cut));
    EXPECT_EQ(PROFILING_FAILED, ageing.CutSliceNum("badname", cut));
}
