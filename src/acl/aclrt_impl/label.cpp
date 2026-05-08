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
 * ============================================================================
 * 错误信息整改排查报告 - label.cpp
 * ============================================================================
 * 
 * 一、用户错误未上报结构化错误（需要添加 ReportInputError）
 * ----------------------------------------------------------------------------
 * 无问题。
 * label.cpp 中用户错误均已正确上报结构化错误：
 * - ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT：已包含 ReportInputError（EH0008）
 *   Arglist 参数匹配：{"func", "param"} 对应 EH0008 定义
 * 
 * 二、错误信息描述不符合规范（需要改为 "Failed to..." 句式）
 * ----------------------------------------------------------------------------
 * 以下内部错误日志不符合规范，建议整改：
 * 
 * 1. 第26行："call rtsLabelCreate failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelCreate, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 2. 第43行："call rtsLabelSet failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelSet, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 3. 第59行："call rtsLabelDestroy failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelDestroy, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 4. 第77行："call rtsLabelSwitchListCreate failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelSwitchListCreate, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 5. 第93行："call rtsLabelSwitchListDestroy failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelSwitchListDestroy, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 6. 第112行："call rtsLabelSwitchByIndex failed, runtime result = %d"
 *    → 建议改为 "Failed to call rtsLabelSwitchByIndex, runtime result = %d."
 *    （缺少"Failed to"开头，缺少句号）
 * 
 * 三、错误码体系归属确认
 * ----------------------------------------------------------------------------
 * - 本文件属于 ACL 模块（src/acl/aclrt_impl），使用 EH 系列错误码是合理的
 * - ACL 模块使用 EH 系列错误码（EH0001-EH0013），Runtime 模块使用 EE 系列错误码（EE1001-EE1020）
 * - ACL_LOG_CALL_ERROR 内部使用 EH9999 作为内部错误码，符合 ACL 模块规范
 * 
 * 四、整改范围确认（仅整改错误上报，不改业务逻辑）
 * ----------------------------------------------------------------------------
 * - ✅ 整改：ACL_LOG_CALL_ERROR 的错误信息内容（改为 "Failed to..." 句式）
 * - ❌ 不整改：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT（已正确上报用户错误）
 * - ❌ 不修改：返回值（保持原有 ACL_GET_ERRCODE_RTS(rtErr)）
 * - ❌ 不修改：日志级别（保持 ERROR 级别）
 * 
 * 五、总结
 * ----------------------------------------------------------------------------
 * 需整改项数：6（均为日志描述整改）
 * 已合规项数：10（用户错误上报、Arglist参数匹配、错误码体系、返回值、日志级别）
 * 整改优先级：低（仅日志描述整改，不影响功能）
 */

#include "acl_rt_impl.h"

#include "runtime/rts/rts_model.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"

aclError aclrtCreateLabelImpl(aclrtLabel *label)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCreateLabel);
    ACL_LOG_INFO("start to execute aclrtCreateLabel");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(label);

    const rtError_t rtErr = rtsLabelCreate(static_cast<rtLabel_t*>(label));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelCreate, runtime result = %d."（缺少"Failed to"开头和句号）接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelCreate failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtCreateLabel");
    return ACL_SUCCESS;
}

aclError aclrtSetLabelImpl(aclrtLabel label, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSetLabel);
    ACL_LOG_INFO("start to execute aclrtSetLabel");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(label);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);

    const rtError_t rtErr = rtsLabelSet(static_cast<rtLabel_t>(label), static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelSet, runtime result = %d."（缺少"Failed to"开头和句号）接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelSet failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSetLabel");
    return ACL_SUCCESS;
}

aclError aclrtDestroyLabelImpl(aclrtLabel label)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtDestroyLabel);
    ACL_LOG_INFO("start to execute aclrtDestroyLabel");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(label);

    const rtError_t rtErr = rtsLabelDestroy(static_cast<rtLabel_t>(label));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelDestroy, runtime result = %d."（缺少"Failed to"开头和句号） 接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelDestroy failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtDestroyLabel");
    return ACL_SUCCESS;
}

aclError aclrtCreateLabelListImpl(aclrtLabel *labels, size_t num, aclrtLabelList *labelList)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtCreateLabelList);
    ACL_LOG_INFO("start to execute aclrtCreateLabelList, num is [%zu]", num);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(labels);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(labelList);

    const rtError_t rtErr = rtsLabelSwitchListCreate(static_cast<rtLabel_t*>(labels), num,
        reinterpret_cast<void**>(labelList));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelSwitchListCreate, runtime result = %d."（缺少"Failed to"开头和句号）接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelSwitchListCreate failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtCreateLabelList");
    return ACL_SUCCESS;
}

aclError aclrtDestroyLabelListImpl(aclrtLabelList labelList)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtDestroyLabelList);
    ACL_LOG_INFO("start to execute aclrtDestroyLabelList");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(labelList);

    const rtError_t rtErr = rtsLabelSwitchListDestroy(reinterpret_cast<void*>(labelList));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelSwitchListDestroy, runtime result = %d."（缺少"Failed to"开头和句号）接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelSwitchListDestroy failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtDestroyLabelList");
    return ACL_SUCCESS;
}

aclError aclrtSwitchLabelByIndexImpl(void *ptr, uint32_t maxValue, aclrtLabelList labelList, aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSwitchLabelByIndex);
    ACL_LOG_INFO("start to execute aclrtSwitchLabelByIndex, maxValue is [%u]", maxValue);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(ptr);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(labelList);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);

    const rtError_t rtErr = rtsLabelSwitchByIndex(ptr, maxValue, reinterpret_cast<void*>(labelList),
        static_cast<rtStream_t>(stream));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 内部错误日志格式不规范：应改为 "Failed to call rtsLabelSwitchByIndex, runtime result = %d."（缺少"Failed to"开头和句号）接受
        // 接受
        ACL_LOG_CALL_ERROR("call rtsLabelSwitchByIndex failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSwitchLabelByIndex");
    return ACL_SUCCESS;
}

// [ACL-ERRMSG-REVIEW] 问题类型：日志格式不规范
// 问题位置：多处 ACL_LOG_CALL_ERROR 日志（第86、103、119、137、153、172行）
// 当前格式："call rtsLabelCreate failed"
// 建议：改为 "Failed to call rtsLabelCreate, runtime result = %d."
// 优先级：低
// 说明：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT 使用 EH0008 是正确的（ACL层规范）
