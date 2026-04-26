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
#include "securec.h"
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#define protected public
#define private public
#include "transport/file_transport.h"
#include "errno/error_code.h"
#include "data_struct.h"
#include "aprof_pub.h"
#include "config/config.h"

using namespace analysis::dvvp::transport;
using namespace analysis::dvvp::common::error;

namespace {

// 收集 ParseStr2IdChunk → AddHashData → hashDataGenIdFuncPtr_ 路径上注册到
// HashData 的所有 key（按调用顺序）。每个用例用 g_collected.clear() 隔离。
std::vector<std::string> g_collected;

uint64_t CollectGenHashId(const std::string &hashInfo)
{
    g_collected.push_back(hashInfo);
    return static_cast<uint64_t>(g_collected.size());
}

// 模拟 device 侧 DevprofDrvAicpu::AddStr2IdIntoBuffer：把一段 ASCII 包成
// 一个 MsprofAdditionalInfo（24B 头 + 232B data，data 末尾以 NUL 填充）
MsprofAdditionalInfo MakeStruct(const std::string &payload)
{
    MsprofAdditionalInfo info{};
    info.magicNumber = MSPROF_REPORT_DATA_MAGIC_NUM;
    info.level = 0;
    info.type = 0;
    info.threadId = 0;
    info.timeStamp = 0;
    info.dataLen = static_cast<uint32_t>(payload.size());
    (void)memset_s(info.data, MSPROF_ADDTIONAL_INFO_DATA_LENGTH, 0, MSPROF_ADDTIONAL_INFO_DATA_LENGTH);
    if (!payload.empty()) {
        size_t cpyLen = std::min<size_t>(payload.size() + 1, MSPROF_ADDTIONAL_INFO_DATA_LENGTH);
        (void)memcpy_s(info.data, MSPROF_ADDTIONAL_INFO_DATA_LENGTH, payload.c_str(), cpyLen);
    }
    return info;
}

// 模拟 host 侧 ReceiveData::DumpAdprofData：把 N 个 struct 紧密拼成 raw 二进制流
std::string ConcatStructs(const std::vector<MsprofAdditionalInfo> &arr)
{
    std::string out;
    out.reserve(arr.size() * sizeof(MsprofAdditionalInfo));
    for (const auto &info : arr) {
        out.append(reinterpret_cast<const char *>(&info), sizeof(MsprofAdditionalInfo));
    }
    return out;
}

void AssertNoBinaryGarbage(const std::string &s, const char *hint)
{
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        ASSERT_NE(c, 0x00) << hint << ": NUL leaked at offset " << i;
        if (i + 1 < s.size()) {
            unsigned char n = static_cast<unsigned char>(s[i + 1]);
            ASSERT_FALSE(c == 0x5A && n == 0x5A)
                << hint << ": MsprofAdditionalInfo magic 0x5A5A leaked at offset " << i;
        }
    }
}

}  // namespace

class TRANSPORT_PARSE_STR2ID_CHUNK_TEST : public testing::Test {
protected:
    virtual void SetUp()
    {
        g_collected.clear();
        transport_.reset(new FILETransport("/tmp", "1G"));
        transport_->RegisterHashDataGenIdFuncPtr(&CollectGenHashId);
    }
    virtual void TearDown()
    {
        transport_.reset();
        g_collected.clear();
    }

    std::shared_ptr<analysis::dvvp::ProfileFileChunk> MakeChunk(const std::string &raw)
    {
        auto chunk = std::make_shared<analysis::dvvp::ProfileFileChunk>();
        chunk->fileName = "aicpu.data";
        chunk->chunk = raw;
        chunk->chunkSize = raw.size();
        chunk->offset = -1;
        chunk->isLastChunk = false;
        return chunk;
    }

    std::shared_ptr<FILETransport> transport_;
};

// 场景 A：hash 数据 + mark ≤ 232 字节，单 struct。修复前后均通过，作为基线。
TEST_F(TRANSPORT_PARSE_STR2ID_CHUNK_TEST, SingleStructNoCorruption)
{
    const std::vector<std::string> keys = {"op_a", "op_b", "op_c"};
    std::string ascii = "###drv_hashdata###op_a,op_b,op_c";
    auto raw = ConcatStructs({MakeStruct(ascii)});
    auto chunk = MakeChunk(raw);

    int32_t ret = transport_->ParseStr2IdChunk(chunk);
    EXPECT_EQ(ret, PROFILING_SUCCESS);
    EXPECT_TRUE(transport_->parseStr2IdStart_);

    ASSERT_EQ(g_collected.size(), keys.size());
    for (size_t i = 0; i < keys.size(); ++i) {
        EXPECT_EQ(g_collected[i], keys[i]);
        AssertNoBinaryGarbage(g_collected[i], "single struct item");
    }
}

