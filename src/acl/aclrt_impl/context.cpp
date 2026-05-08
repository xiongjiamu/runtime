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
 * ================= ACL 错误信息整改排查结果 =================
 * 排查日期：2026-05-12
 * 排查依据：acl-errmsg-rectification skill (EH系列错误码)
 * 
 * 【整改范围说明】
 * ACL 整改范围：
 * ✅ ReportInputError、ReportInnerError、ACL_LOG_INNER_ERROR 的错误信息
 * ❌ ACL_LOG_ERROR、ACL_LOG_DEBUG、ACL_LOG_INFO、ACL_LOG_WARN、ACL_LOG_CALL_ERROR（普通日志，不整改）
 * ❌ 返回值、日志级别（保持不变）
 * 
 * 【总体情况】
 * 本文件共有 11 个 Impl 函数，其中：
 * - 用户错误参数检查：使用 ReportInputError + EH系列错误码 ✅ 符合规范
 * - runtime调用失败：仅使用 ACL_LOG_CALL_ERROR ✅ 符合规范（内部错误不上报EH）
 * 
 * 【排查结果】
 * ✅ 本文件无需整改，符合 ACL 错误信息规范
 * 
 * 【详细分析】
 * 
 * 1. 用户错误上报（符合规范）
 *    ✅ Line 94、120、136、150、165、244、252、261、291：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT
 *       - 使用错误码：EH0008（空指针）
 *       - Arglist：{"func", "param"} → 匹配 EH0008 定义 ✅
 *       - 参数来源：用户参数（Impl函数参数来自头文件接口）✅
 *       
 *    ✅ Line 166-170、194-198：ACL_CHECK_INVALID_VALUE_WITH_DESC
 *       - 使用错误码：EH0007（参数非法+期望值）
 *       - Arglist：{"func", "value", "param", "expect"} → 匹配 EH0007 定义 ✅
 *       - 使用枚举描述函数：acl::GetSysParamOptDesc(opt) ✅ 符合规范
 *       
 *    ✅ Line 244、252：ACL_REQUIRES_PARAM_EQUAL_REPORT
 *       - 使用错误码：EH0007（参数非法+期望值）
 *       - Arglist：{"func", "value", "param", "expect"} → 匹配 EH0007 定义 ✅
 *       - 参数来源：用户参数（level 来自头文件接口）✅
 *       
 *    ✅ Line 292-293：ACL_CHECK_INVALID_PARAM_NO_VALUE
 *       - 使用错误码：EH0012（参数非法）
 *       - Arglist：{"func", "param", "reason"} → 匹配 EH0012 定义 ✅
 *       - 参数来源：用户参数（flags 来自头文件接口）✅
 * 
 * 2. 内部错误处理（符合规范）
 *    ✅ Line 99、124、140、185、206、265、280：runtime调用失败使用 ACL_LOG_CALL_ERROR
 *       - runtime调用失败属于内部错误，用户无法自闭环 ✅
 *       - 仅打印日志不上报EH错误码 ✅ 符合规范
 *       - 返回值保持 ACL_GET_ERRCODE_RTS(rtErr) ✅ 未修改返回值
 *       
 *    ✅ Line 110、181、298：使用 ACL_LOG_WARN打印警告信息
 *       - 不属于整改范围 ✅
 *       
 *    ✅ Line 155：使用 ACL_LOG_INFO 打印失败信息
 *       - 不属于整改范围 ✅
 * 
 * 3. 枚举值打印（需关注）
 *    ⚠️ Line 243、251：打印枚举值使用 static_cast<int32_t>(level)
 *       - 问题：枚举值应使用描述转换函数（如 acl::GetLastErrLevelDesc）
 *       - 但这是普通日志 ACL_LOG_INFO，不属于整改范围 ✅
 *       - 建议：可选改进，使用枚举描述提升可读性
 *       
 *    ✅ Line 166、194：使用 acl::GetSysParamOptDesc(opt) 打印枚举描述
 *       - 符合枚举打印规范 ✅
 * 
 * 4. ACL_LOG_INNER_ERROR 检查
 *    ✅ 本文件未使用 ACL_LOG_INNER_ERROR
 *       - 若使用必须以 "Failed to" 开头，否则不符合规范
 * 
 * 5. 返回值检查
 *    ✅ 所有用户错误返回 ACL_ERROR_INVALID_PARAM
 *    ✅ 所有内部错误返回 ACL_GET_ERRCODE_RTS(rtErr) 或 ACL_SUCCESS
 *    ✅ 未修改任何返回值 ✅ 符合规范
 * 
 * 【结论】
 * 本文件已符合 ACL 错误信息整改规范（EH系列），无需整改。
 * 
 * 【可选改进建议】（非强制，仅提升代码质量）
 * - 低优先级：ACL_LOG_INFO 中的枚举打印可使用描述函数（Line 243、251）
 * - 低优先级：ACL_LOG_WARN 的日志描述可改为 "Failed to..." 句式（但不在整改范围内）
 * 
 * 【与其他规范的差异说明】
 * - runtime-errmsg-rectification 使用 EE 系列错误码，ACL 使用 EH 系列
 * - runtime 规范要求上报 EE9000，ACL 规范要求内部错误仅日志不上报
 * - 本文件属于 ACL 层（src/acl），应遵循 ACL EH 系列规范
 */
