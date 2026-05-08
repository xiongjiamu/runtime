/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * 错误信息整改排查结果：
 * 
 * 排查时间：2025-05-11
 * 排查范围：按照 runtime-errmsg-rectification skill 要求进行错误信息整改排查
 * 
 * 排查结论：【无需整改】
 * 
 * 详细说明：
 * 1. 错误上报机制检查：
 *    - 文件中未使用 REPORT_INPUT_ERROR 宏（用户错误上报）
 *    - 文件中未使用 REPORT_INNER_ERROR 宏（内部错误上报）
 *    - 文件中未使用任何 Runtime 错误码（EE 系列）
 * 
 * 2. 日志打印检查：
 *    - 文件中未使用 RT_LOG_ERROR、RT_LOG_DEBUG、RT_LOG_INFO、RT_LOG_WARNING 等日志宏
 * 
 * 3. 文件性质分析：
 *    - 该文件是 FP16（半精度浮点数）与 Float32 之间转换的纯算法实现
 *    - 提供的函数 Fp16ToFloat 和 FloatToFp16 是内部工具函数，非对外 API
 *    - 函数返回转换结果，不返回错误码
 *    - 输入参数为值类型（uint16_t、float32_t），无空指针风险
 *    - 边界情况（指数溢出、下溢等）已在算法中自然处理
 * 
 * 4. 整改范围确认：
 *    - 根据 runtime-errmsg-rectification skill，仅整改错误上报相关代码
 *    - 该文件不涉及错误上报、参数校验、资源分配失败等需要错误处理的场景
 *    - 不需要添加错误处理或日志打印
 * 
 * 排查人：Runtime 错误信息整改工具
 */

#include "fp16_impl.h"

