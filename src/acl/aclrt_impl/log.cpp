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
 * 错误信息整改排查结果（runtime-errmsg-rectification skill）：
 * 
 * 排查时间：2026-05-12
 * 排查文件：src/acl/aclrt_impl/log.cpp
 * 错误码系列：ACL使用EH错误码（EH1001-EH1020）
 * 
 * 整改范围：仅整改错误上报（REPORT_INNER_ERROR、REPORT_INPUT_ERROR），不改业务逻辑和普通日志。
 * 
 * 发现问题：
 * 
 * 1. 【问题】标准函数失败处理不规范（第 108-118 行）
 *    - 第 111 行：sprintf_s 失败时，仅使用 ACLSaveLog 打印错误日志
 *    - 第 117 行：vsnprintf_s 失败时，仅使用 ACLSaveLog 打印错误日志
 *    - 根据 skill 要求：(b) memcpy_s 等安全函数，若入参为用户传入参数，应使用 EH1020 错误码
 *    - 分析：fmt、args 为用户传入参数，vsnprintf_s/sprintf_s 失败应上报用户错误
 *    - 整改建议：使用 REPORT_INPUT_ERROR 上报，错误码 EH1020
 *    - 参考 EH1020 定义："%s failed. Reason: Standard function %s failed. [Errno %s] %s. %s"
 * 
 * 2. 【问题】日志描述不规范（第 111、117 行）
 *    - 当前："aclAppLog call sprintf_s failed" / "aclAppLog call vsnprintf_s failed"
 *    - 问题：
 *      a) 缺少函数名（应为 __func__）
 *      b) 缺少错误码/返回值
 *      c) 缺少具体原因（errno）
 *      d) 未使用 "Failed to call..." 句式
 *    - 整改建议：改为 "Failed to call sprintf_s/vsnprintf_s in aclAppLogImpl. retCode=%#x"
 * 
 * 3. 【观察】防御性编程检查（第 93-95 行）
 *    - 第 93-95 行检查 fmt/func/file 是否为 nullptr，若为 nullptr 直接返回
 *    - 这属于防御性编程，理论上上层已拦截，可不打印日志
 *    - 但建议：至少添加日志记录，便于定位问题
 *    - 注意：这是普通日志，不属于整改范围
 * 
 * 4. 【整改注意事项】
 *    - 需引入 error_manager 相关头文件（如 "error_manager/error_manager.h"）
 *    - 整改不改返回值（当前无返回值，保持 void）
 *    - 整改不改业务逻辑（保持日志输出流程）
 *    - 整改不改日志级别（ACL_ERROR 保持 ERROR 级别）
 * 
 * 5. 【建议】
 *    - 对于 vsnprintf_s/sprintf_s 失败：
 *      方案1：使用 REPORT_INPUT_ERROR 上报 EH1020 错误，同时打印详细日志
 *      方案2：仅使用 RT_LOG_ERROR 打印详细日志（如为防御性编程场景）
 *    - 推荐：方案1，因为 fmt/args 为用户参数，失败应上报用户错误
 * 
 * 整改示例（仅供参考，不改代码）：
 * 
 * // 第 108-118 行整改示例：
 * if (printRet != -1) {
 *     char_t strLog[acl::MAX_LOG_STRING] = {};
 *     printRet = sprintf_s(strLog, static_cast<size_t>(acl::MAX_LOG_STRING), "%d %s:%s:%u: \"%s\"",
 *         acl::AclLog::GetTid(), func, file, line, str);
 *     if (printRet != -1) {
 *         acl::AclLog::ACLSaveLog(logLevel, strLog);
 *     } else {
 *         // 整改：使用 REPORT_INPUT_ERROR 上报 EH1020
 *         REPORT_INPUT_ERROR("EH1020", 
 *             std::vector<std::string>{"func1", "func2", "ret_code", "reason", "extend_info"},
 *             std::vector<std::string>{__func__, "sprintf_s", std::to_string(printRet).c_str(),
 *                 "sprintf_s failed to format log string", ""});
 *         acl::AclLog::ACLSaveLog(ACL_ERROR, "Failed to call sprintf_s in aclAppLogImpl. retCode=%#x", printRet);
 *     }
 * } else {
 *     // 整改：使用 REPORT_INPUT_ERROR 上报 EH1020
 *     REPORT_INPUT_ERROR("EH1020", 
 *         std::vector<std::string>{"func1", "func2", "ret_code", "reason", "extend_info"},
 *         std::vector<std::string>{__func__, "vsnprintf_s", std::to_string(printRet).c_str(),
 *             "vsnprintf_s failed to format log string", ""});
 *     acl::AclLog::ACLSaveLog(ACL_ERROR, "Failed to call vsnprintf_s in aclAppLogImpl. retCode=%#x", printRet);
 * }
 * 
 * 排查结论：需要整改（标准函数失败应上报结构化错误）
 */