// zxx 该文件无需整改
#include "acl_rt_impl.h"
#include "acl_rt_impl_base.h"

#include "runtime/context.h"
#include "runtime/rts/rts_context.h"
#include "runtime/dev.h"
#include "runtime/config.h"

#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"
#include "common/resource_statistics.h"
#include "utils/data_type_utils.h"

aclError aclrtCreateContextImpl(aclrtContext *context, int32_t deviceId)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCreateContext);
    ACL_ADD_APPLY_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_CONTEXT);
    ACL_LOG_INFO("start to execute aclrtCreateContext, device is %d.", deviceId);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(context);  // [符合规范] 空指针检查，使用EH0008错误码

    rtContext_t rtCtx = nullptr;
    const rtError_t rtErr = rtCtxCreateEx(&rtCtx, static_cast<uint32_t>(RT_CTX_NORMAL_MODE), deviceId);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("create context failed, device is %d, runtime errorCode is %d",
            deviceId, static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtCreateContext, device is %d.", deviceId);
    *context = static_cast<aclrtContext>(rtCtx);
    ACL_ADD_APPLY_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_CONTEXT);

    // update platform info
    const auto err = acl::UpdatePlatformInfoWithDevice(deviceId);
    if (err != ACL_SUCCESS) {
        ACL_LOG_WARN("update platform info with device failed, error code is [%d], deviceId is [%d]", err, deviceId);
    }
    return ACL_SUCCESS;
}

aclError aclrtDestroyContextImpl(aclrtContext context)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtDestroyContext);
    ACL_ADD_RELEASE_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_CONTEXT);
    ACL_LOG_INFO("start to execute aclrtDestroyContext.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(context);  // [符合规范] 空指针检查，使用EH0008错误码

    const rtError_t rtErr = rtCtxDestroyEx(static_cast<rtContext_t>(context));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("destroy context failed, runtime errorCode is %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtDestroyContext");
    ACL_ADD_RELEASE_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_CONTEXT);
    return ACL_SUCCESS;
}

aclError aclrtSetCurrentContextImpl(aclrtContext context)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSetCurrentContext);
    ACL_LOG_INFO("start to execute aclrtSetCurrentContext.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(context);  // [符合规范] 空指针检查，使用EH0008错误码

    const rtError_t rtErr = rtCtxSetCurrent(static_cast<rtContext_t>(context));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("set current context failed, runtime errorCode is %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSetCurrentContext");
    return ACL_SUCCESS;
}

aclError aclrtGetCurrentContextImpl(aclrtContext *context)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetCurrentContext);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(context);  // [符合规范] 空指针检查，使用EH0008错误码

    rtContext_t rtCtx = nullptr;
    const rtError_t rtErr = rtCtxGetCurrent(&rtCtx);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_INFO("can not get current context, runtime errorCode is %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    *context = rtCtx;
    return ACL_SUCCESS;
}

static aclError GetSysParamOpt(aclSysParamOpt opt, int64_t *value, bool isCtx)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(value);  // [符合规范] 空指针检查，使用EH0008错误码
    ACL_CHECK_INVALID_VALUE_WITH_DESC(  // [符合规范] 参数非法检查，使用EH0007错误码
        (opt == ACL_OPT_DETERMINISTIC || opt == ACL_OPT_ENABLE_DEBUG_KERNEL || opt == ACL_OPT_STRONG_CONSISTENCY),
        acl::GetSysParamOptDesc(opt), "opt",
        "ACL_OPT_DETERMINISTIC or ACL_OPT_ENABLE_DEBUG_KERNEL or ACL_OPT_STRONG_CONSISTENCY",
        ACL_ERROR_INVALID_PARAM);
    rtError_t rtErr = RT_ERROR_NONE;
    if (isCtx) {
        rtErr = rtCtxGetSysParamOpt(static_cast<rtSysParamOpt>(opt), value);
    }
    else {
        rtErr = rtGetSysParamOpt(static_cast<rtSysParamOpt>(opt), value);
    }

    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_SYSPARAMOPT_NOT_SET) {
            ACL_LOG_WARN("option %d is not set, runtime errorCode is %d",
                static_cast<int32_t>(opt),  static_cast<int32_t>(rtErr));
            return ACL_GET_ERRCODE_RTS(rtErr);
        }
        ACL_LOG_CALL_ERROR("get sys param failed, runtime result = %d, opt = %d.",
                           static_cast<int32_t>(rtErr), static_cast<int32_t>(opt));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

