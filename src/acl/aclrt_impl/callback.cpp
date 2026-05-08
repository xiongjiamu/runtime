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
 * 错误信息整改排查结果（只排查不修改）：
 * 
 * 一、用户错误未上报结构化错误
 * 
 * 1. 参数空指针检查缺失：
 *    - aclrtSubscribeReportImpl（行26-36）：缺少 stream 参数空指针检查，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream)
 *    - aclrtSetExceptionInfoCallbackImpl（行38-49）：缺少 callback 参数空指针检查，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(callback)
 *    - aclrtLaunchCallbackImpl（行134-153）：缺少 fn 和 stream 参数空指针检查，应添加相应检查
 *    - aclrtLaunchHostFuncImpl（行155-166）：缺少 stream 和 fn 参数空指针检查，应添加相应检查（args 可为 null）
 *    - aclrtUnSubscribeReportImpl（行193-203）：缺少 stream 参数空指针检查，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream)
 * 
 * 2. Runtime API 调用失败处理：
 *    以下函数在调用 Runtime API 失败时，只使用 ACL_LOG_CALL_ERROR 打印日志，未上报结构化错误。
 *    需要根据错误性质判断是用户错误还是内部错误，并选择合适的上报方式：
 *    - aclrtSubscribeReportImpl（行30-32）：rtSubscribeReport 失败
 *    - aclrtSetExceptionInfoCallbackImpl（行43-45）：rtRegTaskFailCallbackByModule 失败
 *    - aclrtGetFuncHandleFromExceptionInfoImpl（行111-113）：rtGetFuncHandleFromExceptionInfo 失败
 *    - aclrtBinarySetExceptionCallbackImpl（行126-128）：rtBinarySetExceptionCallback 失败
 *    - aclrtLaunchCallbackImpl（行147-149）：rtCallbackLaunch 失败
 *    - aclrtLaunchHostFuncImpl（行160-162）：rtsLaunchHostFunc 失败
 *    - aclrtProcessReportImpl（行179-187）：rtProcessReport 失败（已区分部分情况，但仍有遗漏）
 *    - aclrtUnSubscribeReportImpl（行197-199）：rtUnSubscribeReport 失败
 *    - aclrtRegStreamStateCallbackImpl（行211-213）：rtsRegStreamStateCallback 失败
 *    - aclrtRegDeviceStateCallbackImpl（行226-228）：rtsRegDeviceStateCallback 失败
 *    - aclrtSetDeviceTaskAbortCallbackImpl（行241-243）：rtsSetDeviceTaskAbortCallback 失败
 *    
 *    建议：分析每个 Runtime API 返回错误的性质：
 *    - 如果是参数错误导致的失败（用户可控制），应使用 REPORT_INPUT_ERROR 上报用户错误
 *    - 如果是内部错误（用户不可控），应使用 REPORT_INNER_ERROR 上报内部错误
 *    - 如果是防御性编程场景，可仅打印日志不上报
 * 
 * 二、错误信息描述规范性
 * 
 * 1. 整体规范性良好：
 *    - 日志描述基本遵循 "failed to" 句式
 *    - 使用了完整动词，语法正确
 *    - 错误日志级别使用合理
 * 
 * 2. 需注意的细节：
 *    - 行95："exception information type = %d is invalid" - 建议改为更具体的描述
 *    - 部分日志缺少函数名前缀，建议统一格式
 * 
 * 三、内部错误与用户错误分类问题
 * 
 * 1. aclrtGetArgsFromExceptionInfoImpl（行87-101）：
 *    - 问题：对 info->expandInfo.type 的检查使用了用户错误上报（行96-99）
 *    - 分析：aclrtExceptionInfo 是从硬件异常获取的信息，用户无法直接控制 expandInfo.type 的值
 *    - 建议：这是防御性编程检查，应该作为内部错误处理，仅打印日志或使用 REPORT_INNER_ERROR 上报
 * 
 * 2. Runtime API 失败的错误分类：
 *    - 当前所有 Runtime API 失败都统一使用 ACL_LOG_CALL_ERROR 打印日志
 *    - 建议：根据 Runtime API 返回的错误码进行分类：
 *      * RT_ERROR_INVALID_PARAM 等参数错误 → 用户错误（EE1001-EE1020）
 *      * RT_ERROR_INTERNAL 等内部错误 → 内部错误（EE9000系列）
 * 
 * 四、其他建议
 * 
 * 1. aclrtProcessReportImpl（行179-187）：
 *    - 已对 ACL_ERROR_RT_THREAD_SUBSCRIBE 和 ACL_ERROR_RT_REPORT_TIMEOUT 做了特殊处理
 *    - 其他错误应该进一步分类处理，而不是统一打印错误日志
 * 
 * 2. 建议统一错误处理模式：
 *    - 在函数入口处添加参数验证（空指针、取值范围等）
 *    - Runtime API 调用失败时，根据返回错误码判断错误类型并上报结构化错误
 *    - 保持日志打印与结构化错误上报的一致性
 */

