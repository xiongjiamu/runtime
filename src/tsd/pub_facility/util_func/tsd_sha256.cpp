/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "tsd_sha256.h"
#include <securec.h>
#include "common/type_def.h"
#include "log.h"

#if defined(__aarch64__)
#include <arm_neon.h>
#include <sys/auxv.h>
#include <asm/hwcap.h>
#define TSD_SHA256_PLATFORM_ARM 1
#define TSD_SHA256_PLATFORM_X86 0
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#include <cpuid.h>
#define TSD_SHA256_PLATFORM_ARM 0
#define TSD_SHA256_PLATFORM_X86 1
#else
#define TSD_SHA256_PLATFORM_ARM 0
#define TSD_SHA256_PLATFORM_X86 0
#endif

namespace tsd {
namespace sha256 {

namespace {

constexpr uint32_t INITIAL_HASH[8] = {
    0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
    0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U
};

constexpr uint32_t K[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

// ============================================================
// Software fallback (all platforms)
// ============================================================

inline uint32_t RotateRight(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32U - n));
}

inline uint32_t BigSigma0(uint32_t x) { return RotateRight(x, 2) ^ RotateRight(x, 13) ^ RotateRight(x, 22); }
inline uint32_t BigSigma1(uint32_t x) { return RotateRight(x, 6) ^ RotateRight(x, 11) ^ RotateRight(x, 25); }
inline uint32_t SmallSigma0(uint32_t x) { return RotateRight(x, 7) ^ RotateRight(x, 18) ^ (x >> 3); }
inline uint32_t SmallSigma1(uint32_t x) { return RotateRight(x, 17) ^ RotateRight(x, 19) ^ (x >> 10); }
inline uint32_t Choose(uint32_t e, uint32_t f, uint32_t g) { return (e & f) ^ (~e & g); }
inline uint32_t Majority(uint32_t a, uint32_t b, uint32_t c) { return (a & b) ^ (a & c) ^ (b & c); }

inline uint32_t LoadBigEndian32(const uint8_t *p)
{
    return (static_cast<uint32_t>(p[0]) << 24U) |
           (static_cast<uint32_t>(p[1]) << 16U) |
           (static_cast<uint32_t>(p[2]) << 8U)  |
           static_cast<uint32_t>(p[3]);
}

void CompressBlockSoft(uint32_t state[8], const uint8_t *block)
{
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = LoadBigEndian32(block + i * 4);
    }
    for (int i = 16; i < 64; ++i) {
        w[i] = SmallSigma1(w[i - 2]) + w[i - 7] + SmallSigma0(w[i - 15]) + w[i - 16];
    }

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

    for (int i = 0; i < 64; ++i) {
        uint32_t t1 = h + BigSigma1(e) + Choose(e, f, g) + K[i] + w[i];
        uint32_t t2 = BigSigma0(a) + Majority(a, b, c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

// ============================================================
// ARM SHA2 Crypto Extensions (runtime detection via getauxval)
// ============================================================
#if TSD_SHA256_PLATFORM_ARM

static bool DetectArmCE()
{
    const unsigned long hwcap = getauxval(AT_HWCAP);
    return (hwcap & HWCAP_SHA2) != 0;
}

static const bool g_hasArmCE = DetectArmCE();

void CompressBlockArmCE(uint32_t state[8], const uint8_t *block)
{
    uint32x4_t abcd = vld1q_u32(&state[0]);
    uint32x4_t efgh = vld1q_u32(&state[4]);
    const uint32x4_t abcd_orig = abcd;
    const uint32x4_t efgh_orig = efgh;

    uint32x4_t msg0 = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(block)));
    uint32x4_t msg1 = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(block + 16)));
    uint32x4_t msg2 = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(block + 32)));
    uint32x4_t msg3 = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(block + 48)));

    uint32x4_t wk, abcd_prev;

