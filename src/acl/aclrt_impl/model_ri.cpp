/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * 错误信息整改问题排查结果：
 * 
 * 一、符合要求的正确做法：
 * 1. 空指针检查（多处）：使用 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT 正确上报用户错误（EE1004）。
 * 2. 参数校验（第329-330行）：使用 ACL_CHECK_INVALID_PARAM_NO_VALUE 正确上报用户错误。
 * 3. 参数校验（第75-80行）：使用 ReportInputError 正确上报用户错误，但日志描述不够清晰。
 * 
 * 二、需要整改的问题：
 * 
 * 【问题1】日志格式不规范（全局问题）
 * - 位置：多处 Runtime 接口调用失败的处理
 * - 当前：ACL_LOG_CALL_ERROR("model update failed, runtime result = %d", ...)
 * - 问题：日志格式不符合规范，缺少函数名，动词不完整（应为 "Failed to ..."）
 * - 正确格式：ACL_LOG_CALL_ERROR("Failed to call rtModelUpdate, runtime result = %d", ...)
 * - 建议：统一使用 "Failed to call [接口名]" 格式，确保动词完整、以句号结尾。
 * 
 * 【问题2】拼写错误（第162行）
 * - 位置：aclmdlRIDebugJsonPrintImpl 函数
 * - 当前：ACL_LOG_WARN("print model debug info unSupported, runtime result = %d", rtErr);
 * - 问题：单词拼写错误 "unSupported"，应为 "unsupported"
 * - 建议：修正拼写为 "unsupported"
 * 
 * 【问题3】参数类型不一致（第162、164行）
 * - 位置：aclmdlRIDebugJsonPrintImpl 函数
 * - 当前：部分日志使用 int32_t 强转，部分直接使用 rtErr
 * - 问题：同一函数内参数类型不一致，影响代码一致性
 * - 建议：统一使用 static_cast<int32_t>(rtErr)
 * 
 * 【问题4】日志与错误码匹配问题（全局问题）
 * - 位置：多处 Runtime 接口调用失败的处理
 * - 当前：使用 ACL_LOG_CALL_ERROR 打印日志，返回 ACL_GET_ERRCODE_RTS(rtErr)
 * - 问题：ACL_LOG_CALL_ERROR 调用 ReportCallError 上报结构化错误，但格式不符合规范，
 *         且错误码（来自 Runtime）可能不符合 ACL 的 EE 系列错误码定义。
 * - 建议：根据 Runtime 返回的错误码类型判断：
 *         a) 用户错误（如 ACL_ERROR_RT_FEATURE_NOT_SUPPORT）：使用 ReportInputError 上报 EE 系列错误码
 *         b) 内部错误：使用 ACL_LOG_INNER_ERROR 上报内部错误，或仅使用 ACL_LOG_ERROR 打印日志不上报
 * 
 * 【问题5】日志描述缺少关键信息（第76行）
 * - 位置：aclmdlRICaptureGetInfoImpl 函数
 * - 当前：ACL_LOG_ERROR("status and modelRI cannot be nullptr at the same time");
 * - 问题：日志描述缺少函数名，不利于问题定位
 * - 建议：改为 ACL_LOG_ERROR("Failed to call %s, status and modelRI cannot be nullptr at the same time", __func__);
 * 
 * 【问题6】缺少参数校验（第408、423、435、447行）
 * - 位置：aclmdlRIAbortImpl、aclmdlRIGetStreamsImpl、aclmdlRIDestroyRegisterCallbackImpl、aclmdlRIDestroyUnregisterCallbackImpl 函数
 * - 当前：函数入口未对 modelRI/stream 等关键参数进行校验
 * - 问题：可能传入 nullptr 导致后续接口调用异常，不符合防御性编程原则
 * - 建议：添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT 参数校验
 * 
 * 【问题7】错误上报不完整（第123-136行）
 * - 位置：aclmdlRIUpdateImpl 函数
 * - 当前：未对 modelRI 参数进行校验，直接调用 rtModelUpdate
 * - 问题：缺少参数校验，可能传入 nullptr 导致异常
 * - 建议：添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI) 校验
 * 
 * 三、整改原则（参考 runtime-errmsg-rectification skill）：
 * 1. 用户错误使用 EE1001-EE1020，通过 ReportInputError 上报
 * 2. 内部错误使用 EE9000-EE9999，通过 ReportInnerError 上报或仅打印日志不上报
 * 3. 日志格式规范：使用完整动词、以句号结尾、包含函数名/接口名
 * 4. 不修改返回值与业务逻辑（保持原有 ACL_ERROR_INVALID_PARAM 等）
 * 5. 不重复上报结构化错误（分析调用链）
 * 6. 第一现场打印错误日志
 */