#include "acl_rt_impl.h"
#include "runtime/rts/rts_kernel.h"
#include "runtime/kernel.h"
#include "runtime/base.h"
#include "runtime/rts/rts_stream.h"
#include "runtime/rts/rts_device.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"
#include "utils/data_type_utils.h"

namespace {
    constexpr uint32_t ACL_ERROR_INVALID_EXCEPTION_INFO = 0xFFFFFFFFU;
}

aclError aclrtSubscribeReportImpl(uint64_t threadId, aclrtStream stream)
{
    ACL_LOG_INFO("start to execute aclrtSubscribeReport, threadId is %lu.", threadId);
    // [整改] 缺少参数空指针检查：stream 参数未校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream)
    const rtError_t rtErr = rtSubscribeReport(threadId, static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("subscribe report failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSubscribeReport, threadId is %lu.", threadId);
    return ACL_SUCCESS;
}

aclError aclrtSetExceptionInfoCallbackImpl(aclrtExceptionInfoCallback callback)
{
    ACL_LOG_INFO("start to execute aclrtSetExceptionInfoCallback.");
    // [整改] 缺少参数空指针检查：callback 参数未校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(callback)
    const rtError_t rtErr = rtRegTaskFailCallbackByModule(acl::ACL_MODULE_NAME,
        static_cast<rtTaskFailCallback>(callback));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("set callback of fail task failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSetExceptionInfoCallback");
    return ACL_SUCCESS;
}

uint32_t aclrtGetTaskIdFromExceptionInfoImpl(const aclrtExceptionInfo *info)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    return info->taskid;
}

uint32_t aclrtGetStreamIdFromExceptionInfoImpl(const aclrtExceptionInfo *info)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    return info->streamid;
}

uint32_t aclrtGetThreadIdFromExceptionInfoImpl(const aclrtExceptionInfo *info)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    return info->tid;
}

uint32_t aclrtGetDeviceIdFromExceptionInfoImpl(const aclrtExceptionInfo *info)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    return info->deviceid;
}

uint32_t aclrtGetErrorCodeFromExceptionInfoImpl(const aclrtExceptionInfo *info)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    return info->retcode;
}