// zxx 该文件不整改

#include <cstdarg>
#include <securec.h>
#include "acl_rt_impl.h"
#include "common/log_inner.h"

void aclAppLogImpl(aclLogLevel logLevel, const char *func, const char *file, uint32_t line, const char *fmt, va_list args)
{
    // [整改] 观察：防御性编程检查，上层已拦截，可不打印日志。建议添加日志便于定位。
    if ((fmt == nullptr) || (func == nullptr) || (file == nullptr)) {
        return;
    }
    // [整改] 观察：日志输出开关检查，正常流程，无需整改
    if (!acl::AclLog::IsLogOutputEnable(logLevel)) {
        return;
    }
    char_t str[acl::MAX_LOG_STRING] = {};
    int32_t printRet = vsnprintf_s(str, static_cast<size_t>(acl::MAX_LOG_STRING),
        static_cast<size_t>(acl::MAX_LOG_STRING - 1U), fmt, args);
    if (printRet != -1) {
        char_t strLog[acl::MAX_LOG_STRING] = {};
        printRet = sprintf_s(strLog, static_cast<size_t>(acl::MAX_LOG_STRING), "%d %s:%s:%u: \"%s\"",
            acl::AclLog::GetTid(), func, file, line, str);
        if (printRet != -1) {
            acl::AclLog::ACLSaveLog(logLevel, strLog);
        } else {
            // [整改] 问题：标准函数失败处理不规范
            // 1. sprintf_s失败应上报EH1020错误码（ACL使用EH系列）
            // 2. 日志格式不规范：缺少函数名、返回值、错误原因
            // 3. 建议：使用REPORT_INPUT_ERROR上报EH1020，日志改为"Failed to call sprintf_s in aclAppLogImpl. retCode=%#x"
            acl::AclLog::ACLSaveLog(ACL_ERROR, "aclAppLog call sprintf_s failed");
        }
    } else {
        // [整改] 问题：标准函数失败处理不规范
        // 1. vsnprintf_s失败应上报EH1020错误码（ACL使用EH系列）
        // 2. 日志格式不规范：缺少函数名、返回值、错误原因
        // 3. 建议：使用REPORT_INPUT_ERROR上报EH1020，日志改为"Failed to call vsnprintf_s in aclAppLogImpl. retCode=%#x"
        acl::AclLog::ACLSaveLog(ACL_ERROR, "aclAppLog call vsnprintf_s failed");
    }
    return;
}

// [ACL-ERRMSG-REVIEW] 问题类型：日志格式不规范
// 问题位置：第108、111行
// 当前格式："aclAppLog call sprintf_s failed" / "aclAppLog call vsnprintf_s failed"
// 建议：改为 "Failed to call sprintf_s/vsnprintf_s in aclAppLogImpl."
// 优先级：低
// 注意：这是ACL层普通日志，不是错误上报，仅整改日志格式