#define SHA256_ROUND4_SCHED(i, m0, m1, m2, m3) \
    wk = vaddq_u32(m0, vld1q_u32(&K[(i)]));    \
    abcd_prev = abcd;                            \
    abcd = vsha256hq_u32(abcd, efgh, wk);        \
    efgh = vsha256h2q_u32(efgh, abcd_prev, wk);  \
    m0 = vsha256su1q_u32(vsha256su0q_u32(m0, m1), m2, m3)

#define SHA256_ROUND4_FINAL(i, m0) \
    wk = vaddq_u32(m0, vld1q_u32(&K[(i)]));  \
    abcd_prev = abcd;                          \
    abcd = vsha256hq_u32(abcd, efgh, wk);      \
    efgh = vsha256h2q_u32(efgh, abcd_prev, wk)

    SHA256_ROUND4_SCHED(0,  msg0, msg1, msg2, msg3);
    SHA256_ROUND4_SCHED(4,  msg1, msg2, msg3, msg0);
    SHA256_ROUND4_SCHED(8,  msg2, msg3, msg0, msg1);
    SHA256_ROUND4_SCHED(12, msg3, msg0, msg1, msg2);
    SHA256_ROUND4_SCHED(16, msg0, msg1, msg2, msg3);
    SHA256_ROUND4_SCHED(20, msg1, msg2, msg3, msg0);
    SHA256_ROUND4_SCHED(24, msg2, msg3, msg0, msg1);
    SHA256_ROUND4_SCHED(28, msg3, msg0, msg1, msg2);
    SHA256_ROUND4_SCHED(32, msg0, msg1, msg2, msg3);
    SHA256_ROUND4_SCHED(36, msg1, msg2, msg3, msg0);
    SHA256_ROUND4_SCHED(40, msg2, msg3, msg0, msg1);
    SHA256_ROUND4_SCHED(44, msg3, msg0, msg1, msg2);
    SHA256_ROUND4_FINAL(48, msg0);
    SHA256_ROUND4_FINAL(52, msg1);
    SHA256_ROUND4_FINAL(56, msg2);
    SHA256_ROUND4_FINAL(60, msg3);

#undef SHA256_ROUND4_SCHED
#undef SHA256_ROUND4_FINAL

    vst1q_u32(&state[0], vaddq_u32(abcd, abcd_orig));
    vst1q_u32(&state[4], vaddq_u32(efgh, efgh_orig));
}

#endif  // TSD_SHA256_PLATFORM_ARM

// ============================================================
// x86 SHA-NI (Intel SHA Extensions)
// Runtime detection via CPUID; falls back to CompressBlockSoft.
// Uses function-level target attribute so no global -msha needed.
// ============================================================
#if TSD_SHA256_PLATFORM_X86

static bool DetectX86ShaNi()
{
    unsigned int eax = 0;
    unsigned int ebx = 0;
    unsigned int ecx = 0;
    unsigned int edx = 0;
    if (__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx)) {
        return (ebx >> 29) & 1U;
    }
    return false;
}

static const bool g_hasShaNi = DetectX86ShaNi();