// 场景 B（本 bug 触发场景）：跨多个 struct，每个 struct 末尾都有 NUL 填充，
// 跨 struct 边界处会嵌入下一个 struct 的 24B 二进制头。修复前必失败。
TEST_F(TRANSPORT_PARSE_STR2ID_CHUNK_TEST, MultiStructStripsHeaderAndPadding)
{
    // 构造一组 hash key，让总长（含 mark 18B 与逗号分隔）远超 232B，必跨 struct
    std::vector<std::string> keys;
    for (int i = 0; i < 30; ++i) {
        keys.push_back("op_kernel_name_" + std::to_string(i));
    }

    // 模拟 device 侧 ReportStr2IdInfoToHost 的累积切片逻辑：
    // 把 mark + key1,key2,... 按 ',' 累积到 ≤ 232B 切一个 sendStr 装 struct
    const std::string mark = "###drv_hashdata###";
    const std::string delim = ",";
    std::vector<MsprofAdditionalInfo> structs;
    std::string sendStr;
    sendStr.append(mark);
    auto flush = [&]() {
        if (!sendStr.empty()) {
            structs.push_back(MakeStruct(sendStr));
            sendStr.clear();
        }
    };
    for (size_t i = 0; i < keys.size(); ++i) {
        const std::string &k = keys[i];
        size_t addLen = (sendStr.empty() ? k.size() : k.size() + 1);
        if (sendStr.size() + addLen > MSPROF_ADDTIONAL_INFO_DATA_LENGTH) {
            flush();
        }
        if (!sendStr.empty()) {
            sendStr.append(delim);
        }
        sendStr.append(k);
    }
    flush();
    ASSERT_GT(structs.size(), 1U) << "test expects multi-struct chunk";

    auto raw = ConcatStructs(structs);
    auto chunk = MakeChunk(raw);

    int32_t ret = transport_->ParseStr2IdChunk(chunk);
    EXPECT_EQ(ret, PROFILING_SUCCESS);
    EXPECT_TRUE(transport_->parseStr2IdStart_);

    ASSERT_EQ(g_collected.size(), keys.size());
    for (size_t i = 0; i < keys.size(); ++i) {
        EXPECT_EQ(g_collected[i], keys[i]) << "mismatch at index " << i;
        AssertNoBinaryGarbage(g_collected[i], "multi struct item");
    }
}

// 续段：parseStr2IdStart_=true 之后到来的纯 hash chunk 不再含 mark。
// 修复前直接把 raw 二进制流喂 AddHashData 也会乱码；修复后必须按 struct 解码。
TEST_F(TRANSPORT_PARSE_STR2ID_CHUNK_TEST, ContinuationChunkAfterStartedDecodesPayload)
{
    transport_->parseStr2IdStart_ = true;

    const std::vector<std::string> seg1 = {"op_x", "op_y"};
    const std::vector<std::string> seg2 = {"op_z"};
    auto raw = ConcatStructs({MakeStruct("op_x,op_y"), MakeStruct("op_z")});
    auto chunk = MakeChunk(raw);

    int32_t ret = transport_->ParseStr2IdChunk(chunk);
    EXPECT_EQ(ret, PROFILING_SUCCESS);

    // 续段 chunk 之间不会自动补 ',' 分隔，第一个 struct 末尾的 "op_y" 与
    // 第二个 struct 起始的 "op_z" 在解码后是 "op_x,op_yop_z"，按 ',' split
    // 得到 ["op_x", "op_yop_z"]。这里关键断言是不含 NUL/二进制头。
    ASSERT_GE(g_collected.size(), 1U);
    for (const auto &item : g_collected) {
        AssertNoBinaryGarbage(item, "continuation item");
    }
}

// 非 hash chunk（不含 mark）：未启动状态下应 return FAILED 让上层走原路径
TEST_F(TRANSPORT_PARSE_STR2ID_CHUNK_TEST, NonHashChunkReturnsFailedWhenNotStarted)
{
    auto raw = ConcatStructs({MakeStruct("just_aicpu_payload"), MakeStruct("more_payload")});
    auto chunk = MakeChunk(raw);

    int32_t ret = transport_->ParseStr2IdChunk(chunk);
    EXPECT_EQ(ret, PROFILING_FAILED);
    EXPECT_FALSE(transport_->parseStr2IdStart_);
    EXPECT_TRUE(g_collected.empty());
}

// 边界：未启动 + 含 mark 的首个 struct 之前没有 aicpu data 残留（markIdx==0）
TEST_F(TRANSPORT_PARSE_STR2ID_CHUNK_TEST, RemoveStr2IdHeaderMarkDecodesAfter)
{
    std::string str = ConcatStructs({MakeStruct("###drv_hashdata###alpha,beta")});
    std::string after;
    bool matched = removeStr2IdHeaderMark(str, after);

    EXPECT_TRUE(matched);
    // mark 所在 struct 是第 0 个，str 应被截到 0 字节
    EXPECT_EQ(str.size(), 0U);
    EXPECT_EQ(after, std::string("alpha,beta"));
    AssertNoBinaryGarbage(after, "removeStr2IdHeaderMark.after");
}