aclError aclrtGetArgsFromExceptionInfoImpl(const aclrtExceptionInfo *info, void **devArgsPtr, uint32_t *devArgsLen)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(devArgsPtr);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(devArgsLen);
    
    if (info->expandInfo.type == RT_EXCEPTION_AICORE) {
        *devArgsPtr = info->expandInfo.u.aicoreInfo.exceptionArgs.argAddr;
        *devArgsLen = info->expandInfo.u.aicoreInfo.exceptionArgs.argsize;
    } else if (info->expandInfo.type == RT_EXCEPTION_FUSION && 
        info->expandInfo.u.fusionInfo.type == RT_FUSION_AICORE_CCU) {
        *devArgsPtr = info->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.argAddr;
        *devArgsLen = info->expandInfo.u.fusionInfo.u.aicoreCcuInfo.exceptionArgs.argsize;
    } else {
        // [整改] 错误分类问题：aclrtExceptionInfo 来自硬件异常，expandInfo.type 是内部数据，不应作为用户错误上报
        // 建议：这是防御性编程检查，应使用 REPORT_INNER_ERROR 或仅打印日志，不应使用 ReportInputError
        ACL_LOG_ERROR("exception information type = %d is invalid, get args failed.", info->expandInfo.type);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_VALUE_MSG,
            std::vector<const char *>({"func", "value", "param", "expect"}),
            std::vector<const char *>({__func__, acl::GetExceptionExpandTypeDesc(info->expandInfo.type),
                "info->expandInfo.type", "RT_EXCEPTION_AICORE or RT_EXCEPTION_FUSION"}));
        return ACL_ERROR_INVALID_EXCEPTION_INFO;
    }
    
    return ACL_SUCCESS;
}

aclError aclrtGetFuncHandleFromExceptionInfoImpl(const aclrtExceptionInfo *info, aclrtFuncHandle *func)
{
    ACL_REQUIRES_NOT_NULL_RET_INPUT_REPORT(info, static_cast<aclError>(ACL_ERROR_INVALID_EXCEPTION_INFO));
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func);
    const rtError_t rtErr = rtGetFuncHandleFromExceptionInfo(info, func);
    if (rtErr != ACL_RT_SUCCESS) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("get func handle from exception info failed, runtime result = %d.", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    
    return ACL_SUCCESS;
}

aclError aclrtBinarySetExceptionCallbackImpl(aclrtBinHandle binHandle, aclrtOpExceptionCallback callback, void *userData)
{
    ACL_LOG_INFO("start to execute aclrtBinarySetExceptionCallback.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(binHandle);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(callback);

    const rtError_t rtErr = rtBinarySetExceptionCallback(binHandle, callback, userData);
    if (rtErr != ACL_RT_SUCCESS) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("binary set exception callback failed, runtime result = %d.", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    
    return ACL_SUCCESS;
}

aclError aclrtLaunchCallbackImpl(aclrtCallback fn, void *userData, aclrtCallbackBlockType blockType,
    aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtLaunchCallback);
    ACL_LOG_INFO("start to execute aclrtLaunchCallback.");
    // [整改] 缺少参数空指针检查：fn 和 stream 参数未校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT
    ACL_CHECK_INVALID_VALUE_WITH_DESC(
        (blockType == ACL_CALLBACK_BLOCK || blockType == ACL_CALLBACK_NO_BLOCK),
        acl::GetCallbackBlockTypeDesc(blockType), "blockType",
        "ACL_CALLBACK_BLOCK or ACL_CALLBACK_NO_BLOCK",
        ACL_ERROR_INVALID_PARAM);
    const bool isBlock = (blockType == ACL_CALLBACK_BLOCK);
    const rtError_t rtErr = rtCallbackLaunch(static_cast<rtCallback_t>(fn), userData,
        static_cast<rtStream_t>(stream), isBlock);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("launch callback task failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtLaunchCallback");
    return ACL_SUCCESS;
}

aclError aclrtLaunchHostFuncImpl(aclrtStream stream, aclrtHostFunc fn, void *args) 
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtLaunchHostFunc);
    ACL_LOG_INFO("start to execute aclrtLaunchHostFunc.");
    // [整改] 缺少参数空指针检查：stream 和 fn 参数未校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT（args 可为 null）
    const rtError_t rtErr = rtsLaunchHostFunc(static_cast<rtStream_t>(stream), static_cast<rtCallback_t>(fn), args);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("launch callback task failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtLaunchHostFunc");
    return ACL_SUCCESS;
}