__attribute__((target("sha,sse4.1,ssse3")))
void CompressBlockShaNi(uint32_t state[8], const uint8_t *block)
{
    const __m128i MASK = _mm_set_epi64x(
        static_cast<long long>(0x0c0d0e0f08090a0bULL),
        static_cast<long long>(0x0405060700010203ULL));

    __m128i TMP = _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&state[0]));
    __m128i STATE1 = _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&state[4]));

    TMP = _mm_shuffle_epi32(TMP, 0xB1);
    STATE1 = _mm_shuffle_epi32(STATE1, 0x1B);
    __m128i STATE0 = _mm_alignr_epi8(TMP, STATE1, 8);
    STATE1 = _mm_blend_epi16(STATE1, TMP, 0xF0);

    const __m128i ABEF_SAVE = STATE0;
    const __m128i CDGH_SAVE = STATE1;

    __m128i MSG, MSG0, MSG1, MSG2, MSG3;

    MSG0 = _mm_shuffle_epi8(_mm_loadu_si128(PtrToPtr<const uint8_t, const __m128i>(block)), MASK);
    MSG1 = _mm_shuffle_epi8(_mm_loadu_si128(PtrToPtr<const uint8_t, const __m128i>(block + 16)), MASK);
    MSG2 = _mm_shuffle_epi8(_mm_loadu_si128(PtrToPtr<const uint8_t, const __m128i>(block + 32)), MASK);
    MSG3 = _mm_shuffle_epi8(_mm_loadu_si128(PtrToPtr<const uint8_t, const __m128i>(block + 48)), MASK);

    // Rounds 0-3
    MSG = _mm_add_epi32(MSG0, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[0])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);

    // Rounds 4-7
    MSG = _mm_add_epi32(MSG1, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[4])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG0 = _mm_sha256msg1_epu32(MSG0, MSG1);

    // Rounds 8-11
    MSG = _mm_add_epi32(MSG2, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[8])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG1 = _mm_sha256msg1_epu32(MSG1, MSG2);

    // Rounds 12-15
    MSG = _mm_add_epi32(MSG3, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[12])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG3, MSG2, 4);
    MSG0 = _mm_add_epi32(MSG0, TMP);
    MSG0 = _mm_sha256msg2_epu32(MSG0, MSG3);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG2 = _mm_sha256msg1_epu32(MSG2, MSG3);

    // Rounds 16-19
    MSG = _mm_add_epi32(MSG0, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[16])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG0, MSG3, 4);
    MSG1 = _mm_add_epi32(MSG1, TMP);
    MSG1 = _mm_sha256msg2_epu32(MSG1, MSG0);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG3 = _mm_sha256msg1_epu32(MSG3, MSG0);

    // Rounds 20-23
    MSG = _mm_add_epi32(MSG1, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[20])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG1, MSG0, 4);
    MSG2 = _mm_add_epi32(MSG2, TMP);
    MSG2 = _mm_sha256msg2_epu32(MSG2, MSG1);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG0 = _mm_sha256msg1_epu32(MSG0, MSG1);

    // Rounds 24-27
    MSG = _mm_add_epi32(MSG2, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[24])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG2, MSG1, 4);
    MSG3 = _mm_add_epi32(MSG3, TMP);
    MSG3 = _mm_sha256msg2_epu32(MSG3, MSG2);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG1 = _mm_sha256msg1_epu32(MSG1, MSG2);

    // Rounds 28-31
    MSG = _mm_add_epi32(MSG3, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[28])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG3, MSG2, 4);
    MSG0 = _mm_add_epi32(MSG0, TMP);
    MSG0 = _mm_sha256msg2_epu32(MSG0, MSG3);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG2 = _mm_sha256msg1_epu32(MSG2, MSG3);

    // Rounds 32-35
    MSG = _mm_add_epi32(MSG0, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[32])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG0, MSG3, 4);
    MSG1 = _mm_add_epi32(MSG1, TMP);
    MSG1 = _mm_sha256msg2_epu32(MSG1, MSG0);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG3 = _mm_sha256msg1_epu32(MSG3, MSG0);

    // Rounds 36-39
    MSG = _mm_add_epi32(MSG1, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[36])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG1, MSG0, 4);
    MSG2 = _mm_add_epi32(MSG2, TMP);
    MSG2 = _mm_sha256msg2_epu32(MSG2, MSG1);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG0 = _mm_sha256msg1_epu32(MSG0, MSG1);

    // Rounds 40-43
    MSG = _mm_add_epi32(MSG2, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[40])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG2, MSG1, 4);
    MSG3 = _mm_add_epi32(MSG3, TMP);
    MSG3 = _mm_sha256msg2_epu32(MSG3, MSG2);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG1 = _mm_sha256msg1_epu32(MSG1, MSG2);

    // Rounds 44-47
    MSG = _mm_add_epi32(MSG3, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[44])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG3, MSG2, 4);
    MSG0 = _mm_add_epi32(MSG0, TMP);
    MSG0 = _mm_sha256msg2_epu32(MSG0, MSG3);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);
    MSG2 = _mm_sha256msg1_epu32(MSG2, MSG3);

    // Rounds 48-51
    MSG = _mm_add_epi32(MSG0, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[48])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG0, MSG3, 4);
    MSG1 = _mm_add_epi32(MSG1, TMP);
    MSG1 = _mm_sha256msg2_epu32(MSG1, MSG0);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);

    // Rounds 52-55
    MSG = _mm_add_epi32(MSG1, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[52])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG1, MSG0, 4);
    MSG2 = _mm_add_epi32(MSG2, TMP);
    MSG2 = _mm_sha256msg2_epu32(MSG2, MSG1);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);

    // Rounds 56-59
    MSG = _mm_add_epi32(MSG2, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[56])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    TMP = _mm_alignr_epi8(MSG2, MSG1, 4);
    MSG3 = _mm_add_epi32(MSG3, TMP);
    MSG3 = _mm_sha256msg2_epu32(MSG3, MSG2);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);

    // Rounds 60-63
    MSG = _mm_add_epi32(MSG3, _mm_loadu_si128(PtrToPtr<const uint32_t, const __m128i>(&K[60])));
    STATE1 = _mm_sha256rnds2_epu32(STATE1, STATE0, MSG);
    MSG = _mm_shuffle_epi32(MSG, 0x0E);
    STATE0 = _mm_sha256rnds2_epu32(STATE0, STATE1, MSG);

    STATE0 = _mm_add_epi32(STATE0, ABEF_SAVE);
    STATE1 = _mm_add_epi32(STATE1, CDGH_SAVE);

    TMP = _mm_shuffle_epi32(STATE0, 0x1B);
    STATE1 = _mm_shuffle_epi32(STATE1, 0xB1);
    STATE0 = _mm_blend_epi16(TMP, STATE1, 0xF0);
    STATE1 = _mm_alignr_epi8(STATE1, TMP, 8);

    _mm_storeu_si128(PtrToPtr<uint32_t, __m128i>(&state[0]), STATE0);
    _mm_storeu_si128(PtrToPtr<uint32_t, __m128i>(&state[4]), STATE1);
}

