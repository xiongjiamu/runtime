/*
 * ============================================================================
 * 错误信息整改排查报告
 * ============================================================================
 * 
 * 排查日期：2026-05-11
 * 排查文件：src/acl/aclrt_impl/dfx.cpp
 * 排查依据：Runtime 错误信息整改规范（EE 系列错误码）
 * 
 * ============================================================================
 * 一、文件归属分析
 * ============================================================================
 * 
 * 1. 文件位置：src/acl/aclrt_impl/dfx.cpp
 * 2. 归属层级：ACL 层（非 Runtime 核心层）
 * 3. 函数功能：实现 aclrtProfTraceImpl，调用底层 Runtime API rtsProfTrace
 * 
 * ============================================================================
 * 二、错误处理现状
 * ============================================================================
 * 
 * 【第24行】空指针检查
 * 代码：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(userdata);
 * 当前处理：
 *   - 使用 ACL 层的 EH0008 错误码（空指针检查）
 *   - 错误信息："%s failed because %s cannot be a NULL pointer."
 *   - 参数列表：func, param
 *   - 符合空指针检查的规范要求
 * 
 * 【第26-28行】底层 Runtime API 调用失败处理
 * 代码：
 *   const auto rtErr = rtsProfTrace(userdata, length, stream);
 *   if (rtErr != RT_ERROR_NONE) {
 *       ACL_LOG_CALL_ERROR("call rtsProfTrace failed, runtime result = %d", rtErr);
 *       return ACL_GET_ERRCODE_RTS(rtErr);
 *   }
 * 当前处理：
 *   - 使用 ACL_LOG_CALL_ERROR 打印日志（仅日志，不上报结构化错误）
 *   - 返回转换后的错误码 ACL_GET_ERRCODE_RTS(rtErr)
 *   - 符合"不重复上报结构化错误"的规范
 *   - 符合"外部调用只能使用日志打印"的规范
 * 
 * ============================================================================
 * 三、发现的问题
 * ============================================================================
 * 
 * 【问题1】错误码体系不一致（需确认）
 * ----------------------------------------
 * 位置：第24行
 * 问题：
 *   - 当前使用 ACL 层的 EH0008 错误码
 *   - Runtime 整改规范要求使用 EE 系列错误码（EE1001-EE1020）
 *   - 但本文件属于 ACL 层，不是 Runtime 核心层
 * 
 * 分析：
 *   - ACL 层有自己的错误码体系（EH 系列：EH0001-EH0013）
 *   - Runtime 层使用 EE 系列错误码（EE1001-EE1020, EE9000-EE9999）
 *   - EH0008 与 EE1004 的错误信息格式一致（空指针检查）
 * 
 * 建议：
 *   - [需确认] ACL 层是否需要遵循 Runtime 的错误码规范？
 *   - [如需整改] 将 EH0008 改为 EE1004，使用专用宏：
 *     PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(userdata, RT_ERROR_INVALID_PARAM);
 *   - [如不需整改] 当前实现符合 ACL 层规范，无需修改
 * 
 * ============================================================================
 * 四、符合规范的项
 * ============================================================================
 * 
 * ✅ 用户参数空指针检查使用了结构化错误上报
 * ✅ 错误信息格式规范，能指导用户自闭环（"cannot be a NULL pointer"）
 * ✅ 底层 API 调用失败不重复上报结构化错误
 * ✅ 返回值未修改（ACL_ERROR_INVALID_PARAM, ACL_GET_ERRCODE_RTS）
 * ✅ 日志级别正确（使用 ACL_LOG_ERROR 级别）
 * ✅ 防御性编程合理（底层错误已由底层处理，上层只记录日志）
 * 
 * ============================================================================
 * 五、整改建议
 * ============================================================================
 * 
 * 【建议1】确认 ACL 层错误码规范
 *   - 与架构团队确认 ACL 层是否需要使用 EE 系列错误码
 *   - 如果需要，则第24行需要修改错误码从 EH0008 到 EE1004
 *   - 如果不需要，则当前实现正确，无需修改
 * 
 * 【建议2】（可选）增强日志信息
 *   - 第27行的日志可以增加函数名信息，便于定位：
 *     ACL_LOG_CALL_ERROR("[aclrtProfTraceImpl] call rtsProfTrace failed, runtime result = %d", rtErr);
 * 
 * ============================================================================
 * 六、总结
 * ============================================================================
 * 
 * 本文件错误处理整体符合规范，主要问题在于错误码体系的选择。
 * 需要确认 ACL 层是否应该使用 EE 系列错误码，以决定是否进行整改。
 * 
 * ============================================================================
 */
// zxx 无需整改

/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "acl_rt_impl.h"

#include "runtime/rts/rts_dfx.h"

#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"
#include "common/resource_statistics.h"

aclError aclrtProfTraceImpl(void *userdata, int32_t length, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtProfTrace);
    ACL_LOG_INFO("start to execute AclrtProfTrace, length is [%d]", length);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(userdata); // 符合规范：ACL层使用EH0008错误码进行空指针检查，用户参数检查使用了结构化错误上报
    const auto rtErr = rtsProfTrace(userdata, length, stream);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("call rtsProfTrace failed, runtime result = %d", rtErr); // 符合规范：底层Runtime错误已由底层处理，上层仅记录日志，不重复上报结构化错误
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}
// [ACL-ERRMSG-REVIEW] 无需整改的问题
// 确认：ACL层正确使用EH0008错误码，用户参数空指针检查符合规范