#include "acl_rt_impl.h"
#include "runtime/rt_model.h"
#include "runtime/stream.h"
#include "runtime/rts/rts_model.h"
#include "runtime/rts/rts_stream.h"
#include "runtime/rt_inner_model.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"

aclError aclmdlRIExecuteAsyncImpl(aclmdlRI modelRI, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIExecuteAsync);
    ACL_LOG_INFO("start to execute aclmdlRIExecuteAsync");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    const rtError_t rtErr = rtModelExecute(static_cast<rtModel_t>(modelRI), static_cast<rtStream_t>(stream), 0U);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("execute rtModel failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelExecute, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIExecuteAsync");
    return ACL_SUCCESS;
}

aclError aclmdlRIDestroyImpl(aclmdlRI modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIDestroy);
    ACL_LOG_INFO("start to execute aclmdlRIDestroy");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    const rtError_t rtErr = rtModelDestroy(static_cast<rtModel_t>(modelRI));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("destroy rtModel failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelDestroy, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIDestroy");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureBeginImpl(aclrtStream stream, aclmdlRICaptureMode mode)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureBegin);
    ACL_LOG_INFO("start to execute aclmdlRICaptureBegin, mode is %d", static_cast<int32_t>(mode));
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    const rtError_t rtErr = rtStreamBeginCapture(static_cast<rtStream_t>(stream),
                                                 static_cast<rtStreamCaptureMode>(mode));
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("begin capture stream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtStreamBeginCapture, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("begin capture stream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtStreamBeginCapture, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRICaptureBegin");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureGetInfoImpl(aclrtStream stream, aclmdlRICaptureStatus *status, aclmdlRI *modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureGetInfo);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    if (status == nullptr && modelRI == nullptr) {
        ACL_LOG_ERROR("status and modelRI cannot be nullptr at the same time"); // [整改] 日志缺少函数名，应为 ACL_LOG_ERROR("Failed to call %s, status and modelRI cannot be nullptr at the same time", __func__)
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_REASON_MSG,
            std::vector<const char *>({"func", "value", "param", "reason"}),
            std::vector<const char *>({__func__, "nullptr/nullptr", "status/modelRI", "both cannot be nullptr at the same time"}));
        return ACL_ERROR_INVALID_PARAM;
    }
    rtStreamCaptureStatus rtStatus = RT_STREAM_CAPTURE_STATUS_NONE;
    rtModel_t rtModel = nullptr;
    const rtError_t rtErr = rtStreamGetCaptureInfo(static_cast<rtStream_t>(stream), &rtStatus, &rtModel);
    if (rtErr != RT_ERROR_NONE) {
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if (status != nullptr) {
        *status = static_cast<aclmdlRICaptureStatus>(static_cast<uint32_t>(rtStatus));
    }

    if (modelRI != nullptr) {
        *modelRI = static_cast<aclmdlRI>(rtModel);
    }

    return ACL_SUCCESS;
}

aclError aclmdlRICaptureEndImpl(aclrtStream stream, aclmdlRI *modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureEnd);
    ACL_LOG_INFO("start to execute aclmdlRICaptureEnd");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    rtModel_t rtModel = nullptr;
    const rtError_t rtErr = rtStreamEndCapture(static_cast<rtStream_t>(stream), &rtModel);
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("end capture stream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtStreamEndCapture, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("end capture stream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtStreamEndCapture, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    *modelRI = static_cast<aclmdlRI>(rtModel);

    ACL_LOG_INFO("successfully execute aclmdlRICaptureEnd");
    return ACL_SUCCESS;
}

aclError aclmdlRIUpdateImpl(aclmdlRI modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIUpdate);
    const rtError_t rtErr = rtModelUpdate(static_cast<rtModel_t>(modelRI)); // [整改] 缺少参数校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI)
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("model update failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelUpdate, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("model update failed, runtime result=%d", rtErr); // [整改] 日志格式不规范，应为 "Failed to call rtModelUpdate, runtime result = %d." 且参数类型应统一使用 static_cast<int32_t>(rtErr)
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclmdlRIUpdate");
    return ACL_SUCCESS;
}

aclError aclmdlRIDebugPrintImpl(aclmdlRI modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIDebugPrint);
    ACL_LOG_INFO("start to execute aclmdlRIDebugPrint");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    const rtError_t rtErr = rtModelDebugDotPrint(static_cast<rtStream_t>(modelRI));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("print model debug info failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelDebugDotPrint, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclmdlRIDebugPrint");
    return ACL_SUCCESS;
}