#endif  // TSD_SHA256_PLATFORM_X86

// ============================================================
// Dispatch
// ============================================================

inline void StoreBigEndian64(uint8_t *p, uint64_t v)
{
    p[0] = static_cast<uint8_t>(v >> 56U);
    p[1] = static_cast<uint8_t>(v >> 48U);
    p[2] = static_cast<uint8_t>(v >> 40U);
    p[3] = static_cast<uint8_t>(v >> 32U);
    p[4] = static_cast<uint8_t>(v >> 24U);
    p[5] = static_cast<uint8_t>(v >> 16U);
    p[6] = static_cast<uint8_t>(v >> 8U);
    p[7] = static_cast<uint8_t>(v);
}

inline void StoreBigEndian32(uint8_t *p, uint32_t v)
{
    p[0] = static_cast<uint8_t>(v >> 24U);
    p[1] = static_cast<uint8_t>(v >> 16U);
    p[2] = static_cast<uint8_t>(v >> 8U);
    p[3] = static_cast<uint8_t>(v);
}

void LogSha256Backend()
{
    static bool logged = false;
    if (logged) {
        return;
    }
    logged = true;
#if TSD_SHA256_PLATFORM_ARM
    if (g_hasArmCE) {
        TSD_INFO("[TsdSha256] Using ARM SHA2 Crypto Extensions accelerated path.");
    } else {
        TSD_INFO("[TsdSha256] ARM SHA2 CE not available, using software fallback path.");
    }
#elif TSD_SHA256_PLATFORM_X86
    if (g_hasShaNi) {
        TSD_INFO("[TsdSha256] Using x86 SHA-NI accelerated path.");
    } else {
        TSD_INFO("[TsdSha256] x86 SHA-NI not available, using software fallback path.");
    }
#else
    TSD_INFO("[TsdSha256] Unknown platform, using software fallback path.");
#endif
}