namespace acl {
/**
 * @ingroup fp16_t global filed
 * @brief   round mode of last valid digital
 */

union TypeUnion {
    float32_t fVal;
    uint32_t uVal;
};

static void ExtractFP16(const uint16_t val, uint16_t *const s, int16_t *const e, uint16_t *const m)
{
    // [整改] 无需整改：内部静态函数，纯算法实现，不涉及错误上报和 EH 错误码
    // 1.Extract
    *s = FP16_EXTRAC_SIGN(val);
    *e = static_cast<int16_t>(FP16_EXTRAC_EXP(val));
    *m = FP16_EXTRAC_MAN(val);

    // Denormal
    if ((*e) == 0) {
        *e = 1;
    }
}

/**
 * @ingroup fp16_t static method
 * @param [in] man       truncated mantissa
 * @param [in] shiftOut left shift bits based on ten bits
 * @brief   judge whether to add one to the result while converting fp16_t to other datatype
 * @return  Return true if add one, otherwise false
 */
static bool IsRoundOne(const uint64_t man, const uint16_t truncLen)
{
    // [整改] 无需整改：内部静态函数，纯算法实现，不涉及错误上报和 EH 错误码
    uint64_t mask0 = 0x4UL;
    uint64_t mask1 = 0x2UL;
    uint64_t mask2;
    const uint64_t shiftOut = static_cast<uint64_t>(truncLen - 2U); // shift 2 byte
    mask0 = mask0 << shiftOut;
    mask1 = mask1 << shiftOut;
    mask2 = mask1 - 1U;

    const bool lastBit = ((man & mask0) > 0UL);
    const bool truncHigh = ((man & mask1) > 0UL);
    const bool truncLeft = ((man & mask2) > 0UL);
    return (truncHigh && (truncLeft || lastBit));
}

/**
 * @ingroup fp16_t public method
 * @param [in] exp       exponent of fp16_t value
 * @param [in] man       exponent of fp16_t value
 * @brief   normalize fp16_t value
 * @return
 */
static void Fp16Normalize(uint16_t &expVal, uint16_t &man)
{
    // [整改] 无需整改：内部静态函数，纯算法实现，不涉及错误上报和 EH 错误码
    if (expVal >= FP16_MAX_EXP) {
        expVal = FP16_MAX_EXP - 1U;
        man = FP16_MAX_MAN;
        return;
    }
    if ((expVal == 0U) && (man == FP16_MAN_HIDE_BIT)) {
        expVal++;
        man = 0U;
        return;
    }
}

float32_t Fp16ToFloat(const uint16_t val)
{
    // [整改] 无需整改：内部工具函数，纯算法实现，参数为值类型无空指针风险，边界情况已在算法中自然处理
    uint16_t hfSign;
    uint16_t hfMan;
    int16_t hfExp;
    ExtractFP16(val, &hfSign, &hfExp, &hfMan);

    while ((hfMan != 0U) && ((hfMan & FP16_MAN_HIDE_BIT) == 0U)) {
        hfMan <<= 1U;
        hfExp--;
    }

    uint32_t eRet;
    uint32_t mRet;
    if (hfMan == 0U) {
        eRet = 0U;
        mRet = 0U;
    } else {
        eRet = static_cast<uint32_t>(hfExp + static_cast<int16_t>(FP32_EXP_BIAS - FP16_EXP_BIAS));
        mRet = static_cast<uint32_t>(hfMan & FP16_MAN_MASK);
        mRet = mRet << (FP32_MAN_LEN - FP16_MAN_LEN);
    }

    const uint32_t sRet = hfSign;
    TypeUnion u;
    u.uVal = FP32_CONSTRUCTOR(sRet, eRet, mRet);
    const auto ret = u.fVal;
    return ret;
}

uint16_t FloatToFp16(const float32_t val)
{
    // [整改] 无需整改：内部工具函数，纯算法实现，参数为值类型无空指针风险，指数溢出/下溢等边界情况已在算法中处理
    TypeUnion u;
    u.fVal = val;
    const uint32_t ui32V = u.uVal;  // 1:8:23bit sign:exp:man
    const auto sRet = static_cast<uint16_t>((ui32V & FP32_SIGN_MASK) >> FP32_SIGN_INDEX);  // 4Byte->2Byte
    const uint32_t eF = (ui32V & FP32_EXP_MASK) >> FP32_MAN_LEN; // 8 bit exponent
    uint32_t mF = (ui32V & FP32_MAN_MASK); // 23 bit mantissa dont't need to care about denormal

    uint16_t mRet;
    uint16_t eRet;
    // Exponent overflow/NaN converts to signed inf/NaN
    if (eF > 0x8FU) {  // 0x8Fu:142=127+15
        eRet = FP16_MAX_EXP - 1U;
        mRet = FP16_MAX_MAN;
    } else if (eF <= 0x70U) {  // 0x70u:112=127-15 Exponent underflow converts to denormalized half or signed zero
        eRet = 0U;
        if (eF >= 0x67U) {  // 0x67:103=127-24 Denormal
            mF = (mF | FP32_MAN_HIDE_BIT);
            const uint16_t shiftOut = FP32_MAN_LEN;
            const uint64_t mTmp = (static_cast<uint64_t>(mF)) << (eF - 0x67U);

            const bool needRound = IsRoundOne(mTmp, shiftOut);
            mRet = static_cast<uint16_t>(mTmp >> shiftOut);
            if (needRound) {
                mRet++;
            }
        } else if ((eF == 0x66U) && (mF > 0U)) {  // 0x66:102 Denormal 0<f_v<min(Denormal)
            mRet = 1U;
        } else {
            mRet = 0U;
        }
    } else {  // Regular case with no overflow or underflow
        const uint32_t mLenDelta = FP32_MAN_LEN - FP16_MAN_LEN;
        eRet = static_cast<uint16_t>(eF - 0x70U);
        const bool needRound = IsRoundOne(static_cast<uint64_t>(mF), static_cast<uint16_t>(mLenDelta));
        mRet = static_cast<uint16_t>(mF >> mLenDelta);
        if (needRound) {
            mRet++;
        }
        if ((mRet & FP16_MAN_HIDE_BIT) != 0U) {
            eRet++;
        }
    }

    Fp16Normalize(eRet, mRet);
    const uint16_t ret = static_cast<uint16_t>(FP16_CONSTRUCTOR(sRet, eRet, mRet));
    return ret;
}
} // namespace acl
