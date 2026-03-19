/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "inc/process_util_common.h"
#include <fstream>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace {
    const std::vector<std::string> BLACK_ENV_LIST = {
        "LD_PRELOAD",
        "LD_LIBRARY_PATH",
        "PATH"
    };
    constexpr uint32_t INIT_HASH_VALUE_LEN = 8; // 初始哈希值数组大小
    constexpr uint32_t DEFAULT_HASH_KEY_COUNT = 64; // SHA256常量数组大小
    const uint32_t INIT_HASH_VALUE[INIT_HASH_VALUE_LEN] = { // SHA256初始哈希值（H0-H7）
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    const uint32_t DEFAULT_HASH_KEY_VALUE[DEFAULT_HASH_KEY_COUNT] = { // SHA256常量数组
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
    constexpr uint32_t SHA256_STATE_SIZE = 8;  // SHA256哈希状态数组大小（8个32位字）
    constexpr uint32_t SHA256_BLOCK_SIZE = 64;  // SHA256块大小（512位=64字节）
    constexpr uint32_t SHA256_PADDING_TARGET = 56;  // 补位目标长度（为8字节长度字段留空间）
    constexpr uint32_t MESSAGE_SCHEDULE_SIZE = 64;  // 消息调度数组大小（64个32位字）
    constexpr uint32_t BLOCK_WORDS_COUNT = 16;  // 块中32位字数量（16个）
    constexpr uint32_t WORD_INDEX_OFFSET_16 = 16;  // 消息扩展中w[i-16]偏移
    constexpr uint32_t WORD_INDEX_OFFSET_7 = 7;  // 消息扩展中w[i-7]偏移
    constexpr uint32_t WORD_INDEX_OFFSET_15 = 15;  // σ0函数中w[i-15]偏移
    constexpr uint32_t WORD_INDEX_OFFSET_2 = 2;  // σ1函数中w[i-2]偏移
    constexpr uint32_t BYTE_SHIFT_24 = 24;  // 大端序第4字节移位（3×8）
    constexpr uint32_t BYTE_SHIFT_16 = 16;  // 大端序第3字节移位（2×8）
    constexpr uint32_t BYTE_SHIFT_8 = 8;  // 大端序第2字节移位（1×8）
    constexpr uint32_t BYTE_SHIFT_0 = 0;  // 大端序第1字节移位（0×8）
    constexpr uint32_t SIGMA0_ROT1 = 7;  // σ0函数循环右移位数1
    constexpr uint32_t SIGMA0_ROT2 = 18;  // σ0函数循环右移位数2
    constexpr uint32_t SIGMA0_SHIFT = 3;  // σ0函数右移位数
    constexpr uint32_t SIGMA1_ROT1 = 17;  // σ1函数循环右移位数1
    constexpr uint32_t SIGMA1_ROT2 = 19;  // σ1函数循环右移位数2
    constexpr uint32_t SIGMA1_SHIFT = 10;  // σ1函数右移位数
    constexpr uint32_t ROT_E_1 = 6;  // Σ1(e)函数循环右移位数1
    constexpr uint32_t ROT_E_2 = 11;  // Σ1(e)函数循环右移位数2
    constexpr uint32_t ROT_E_3 = 25;  // Σ1(e)函数循环右移位数3
    constexpr uint32_t ROT_A_1 = 2;  // Σ0(a)函数循环右移位数1
    constexpr uint32_t ROT_A_2 = 13;  // Σ0(a)函数循环右移位数2
    constexpr uint32_t ROT_A_3 = 22;  // Σ0(a)函数循环右移位数3
    constexpr uint32_t UINT64_BYTES = 8;  // 64位整数占用字节数
    constexpr uint32_t UINT32_BITS = 32;  // 32位整数的位数
    constexpr uint32_t UINT8_BITS = 8;  // 8位整数的位数
    constexpr uint32_t UINT32_HEX_WIDTH = 8;  // 32位值的十六进制字符宽度
    constexpr uint32_t BITS_PER_BYTE = 8;  // 每个字节的位数
    constexpr uint32_t BYTES_PER_WORD = 4;  // 每个32位字的字节数
}

namespace {

}
namespace tsd {
TSD_StatusT ProcessUtilCommon::ReadCurMemCtrolType(const std::string &path, std::string &memCtrolType)
{
    std::ifstream fs;
    fs.open(path);
    if (!fs.is_open()) {
        return static_cast<uint32_t>(TSD_INTERNAL_ERROR);
    }
    (void)getline(fs, memCtrolType);
    if (memCtrolType.empty()) {
        fs.close();
        return static_cast<uint32_t>(TSD_INTERNAL_ERROR);
    }
    fs.close();
    return TSD_OK;
}

TSD_StatusT ProcessUtilCommon::SetThreadAffinity(const pthread_t &threadId, const std::vector<uint32_t> &cpuIds)
{
    // 可能包含获取不到ctrlcpu的情况
    if (cpuIds.size() == 0U) {
        return TSD_OK;
    }
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    for (const uint32_t cpuId: cpuIds) {
        CPU_SET(cpuId, &cpuset);
        TSD_RUN_INFO("prepare bind threadId=%lu to cpuId=%u", threadId, cpuId);
    }
    TSD_RUN_INFO("begin call pthread_setaffinity_np threadId=%lu", threadId);
    // 设置线程亲和性
    int32_t ret = pthread_setaffinity_np(threadId, sizeof(cpu_set_t), &cpuset);
    if (ret != 0) {
        TSD_ERROR("BindCpu threadId=%lu set affinity failed, ret=%d", threadId, ret);
        return static_cast<uint32_t>(TSD_INTERNAL_ERROR);
    }
    // 检查线程实际亲和性
    ret = pthread_getaffinity_np(threadId, sizeof(cpu_set_t), &cpuset);
    if (ret != 0) {
        TSD_ERROR("BindCpu threadId=%lu get affinity failed, ret=%d", threadId, ret);
        return static_cast<uint32_t>(TSD_INTERNAL_ERROR);
    }
    for (int32_t cpuId = 0; cpuId < CPU_SETSIZE; cpuId++) {
        if (CPU_ISSET(cpuId, &cpuset) != 0) {
            TSD_INFO("BindCpu threadId=%lu to cpuId=%d success", threadId, static_cast<int32_t>(cpuId));
        }
    }
    return TSD_OK;
}

TSD_StatusT ProcessUtilCommon::SaveThreadAffinity(pthread_t &threadId, cpu_set_t * const cpusetSaved)
{
    // 保存当前线程亲和性,失败时，仅记录日志，不退出
    const int32_t ret = pthread_getaffinity_np(threadId, sizeof(cpu_set_t), cpusetSaved);
    if (ret != 0) {
        TSD_ERROR("BindCpu threadId=%lu get affinity failed, ret=%d", threadId, ret);
        return static_cast<uint32_t>(TSD_BIND_CPUCORE_FAILED);
    }
    return TSD_OK;
}

TSD_StatusT ProcessUtilCommon::RestoreThreadAffinity(pthread_t &threadId, const cpu_set_t * const cpusetSaved)
{
    const int32_t ret = pthread_setaffinity_np(threadId, sizeof(cpu_set_t), cpusetSaved);
    if (ret != 0) {
        TSD_ERROR("BindCpu threadId=%lu set affinity failed, ret=%d", threadId, ret);
        return static_cast<uint32_t>(TSD_BIND_CPUCORE_FAILED);
    }
    return TSD_OK;
}

TSD_StatusT ProcessUtilCommon::GetCurHomePath(std::string &curHomePath)
{
    std::string pathEnv;
    GetScheduleEnv("HOME", pathEnv);
    if (pathEnv.empty()) {
        TSD_ERROR("Env HOME is invalid");
        return TSD_INTERNAL_ERROR;
    }
    if (!CheckValidatePath(pathEnv)) {
        TSD_ERROR("Env HOME[%s] is not correct", pathEnv.c_str());
        return TSD_INTERNAL_ERROR;
    }
    if (!CheckRealPath(pathEnv)) {
        TSD_ERROR("Env HOME[%s] is not realpath", pathEnv.c_str());
        return TSD_INTERNAL_ERROR;
    }
    curHomePath = pathEnv;
    TSD_RUN_INFO("home path:%s", curHomePath.c_str());
    return TSD_OK;
}

bool ProcessUtilCommon::IsInBlackEnvList(const std::string &curEnv)
{
    for (const auto &iter : BLACK_ENV_LIST) {
        if (curEnv == iter) {
            return true;
        }
    }
    return false;
}

std::string ProcessUtilCommon::CalFileSha256HashValue(const std::string &filePath)
{
    std::ifstream curFile(filePath, std::ios::binary);
    if (!curFile) {
        TSD_RUN_WARN("open file:%s not success, reason:%s", filePath.c_str(), SafeStrerror().c_str());
        return "";
    }

    std::stringstream fileBuffer;
    fileBuffer << curFile.rdbuf();
    std::string fileBinaryValue = fileBuffer.str();
    std::string resultStr = ProcessUtilCommon::CalSha256Hash(fileBinaryValue);
    curFile.close();
    return resultStr;
}


// SHA256 implementation based on FIPS 180-4
// Reference: https://csrc.nist.gov/publications/detail/fips/180/4/final
std::string ProcessUtilCommon::CalSha256Hash(const std::string &inputData)
{
    uint32_t state[SHA256_STATE_SIZE] = {0};
    // 初始化哈希状态
    for (uint32_t i = 0; i < SHA256_STATE_SIZE; ++i) {
        state[i] = INIT_HASH_VALUE[i];
    }

    // 预处理：补位 + 长度填充
    std::vector<uint8_t> data(inputData.begin(), inputData.end());
    uint64_t bit_length = data.size() * UINT8_BITS;

    // 第一步：添加一个1 bit
    data.push_back(0x80);

    // 第二步：补0，直到长度 ≡ 448 mod 512（即56字节 mod 64字节）
    while ((data.size() % SHA256_BLOCK_SIZE) != SHA256_PADDING_TARGET) {
        data.push_back(0x00);
    }

    // 第三步：添加原始长度（64位大端序）
    for (int32_t i = UINT64_BYTES - 1; i >= 0; --i) {
        data.push_back((bit_length >> (i * BITS_PER_BYTE)) & 0xFF);
    }

    // 分块处理（每块64字节）
    for (size_t i = 0; i < data.size(); i += SHA256_BLOCK_SIZE) {
        ProcessUtilCommon::transform(state, &data[i]);
    }

    // 将哈希状态转换为十六进制字符串
    std::stringstream ss;
    for (uint32_t i = 0; i < SHA256_STATE_SIZE; ++i) {
        ss << std::hex << std::setfill('0') << std::setw(UINT32_HEX_WIDTH) << state[i];
    }

    return ss.str();
}

uint32_t ProcessUtilCommon::rotr(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (UINT32_BITS - n));
}

void ProcessUtilCommon::PrepareMessageSchedule(uint32_t *w, const uint8_t *block)
{
    if (w == nullptr || block == nullptr) {
        TSD_ERROR("Input param of function [PrepareMessageSchedule] in CalSha256Hash is nullptr");
        return;
    }
    // 将512位块转换为64个32位字（前16个直接转换，后48个通过公式生成）
    for (uint32_t i = 0; i < BLOCK_WORDS_COUNT; ++i) {
        w[i] = (uint32_t)block[i * BYTES_PER_WORD] << BYTE_SHIFT_24 |
                (uint32_t)block[i * BYTES_PER_WORD + 1] << BYTE_SHIFT_16 |
                (uint32_t)block[i * BYTES_PER_WORD + 2] << BYTE_SHIFT_8 |
                (uint32_t)block[i * BYTES_PER_WORD + 3] << BYTE_SHIFT_0;
    }
    for (uint32_t i = BLOCK_WORDS_COUNT; i < MESSAGE_SCHEDULE_SIZE; ++i) {
        uint32_t s0 = tsd::ProcessUtilCommon::rotr(w[i-WORD_INDEX_OFFSET_15], SIGMA0_ROT1) ^ 
                      tsd::ProcessUtilCommon::rotr(w[i-WORD_INDEX_OFFSET_15], SIGMA0_ROT2) ^ 
                      (w[i-WORD_INDEX_OFFSET_15] >> SIGMA0_SHIFT);
        uint32_t s1 = tsd::ProcessUtilCommon::rotr(w[i-WORD_INDEX_OFFSET_2], SIGMA1_ROT1) ^ 
                      tsd::ProcessUtilCommon::rotr(w[i-WORD_INDEX_OFFSET_2], SIGMA1_ROT2) ^ 
                      (w[i-WORD_INDEX_OFFSET_2] >> SIGMA1_SHIFT);
        w[i] = w[i-WORD_INDEX_OFFSET_16] + s0 + w[i-WORD_INDEX_OFFSET_7] + s1;
    }
}

// SHA256 压缩函数核心操作
void ProcessUtilCommon::transform(uint32_t *state, const uint8_t *block)
{
    if (state == nullptr || block == nullptr) {
        TSD_ERROR("Input param of function [transform] in CalSha256Hash is nullptr");
        return;
    }
    uint32_t w[MESSAGE_SCHEDULE_SIZE] = {0};
    uint32_t a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0, h = 0;
    PrepareMessageSchedule(w, block);
    // 初始化工作变量
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];
    // 64轮压缩
    for (uint32_t i = 0; i < MESSAGE_SCHEDULE_SIZE; ++i) {
        uint32_t S1 = ProcessUtilCommon::rotr(e, ROT_E_1) ^
                      ProcessUtilCommon::rotr(e, ROT_E_2) ^
                      ProcessUtilCommon::rotr(e, ROT_E_3);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + S1 + ch + DEFAULT_HASH_KEY_VALUE[i] + w[i];
        uint32_t S0 = ProcessUtilCommon::rotr(a, ROT_A_1) ^
                      ProcessUtilCommon::rotr(a, ROT_A_2) ^
                      ProcessUtilCommon::rotr(a, ROT_A_3);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    // 更新状态
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}
}  // namespace tsd