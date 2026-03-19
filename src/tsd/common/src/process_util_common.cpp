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
    constexpr const int32_t HX_PRINT_POS = 2;
    constexpr uint32_t SUB_PROC_HASH_INFO_MAX_LEN = 100U;
    constexpr const uint32_t INIT_HASH_VALUE_LEN = 8;
    constexpr const uint32_t DEFAULT_HASH_KEY_COUNT = 64;
    const uint32_t INIT_HASH_VALUE[INIT_HASH_VALUE_LEN] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    const uint32_t DEFAULT_HASH_KEY_VALUE[DEFAULT_HASH_KEY_COUNT] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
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
    uint32_t state[8];
    // 初始化哈希状态
    for (int i = 0; i < 8; ++i) {
        state[i] = INIT_HASH_VALUE[i];
    }

    // 预处理：补位 + 长度填充
    std::vector<uint8_t> data(inputData.begin(), inputData.end());
    uint64_t bit_length = data.size() * 8;

    // 第一步：添加一个1 bit
    data.push_back(0x80);

    // 第二步：补0，直到长度 ≡ 448 mod 512（即56字节 mod 64字节）
    while ((data.size() % 64) != 56) {
        data.push_back(0x00);
    }

    // 第三步：添加原始长度（64位大端序）
    for (int i = 7; i >= 0; --i) {
        data.push_back((bit_length >> (i * 8)) & 0xFF);
    }

    // 分块处理（每块64字节）
    for (size_t i = 0; i < data.size(); i += 64) {
        ProcessUtilCommon::transform(state, &data[i]);
    }

    // 将哈希状态转换为十六进制字符串
    std::stringstream ss;
    for (int i = 0; i < 8; ++i) {
        ss << std::hex << std::setfill('0') << std::setw(8) << state[i];
    }

    return ss.str();
}

uint32_t ProcessUtilCommon::rotr(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32 - n));
}

// SHA256 压缩函数核心操作
void ProcessUtilCommon::transform(uint32_t *state, const uint8_t *block)
{
    if (state == nullptr || block == nullptr) {
        TSD_ERROR("Input param of function transform in CalSha256Hash is nullptr");
        return;
    }
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h, temp1, temp2;
    // 将512位块转换为64个32位字（前16个直接转换，后48个通过公式生成）
    for (int i = 0; i < 16; ++i) {
        w[i] = (uint32_t)block[i * 4] << 24 |
                (uint32_t)block[i * 4 + 1] << 16 |
                (uint32_t)block[i * 4 + 2] << 8 |
                (uint32_t)block[i * 4 + 3];
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = ProcessUtilCommon::rotr(w[i-15], 7) ^ ProcessUtilCommon::rotr(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = ProcessUtilCommon::rotr(w[i-2], 17) ^ ProcessUtilCommon::rotr(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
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
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = ProcessUtilCommon::rotr(e, 6) ^ ProcessUtilCommon::rotr(e, 11) ^ ProcessUtilCommon::rotr(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + S1 + ch + DEFAULT_HASH_KEY_VALUE[i] + w[i];
        uint32_t S0 = ProcessUtilCommon::rotr(a, 2) ^ ProcessUtilCommon::rotr(a, 13) ^ ProcessUtilCommon::rotr(a, 22);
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