inline void CompressBlock(uint32_t state[8], const uint8_t *block)
{
#if TSD_SHA256_PLATFORM_ARM
    if (g_hasArmCE) {
        CompressBlockArmCE(state, block);
    } else {
        CompressBlockSoft(state, block);
    }
#elif TSD_SHA256_PLATFORM_X86
    if (g_hasShaNi) {
        CompressBlockShaNi(state, block);
    } else {
        CompressBlockSoft(state, block);
    }
#else
    CompressBlockSoft(state, block);
#endif
}

}  // anonymous namespace

// ============================================================
// Internal: software-only compress (for testing)
// ============================================================
namespace internal {

void CompressBlockSoftware(uint32_t state[8], const uint8_t *block)
{
    CompressBlockSoft(state, block);
}

}  // namespace internal

void Init(Context &ctx)
{
    for (int i = 0; i < 8; ++i) {
        ctx.state[i] = INITIAL_HASH[i];
    }
    ctx.totalLen = 0;
    ctx.bufLen = 0;
}

void Update(Context &ctx, const uint8_t *data, size_t len)
{
    LogSha256Backend();
    ctx.totalLen += len;

    if (ctx.bufLen > 0) {
        const uint32_t fill = SHA256_BLOCK_SIZE - ctx.bufLen;
        if (len < fill) {
            const errno_t err = memcpy_s(ctx.buffer + ctx.bufLen,
                                         SHA256_BLOCK_SIZE - ctx.bufLen, data, len);
            if (err != EOK) {
                return;
            }
            ctx.bufLen += static_cast<uint32_t>(len);
            return;
        }
        const errno_t err = memcpy_s(ctx.buffer + ctx.bufLen,
                                     SHA256_BLOCK_SIZE - ctx.bufLen, data, fill);
        if (err != EOK) {
            return;
        }
        CompressBlock(ctx.state, ctx.buffer);
        data += fill;
        len -= fill;
        ctx.bufLen = 0;
    }

    while (len >= SHA256_BLOCK_SIZE) {
        CompressBlock(ctx.state, data);
        data += SHA256_BLOCK_SIZE;
        len -= SHA256_BLOCK_SIZE;
    }

    if (len > 0) {
        const errno_t err = memcpy_s(ctx.buffer, SHA256_BLOCK_SIZE, data, len);
        if (err != EOK) {
            return;
        }
        ctx.bufLen = static_cast<uint32_t>(len);
    }
}

void Final(Context &ctx, uint8_t *hash)
{
    const uint64_t totalBits = ctx.totalLen * 8U;

    ctx.buffer[ctx.bufLen++] = 0x80U;

    if (ctx.bufLen > 56U) {
        const errno_t err = memset_s(ctx.buffer + ctx.bufLen,
                                     SHA256_BLOCK_SIZE - ctx.bufLen, 0,
                                     SHA256_BLOCK_SIZE - ctx.bufLen);
        if (err != EOK) {
            return;
        }
        CompressBlock(ctx.state, ctx.buffer);
        ctx.bufLen = 0;
    }

    const errno_t err = memset_s(ctx.buffer + ctx.bufLen,
                                 SHA256_BLOCK_SIZE - ctx.bufLen, 0,
                                 56U - ctx.bufLen);
    if (err != EOK) {
        return;
    }

    StoreBigEndian64(ctx.buffer + 56U, totalBits);
    CompressBlock(ctx.state, ctx.buffer);

    for (int i = 0; i < 8; ++i) {
        StoreBigEndian32(hash + i * 4, ctx.state[i]);
    }
}

void Compute(const uint8_t *data, size_t len, uint8_t *hash)
{
    Context ctx;
    Init(ctx);
    Update(ctx, data, len);
    Final(ctx, hash);
}