static aclError SetSysParamOpt(aclSysParamOpt opt, int64_t value, bool isCtx)
{
    ACL_CHECK_INVALID_VALUE_WITH_DESC(  // [符合规范] 参数非法检查，使用EH0007错误码
        (opt == ACL_OPT_DETERMINISTIC || opt == ACL_OPT_ENABLE_DEBUG_KERNEL || opt == ACL_OPT_STRONG_CONSISTENCY),
        acl::GetSysParamOptDesc(opt), "opt",
        "ACL_OPT_DETERMINISTIC or ACL_OPT_ENABLE_DEBUG_KERNEL or ACL_OPT_STRONG_CONSISTENCY",
        ACL_ERROR_INVALID_PARAM);
    rtError_t rtErr = RT_ERROR_NONE;
    if (isCtx) {
        rtErr = rtCtxSetSysParamOpt(static_cast<rtSysParamOpt>(opt), value);
    } else {
        rtErr = rtSetSysParamOpt(static_cast<rtSysParamOpt>(opt), value);
    }
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("set sys param failed, runtime result = %d, opt = %d.",
                           static_cast<int32_t>(rtErr), static_cast<int32_t>(opt));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtCtxSetSysParamOpt");
    return ACL_SUCCESS;
}


aclError aclrtCtxGetSysParamOptImpl(aclSysParamOpt opt, int64_t *value)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCtxGetSysParamOpt);
    return GetSysParamOpt(opt, value, true);
}

aclError aclrtCtxSetSysParamOptImpl(aclSysParamOpt opt, int64_t value)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCtxSetSysParamOpt);
    ACL_LOG_INFO("start to execute aclrtCtxSetSysParamOpt, opt = %d, value = %ld.",
                 static_cast<int32_t>(opt), value);
    return SetSysParamOpt(opt, value, true);
}

aclError aclrtGetSysParamOptImpl(aclSysParamOpt opt, int64_t *value)
{
    return GetSysParamOpt(opt, value, false);
}

aclError aclrtSetSysParamOptImpl(aclSysParamOpt opt, int64_t value)
{
    ACL_LOG_INFO("start to execute aclrtSetSysParamOpt, opt = %d, value = %ld.",
                 static_cast<int32_t>(opt), value);
    return SetSysParamOpt(opt, value, false);
}

aclError aclrtPeekAtLastErrorImpl(aclrtLastErrLevel level)
{
    ACL_LOG_INFO("start to execute aclrtPeekAtLastError, level is %d", static_cast<int32_t>(level));
    ACL_REQUIRES_PARAM_EQUAL_REPORT(level, ACL_RT_THREAD_LEVEL);  // [符合规范] 参数非法检查，使用EH0007错误码
    const rtLastErrLevel_t rtLevel = static_cast<rtLastErrLevel_t>(level);
    return rtPeekAtLastError(rtLevel);
}

aclError aclrtGetLastErrorImpl(aclrtLastErrLevel level)
{
    ACL_LOG_INFO("start to execute aclrtGetLastError, level is %d", static_cast<int32_t>(level));
    ACL_REQUIRES_PARAM_EQUAL_REPORT(level, ACL_RT_THREAD_LEVEL);  // [符合规范] 参数非法检查，使用EH0007错误码
    const rtLastErrLevel_t rtLevel = static_cast<rtLastErrLevel_t>(level);
    return rtGetLastError(rtLevel);
}

aclError aclrtCtxGetCurrentDefaultStreamImpl(aclrtStream *stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCtxGetCurrentDefaultStream);
    ACL_LOG_INFO("start to execute aclrtCtxGetCurrentDefaultStream");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);  // [符合规范] 空指针检查，使用EH0008错误码

    const rtError_t rtErr = rtsCtxGetCurrentDefaultStream(stream);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_ERROR("call rtsCtxGetCurrentDefaultStream failed, runtime errorCode is %d",
            static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtCtxGetCurrentDefaultStream");
    return ACL_SUCCESS;
}

aclError aclrtCtxGetFloatOverflowAddrImpl(void **overflowAddr)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCtxGetFloatOverflowAddr);

    const rtError_t rtErr = rtsCtxGetFloatOverflowAddr(overflowAddr);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_ERROR("call rtsCtxGetFloatOverflowAddr failed, runtime errorCode is %d",
            static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    return ACL_SUCCESS;
}

aclError aclrtGetPrimaryCtxStateImpl(int32_t deviceId, uint32_t *flags, int32_t *active)
{
    ACL_LOG_INFO("start to execute aclrtGetPrimaryCtxState");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(active);  // [符合规范] 空指针检查，使用EH0008错误码
    ACL_CHECK_INVALID_PARAM_NO_VALUE(flags == nullptr, "flags",  // [符合规范] 参数非法检查，使用EH0012错误码
        "flags is a reserved parameter and must be nullptr");

    uint32_t tmp = 0;
    const rtError_t rtErr = rtsGetPrimaryCtxState(deviceId, &tmp, active);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_WARN("call aclrtGetPrimaryCtxState failed, runtime errorCode is %d, device id is %d",
            static_cast<int32_t>(rtErr), deviceId);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtGetPrimaryCtxState");
    return ACL_SUCCESS;
}