aclError aclmdlRIDebugJsonPrintImpl(aclmdlRI modelRI, const char *path, uint32_t flags)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIDebugJsonPrint);
    ACL_LOG_INFO("start to execute aclmdlRIDebugJsonPrint");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(path);
    const rtError_t rtErr = rtModelDebugJsonPrint(static_cast<rtStream_t>(modelRI), path, flags);
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("print model debug info unSupported, runtime result = %d", rtErr); // [整改] 拼写错误，应为 "unsupported"；参数类型不一致，应使用 static_cast<int32_t>(rtErr)；日志格式不规范，应为 "Failed to call rtModelDebugJsonPrint, feature not supported."        
        } else {
            ACL_LOG_CALL_ERROR("print model debug info failed, runtime result = %d", rtErr); // [整改] 日志格式不规范，应为 "Failed to call rtModelDebugJsonPrint, runtime result = %d." 且参数类型应使用 static_cast<int32_t>(rtErr)
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclmdlRIDebugJsonPrint");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureThreadExchangeModeImpl(aclmdlRICaptureMode *mode)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureThreadExchangeMode);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(mode);
    ACL_LOG_INFO("start to execute aclmdlRICaptureThreadExchangeMode, input mode is %d", static_cast<int32_t>(*mode));
    rtStreamCaptureMode rtMode = static_cast<rtStreamCaptureMode>(*mode);
    const rtError_t rtErr = rtThreadExchangeCaptureMode(&rtMode);
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("exchange capture mode failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtThreadExchangeCaptureMode, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("exchange capture mode failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtThreadExchangeCaptureMode, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    *mode = static_cast<aclmdlRICaptureMode>(rtMode);

    ACL_LOG_INFO("successfully execute aclmdlRICaptureThreadExchangeMode, output mode is %d",
                 static_cast<int32_t>(*mode));
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureTaskGrpBeginImpl(aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureTaskGrpBegin);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    ACL_LOG_INFO("start to execute aclmdlRICaptureTaskGrpBegin");
    const rtError_t rtErr = rtsStreamBeginTaskGrp(static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("begin capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamBeginTaskGrp, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("begin capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamBeginTaskGrp, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRICaptureTaskGrpBegin");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureTaskGrpEndImpl(aclrtStream stream, aclrtTaskGrp *handle)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureTaskGrpEnd);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(handle);
    ACL_LOG_INFO("start to execute aclmdlRICaptureTaskGrpEnd");
    rtTaskGrp_t rtHandle = nullptr;
    const rtError_t rtErr = rtsStreamEndTaskGrp(static_cast<rtStream_t>(stream), &rtHandle);
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("end capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamEndTaskGrp, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("end capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamEndTaskGrp, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    *handle = static_cast<aclrtTaskGrp>(rtHandle);

    ACL_LOG_INFO("successfully execute aclmdlRICaptureTaskGrpEnd");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureTaskUpdateBeginImpl(aclrtStream stream, aclrtTaskGrp handle)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureTaskUpdateBegin);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(handle);
    ACL_LOG_INFO("start to execute aclmdlRICaptureTaskUpdateBegin");
    const rtError_t rtErr = rtsStreamBeginTaskUpdate(static_cast<rtStream_t>(stream), static_cast<rtTaskGrp_t>(handle));
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("begin update capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamBeginTaskUpdate, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("begin update capture task group failed, runtime result = %d",
                               static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamBeginTaskUpdate, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRICaptureTaskUpdateBegin");
    return ACL_SUCCESS;
}

aclError aclmdlRICaptureTaskUpdateEndImpl(aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRICaptureTaskUpdateEnd);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);
    ACL_LOG_INFO("start to execute aclmdlRICaptureTaskUpdateEnd");
    const rtError_t rtErr = rtsStreamEndTaskUpdate(static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("end update capture task group failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamEndTaskUpdate, feature not supported."
        } else {
            ACL_LOG_CALL_ERROR("end update capture task group failed, runtime result = %d",
                               static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsStreamEndTaskUpdate, runtime result = %d."
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRICaptureTaskUpdateEnd");
    return ACL_SUCCESS;
}

aclError aclmdlRIBuildBeginImpl(aclmdlRI *modelRI, uint32_t flag)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIBuildBegin);
    ACL_LOG_INFO("start to execute aclmdlRIBuildBegin, flag is [%u]", flag);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    const rtError_t rtErr = rtsModelCreate(static_cast<rtModel_t*>(modelRI), flag);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelCreate failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelCreate, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIBuildBegin");
    return ACL_SUCCESS;
}

aclError aclmdlRIBindStreamImpl(aclmdlRI modelRI, aclrtStream stream, uint32_t flag)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIBindStream);
    ACL_LOG_INFO("start to execute aclmdlRIBindStream, flag is [%u].", flag);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    const rtError_t rtErr = rtsModelBindStream(static_cast<rtModel_t>(modelRI), static_cast<rtStream_t>(stream), flag);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelBindStream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelBindStream, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIBindStream");
    return ACL_SUCCESS;
}

aclError aclmdlRIEndTaskImpl(aclmdlRI modelRI, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIEndTask);
    ACL_LOG_INFO("start to execute aclmdlRIEndTask");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    const rtError_t rtErr = rtsEndGraph(static_cast<rtModel_t>(modelRI), static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsEndGraph failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsEndGraph, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIEndTask");
    return ACL_SUCCESS;
}

aclError aclmdlRIBuildEndImpl(aclmdlRI modelRI, void *reserve)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIBuildEnd);
    ACL_LOG_INFO("start to execute aclmdlRIBuildEnd");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    ACL_CHECK_INVALID_PARAM_NO_VALUE(reserve == nullptr, "reserve",
        "reserve is a reserved parameter and must be nullptr");

    const rtError_t rtErr = rtsModelLoadComplete(static_cast<rtModel_t>(modelRI), reserve);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelLoadComplete failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelLoadComplete, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIBuildEnd");
    return ACL_SUCCESS;
}