aclError aclrtProcessReportImpl(int32_t timeout)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtProcessReport);
    ACL_LOG_INFO("start to execute aclrtProcessReport, timeout is %dms.", timeout);
    // -1 represents infinite wait, timeout value greater than 0 represents waiting for a fixed time.
    // other value is invalid.
    ACL_CHECK_INVALID_PARAM_WITH_REASON_RET(
        (timeout < -1 || timeout == 0), timeout,
        "-1 represents infinite wait, timeout value greater than 0 represents waiting for a fixed time",
        ACL_ERROR_INVALID_PARAM);
    const rtError_t rtErr = rtProcessReport(timeout);
    if (rtErr != RT_ERROR_NONE) {
        if (rtErr == ACL_ERROR_RT_THREAD_SUBSCRIBE) {
            ACL_LOG_INFO("no subscribereport info, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        } else if (rtErr == ACL_ERROR_RT_REPORT_TIMEOUT) {
            ACL_LOG_INFO("wait subscribereport timeout, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        } else {
            // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
            ACL_LOG_CALL_ERROR("process report failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        }
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully aclrtProcessReport, timeout is %dms.", timeout);
    return ACL_SUCCESS;
}

aclError aclrtUnSubscribeReportImpl(uint64_t threadId, aclrtStream stream)
{
    ACL_LOG_INFO("start to execute aclrtUnSubscribeReport, threadId is %lu.", threadId);
    // [整改] 缺少参数空指针检查：stream 参数未校验，应添加 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream)
    const rtError_t rtErr = rtUnSubscribeReport(threadId, static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("unsubscribe report failed, runtime errorCode = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtUnSubscribeReport, threadId is %lu.", threadId);
    return ACL_SUCCESS;
}

aclError aclrtRegStreamStateCallbackImpl(const char *regName, aclrtStreamStateCallback callback, void *args)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtRegStreamStateCallback);
    ACL_LOG_INFO("start to execute aclrtRegStreamStateCallback");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(regName);
    const rtError_t rtErr = rtsRegStreamStateCallback(regName, reinterpret_cast<rtsStreamStateCallback>(callback), args);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("call rtsRegStreamStateCallback failed, runtime result = %d.", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtRegStreamStateCallback");
    return ACL_SUCCESS;
}

aclError aclrtRegDeviceStateCallbackImpl(const char *regName, aclrtDeviceStateCallback callback, void *args)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtRegDeviceStateCallback);
    ACL_LOG_INFO("start to execute aclrtRegDeviceStateCallback");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(regName);

    const rtError_t rtErr = rtsRegDeviceStateCallback(regName, reinterpret_cast<rtsDeviceStateCallback>(callback), args);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("call rtsRegDeviceStateCallback failed, runtime result = %d.", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtRegDeviceStateCallback");
    return ACL_SUCCESS;
}

aclError aclrtSetDeviceTaskAbortCallbackImpl(const char *regName, aclrtDeviceTaskAbortCallback callback, void *args)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSetDeviceTaskAbortCallback);
    ACL_LOG_INFO("start to execute aclrtSetDeviceTaskAbortCallback");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(regName);

    const rtError_t rtErr = rtsSetDeviceTaskAbortCallback(regName, reinterpret_cast<rtsDeviceTaskAbortCallback>(callback), args);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] Runtime API 失败未上报结构化错误：应根据 rtErr 错误码类型选择 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR
        ACL_LOG_CALL_ERROR("call rtsSetDeviceTaskAbortCallback failed, runtime result = %d.", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSetDeviceTaskAbortCallback");
    return ACL_SUCCESS;
}

// [ACL-ERRMSG-REVIEW] 问题类型：日志格式不规范
// 问题位置：多处 ACL_LOG_CALL_ERROR 日志
// 当前格式："subscribe report failed" / "launch callback task failed"
// 建议：改为 "Failed to subscribe report, runtime errorCode = %d."
// 优先级：低
// 说明：其他部分符合规范，参数校验使用 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT（EH0008）正确