std::string ComputeHexString(const uint8_t *data, size_t len)
{
    uint8_t hash[DIGEST_LENGTH];
    Compute(data, len, hash);
    constexpr char hexDigits[] = "0123456789abcdef";
    std::string result;
    result.reserve(DIGEST_LENGTH * 2);
    for (uint32_t i = 0; i < DIGEST_LENGTH; ++i) {
        result.push_back(hexDigits[hash[i] >> 4U]);
        result.push_back(hexDigits[hash[i] & 0x0FU]);
    }
    return result;
}

// ============================================================
// Software-only path (for UT verification)
// ============================================================
void UpdateSoft(Context &ctx, const uint8_t *data, size_t len)
{
    ctx.totalLen += len;

    if (ctx.bufLen > 0) {
        const uint32_t fill = SHA256_BLOCK_SIZE - ctx.bufLen;
        if (len < fill) {
            const errno_t err = memcpy_s(ctx.buffer + ctx.bufLen,
                                         SHA256_BLOCK_SIZE - ctx.bufLen, data, len);
            if (err != EOK) {
                return;
            }
            ctx.bufLen += static_cast<uint32_t>(len);
            return;
        }
        const errno_t err = memcpy_s(ctx.buffer + ctx.bufLen,
                                     SHA256_BLOCK_SIZE - ctx.bufLen, data, fill);
        if (err != EOK) {
            return;
        }
        internal::CompressBlockSoftware(ctx.state, ctx.buffer);
        data += fill;
        len -= fill;
        ctx.bufLen = 0;
    }

    while (len >= SHA256_BLOCK_SIZE) {
        internal::CompressBlockSoftware(ctx.state, data);
        data += SHA256_BLOCK_SIZE;
        len -= SHA256_BLOCK_SIZE;
    }

    if (len > 0) {
        const errno_t err = memcpy_s(ctx.buffer, SHA256_BLOCK_SIZE, data, len);
        if (err != EOK) {
            return;
        }
        ctx.bufLen = static_cast<uint32_t>(len);
    }
}

void FinalSoft(Context &ctx, uint8_t *hash)
{
    const uint64_t totalBits = ctx.totalLen * 8U;

    ctx.buffer[ctx.bufLen++] = 0x80U;

    if (ctx.bufLen > 56U) {
        const errno_t err = memset_s(ctx.buffer + ctx.bufLen,
                                     SHA256_BLOCK_SIZE - ctx.bufLen, 0,
                                     SHA256_BLOCK_SIZE - ctx.bufLen);
        if (err != EOK) {
            return;
        }
        internal::CompressBlockSoftware(ctx.state, ctx.buffer);
        ctx.bufLen = 0;
    }

    const errno_t err = memset_s(ctx.buffer + ctx.bufLen,
                                 SHA256_BLOCK_SIZE - ctx.bufLen, 0,
                                 56U - ctx.bufLen);
    if (err != EOK) {
        return;
    }

    StoreBigEndian64(ctx.buffer + 56U, totalBits);
    internal::CompressBlockSoftware(ctx.state, ctx.buffer);

    for (int i = 0; i < 8; ++i) {
        StoreBigEndian32(hash + i * 4, ctx.state[i]);
    }
}

void ComputeSoft(const uint8_t *data, size_t len, uint8_t *hash)
{
    Context ctx;
    Init(ctx);
    UpdateSoft(ctx, data, len);
    FinalSoft(ctx, hash);
}

std::string ComputeHexStringSoft(const uint8_t *data, size_t len)
{
    uint8_t hash[DIGEST_LENGTH];
    ComputeSoft(data, len, hash);
    constexpr char hexDigits[] = "0123456789abcdef";
    std::string result;
    result.reserve(DIGEST_LENGTH * 2);
    for (uint32_t i = 0; i < DIGEST_LENGTH; ++i) {
        result.push_back(hexDigits[hash[i] >> 4U]);
        result.push_back(hexDigits[hash[i] & 0x0FU]);
    }
    return result;
}

}  // namespace sha256
}  // namespace tsd