aclError aclmdlRIUnbindStreamImpl(aclmdlRI modelRI, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIUnbindStream);
    ACL_LOG_INFO("start to execute aclmdlRIUnbindStream");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    const rtError_t rtErr = rtsModelUnbindStream(static_cast<rtModel_t>(modelRI), static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelUnbindStream failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelUnbindStream, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIUnbindStream");
    return ACL_SUCCESS;
}

aclError aclmdlRIExecuteImpl(aclmdlRI modelRI, int32_t timeout)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIExecute);
    ACL_LOG_INFO("start to execute aclmdlRIExecute, timeout is [%d] ms.", timeout);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);

    const rtError_t rtErr = rtsModelExecute(static_cast<rtModel_t>(modelRI), timeout);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelExecute failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelExecute, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIExecute");
    return ACL_SUCCESS;
}

aclError aclmdlRISetNameImpl(aclmdlRI modelRI, const char *name)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRISetName);
    ACL_LOG_INFO("start to execute aclmdlRISetName");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(name);

    const rtError_t rtErr = rtsModelSetName(static_cast<rtModel_t>(modelRI), name);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelSetName failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelSetName, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRISetName");
    return ACL_SUCCESS;
}

aclError aclmdlRIGetNameImpl(aclmdlRI modelRI, uint32_t maxLen, char *name)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIGetName);
    ACL_LOG_INFO("start to execute aclmdlRIGetName, maxLen is [%u]", maxLen);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(name);

    const rtError_t rtErr = rtsModelGetName(static_cast<rtModel_t>(modelRI), maxLen, name);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsModelGetName failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelGetName, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIGetName");
    return ACL_SUCCESS;
}

aclError aclmdlRIAbortImpl(aclmdlRI modelRI)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIAbort);
    ACL_LOG_INFO("start to execute aclmdlRIAbort");
    // [整改] 缺少参数校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI)
    // 不整改 在rts接口中校验
    const rtError_t rtErr = rtsModelAbort(static_cast<rtModel_t>(modelRI));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call aclmdlRIAbort failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtsModelAbort, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclmdlRIAbort");
    return ACL_SUCCESS;
}

aclError aclmdlRIGetStreamsImpl(aclmdlRI modelRI, aclrtStream *streams, uint32_t *numStreams)
{
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIGetStreams);
    // [整改] 缺少参数校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI) 和 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(streams) 以及 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(numStreams)
    // 不整改 在rts接口中校验
    const rtError_t rtErr = rtModelGetStreams(static_cast<rtModel_t>(modelRI),  static_cast<rtStream_t *>(streams), numStreams);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtModelGetStreams failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelGetStreams, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

aclError aclmdlRIDestroyRegisterCallbackImpl(aclmdlRI modelRI, aclrtCallback func, void *userData) {
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIDestroyRegisterCallback);
    // [整改] 缺少参数校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI) 和 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func)
    // 不整改 在rts接口中校验
    const rtError_t rtErr = rtModelDestroyRegisterCallback(static_cast<rtModel_t>(modelRI),
        reinterpret_cast<rtCallback_t>(func), userData);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtModelDestroyRegisterCallback failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelDestroyRegisterCallback, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    return ACL_SUCCESS;
}

aclError aclmdlRIDestroyUnregisterCallbackImpl(aclmdlRI modelRI, aclrtCallback func) {
    ACL_PROFILING_REG(acl::AclProfType::AclmdlRIDestroyUnregisterCallback);
    // [整改] 缺少参数校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(modelRI) 和 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func)
    // 不整改 在rts接口中校验
    const rtError_t rtErr = rtModelDestroyUnregisterCallback(static_cast<rtModel_t>(modelRI),
        reinterpret_cast<rtCallback_t>(func));
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtModelDestroyUnregisterCallback failed, runtime result = %d", static_cast<int32_t>(rtErr)); // [整改] 日志格式不规范，应为 "Failed to call rtModelDestroyUnregisterCallback, runtime result = %d."
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    return ACL_SUCCESS;
}