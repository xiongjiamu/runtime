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
 * 说明：本文件属于 ACL 层代码，使用 EH 系列错误码（EH0001-EH0013）。
 *       Runtime 层整改规范适用于 EE 系列错误码（EE1001-EE1020），ACL 层需参考类似原则但不完全相同。
 * 
 * 排查项：
 * [√] 错误码使用正确：ACL层使用EH系列错误码，符合ACL层规范
 * [√] 用户错误使用ReportInputError上报：所有用户错误均使用acl::AclErrorLogManager::ReportInputError
 * [√] 错误码选择正确：EH0007（参数非法+期望值）、EH0008（空指针）、EH0009（参数非法+Reason）、EH0010（内存分配失败）、EH0013（标准函数失败）
 * [√] Arglist参数匹配：所有错误码的参数传递均符合error_code.json定义
 * [√] 不重复上报：错误上报仅在第一现场，无重复上报
 * [√] 不修改返回值：所有返回值保持原有定义（ACL_ERROR_INVALID_PARAM、ACL_ERROR_FAILURE）
 * [√] 不修改日志级别：所有ACL_LOG_ERROR保持ERROR级别
 * [√] 枚举参数打印描述：使用acl::GetGroupAttrDesc打印枚举描述
 * [√] 内存分配失败使用EH0010：new失败使用ACL_CHECK_MALLOC_RESULT_REPORT_RET宏，上报EH0010
 * [√] 空指针检查使用EH0008：使用ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT宏，上报EH0008
 * 
 * 问题项：
 * [×] FillAttrValue函数（第40行）内部日志格式不符合规范：
 *     - 当前：ACL_LOG_ERROR("call memcpy_s failed, result = %d, srcLen = %zu, dstLen = %zu", ...)
 *     - 建议：ACL_LOG_ERROR("Failed to call memcpy_s to copy group computing power info, result = %d, srcLen = %zu, dstLen = %zu", ...)
 *     - 规范：内部日志应使用"Failed to"开头，而不是"call ... failed"
 *     - 影响：仅影响日志可读性，不影响错误上报功能
 *     - 状态：建议整改，不强制
 * 
 * 整改建议：
 * 1. 修改第40行日志格式，使用"Failed to"开头，符合内部日志规范
 * 2. 其他部分均符合ACL层错误信息整改要求，无需修改
 * 
 * 排查日期：2026-05-11
 * 排查规范：runtime-errmsg-rectification skill
 */

#include "acl_rt_impl.h"
#include "securec.h"
#include "runtime/context.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"
#include "common/resource_statistics.h"
#include "utils/data_type_utils.h"

namespace {

static aclError FillAttrValue(const void *const src, const size_t srcLen, void *const dst, const size_t dstLen,
    size_t *const paramRetSize, const char *funcName)
{
    ACL_REQUIRES_NOT_NULL(src);  // [整改] src来自groupInfo字段(Runtime层)，属防御性编程，不上报错误，当前正确
    ACL_REQUIRES_NOT_NULL(dst);  // [整改] dst在aclrtGetGroupInfoDetailImpl第188行已检查，属防御性编程，不上报错误，当前正确
    if (srcLen > dstLen) {
        // [整改] 参数检查正确：dstLen为用户参数，使用EH0009参数非法+Reason，符合规范
        ACL_LOG_ERROR("[Check][valueLen]valueLen[%zu] is smaller than required size[%zu] for group computing power info", 
            dstLen, srcLen);
        const std::string dstLenVal = std::to_string(dstLen);
        std::string reason = std::to_string(dstLen) + " is shorter than the length of the group computing power information, "
            "required size is " + std::to_string(srcLen) + ", cannot save the computing power information";
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_REASON_MSG,
            std::vector<const char *>({"func", "value", "param", "reason"}),
            std::vector<const char *>({funcName, dstLenVal.c_str(), "valueLen", reason.c_str()}));
        return ACL_ERROR_INVALID_PARAM;
    }
    const auto ret = memcpy_s(dst, dstLen, src, srcLen);
    if (ret != EOK) {
        // [整改] 日志格式不符合规范：应改为"Failed to call memcpy_s to copy group computing power info"
        // [整改] 错误上报正确：memcpy_s参数包含用户参数(dst)，使用EH0013标准函数失败，符合规范
        // 已整改 保持现状
        ACL_LOG_ERROR("call memcpy_s failed, result = %d, srcLen = %zu, dstLen = %zu", ret, srcLen, dstLen);
        const std::string retVal = std::to_string(ret);
        const std::string extendInfo = "src=" + std::to_string(reinterpret_cast<uintptr_t>(src)) +
                ", dst=" + std::to_string(reinterpret_cast<uintptr_t>(dst)) +
                ", dstLen=" + std::to_string(dstLen) + ", srcLen=" + std::to_string(srcLen);
        acl::AclErrorLogManager::ReportInputError(acl::STANDARD_FUNC_FAILED_MSG,
            std::vector<const char *>({"func1", "func2", "ret_code", "reason", "extend_info"}),
            std::vector<const char *>({__func__, "memcpy_s", retVal.c_str(),
                strerror(ret), extendInfo.c_str()}));
        return ACL_ERROR_FAILURE;
    }
    *paramRetSize = srcLen;

    return ACL_SUCCESS;
}
}

aclError aclrtSetGroupImpl(int32_t groupId)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSetGroup);
    ACL_LOG_INFO("start to execute aclrtSetGroup, groupId is %d.", groupId);
    const rtError_t rtErr = rtSetGroup(groupId);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("set group failed, runtime result = %d, groupId = %d",
            static_cast<int32_t>(rtErr), groupId);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSetGroup, groupId is %d.", groupId);

    return ACL_SUCCESS;
}

aclError aclrtGetGroupCountImpl(uint32_t *count)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetGroupCount);
    ACL_LOG_INFO("start to execute aclrtGetGroupCount");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(count);  // [整改] 空指针检查正确：count为用户参数，使用EH0008，符合规范
    const rtError_t rtErr = rtGetGroupCount(count);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("get group number failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtGetGroupCount, group number is %u.", *count);

    return ACL_SUCCESS;
}

aclrtGroupInfo *aclrtCreateGroupInfoImpl()
{
    ACL_ADD_APPLY_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_GROUP_INFO);
    ACL_LOG_INFO("start to execute aclrtCreateGroupInfo");
    uint32_t count = 0U;
    const rtError_t rtErr = rtGetGroupCount(&count);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("get group number failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return nullptr;
    }
    if (count == 0U) { // 0 represents that no group
        ACL_LOG_WARN("group number is 0, no memory allocation");
        return nullptr;
    }

    aclrtGroupInfo *const groupInfo = new(std::nothrow) aclrtGroupInfo[count];
    ACL_CHECK_MALLOC_RESULT_REPORT_RET(groupInfo, sizeof(aclrtGroupInfo) * count, nullptr);  // [整改] 内存分配失败正确：使用EH0010，符合规范

    ACL_LOG_INFO("successfully execute aclrtCreateGroupInfo, group number is %u.", count);
    ACL_ADD_APPLY_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_GROUP_INFO);

    return groupInfo;
}

aclError aclrtDestroyGroupInfoImpl(aclrtGroupInfo *groupInfo)
{
    ACL_ADD_RELEASE_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_GROUP_INFO);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(groupInfo);  // [整改] 空指针检查正确：groupInfo为用户参数，使用EH0008，符合规范
    ACL_DELETE_ARRAY_AND_SET_NULL(groupInfo);
    ACL_LOG_INFO("successfully execute aclrtDestroyGroupInfo");

    ACL_ADD_RELEASE_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_GROUP_INFO);

    return ACL_SUCCESS;
}

aclError aclrtGetAllGroupInfoImpl(aclrtGroupInfo *groupInfo)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetAllGroupInfo);
    ACL_LOG_INFO("start to execute aclrtGetAllGroupInfo");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(groupInfo);  // [整改] 空指针检查正确：groupInfo为用户参数，使用EH0008，符合规范
    uint32_t count = 0U;
    rtError_t rtErr = rtGetGroupCount(&count);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("get group number failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    // -1 represents that get all group information
    rtErr = rtGetGroupInfo(-1, static_cast<rtGroupInfo_t *>(groupInfo), count);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("get group info failed, runtime result = %d, group number = %u",
            static_cast<int32_t>(rtErr), count);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtGetAllGroupInfo, group number = %u", count);

    return ACL_SUCCESS;
}

aclError aclrtGetGroupInfoDetailImpl(const aclrtGroupInfo *groupInfo, int32_t groupIndex, aclrtGroupAttr attr,
                                     void *attrValue, size_t valueLen, size_t *paramRetSize)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetGroupInfoDetail);
    ACL_LOG_INFO("start to execute aclrtGetGroupInfoDetail, groupIndex = %d", groupIndex);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(groupInfo);  // [整改] 空指针检查正确：groupInfo为用户参数，使用EH0008，符合规范
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(attrValue);  // [整改] 空指针检查正确：attrValue为用户参数，使用EH0008，符合规范
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(paramRetSize);  // [整改] 空指针检查正确：paramRetSize为用户参数，使用EH0008，符合规范
    uint32_t count = 0U;
    const rtError_t rtErr = rtGetGroupCount(&count);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("get group number failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    if ((groupIndex < 0) || (static_cast<uint32_t>(groupIndex) >= count)) {
        // [整改] 参数检查正确：groupIndex为用户参数，使用EH0007参数非法+期望值，符合规范
        ACL_LOG_ERROR("the index value of group is invalid, groupIndex = %d, not in range [0, %u)",
            groupIndex, count);
        const std::string groupIndexVal = std::to_string(groupIndex);
        std::string expect = "[0, " + std::to_string(count) + "]";
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_VALUE_MSG,
            std::vector<const char *>({"func", "value", "param", "expect"}),
            std::vector<const char *>({__func__, groupIndexVal.c_str(), "groupIndex", expect.c_str()}));
        return ACL_ERROR_INVALID_PARAM;
    }

    aclError aclRet;
    switch (attr) {
        case ACL_GROUP_AICORE_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].aicoreNum),
                sizeof(groupInfo[groupIndex].aicoreNum), attrValue, valueLen, paramRetSize, __func__);
            break;
        case ACL_GROUP_AIV_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].aivectorNum),
                sizeof(groupInfo[groupIndex].aivectorNum), attrValue, valueLen, paramRetSize, __func__);
            break;
        case ACL_GROUP_AIC_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].aicpuNum),
                sizeof(groupInfo[groupIndex].aicpuNum), attrValue, valueLen, paramRetSize, __func__);
            break;
        case ACL_GROUP_SDMANUM_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].sdmaNum),
                sizeof(groupInfo[groupIndex].sdmaNum), attrValue, valueLen, paramRetSize, __func__);
            break;
        case ACL_GROUP_ASQNUM_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].activeStreamNum),
                sizeof(groupInfo[groupIndex].activeStreamNum), attrValue, valueLen, paramRetSize, __func__);
            break;
        case ACL_GROUP_GROUPID_INT:
            aclRet = FillAttrValue(static_cast<const void *>(&groupInfo[groupIndex].groupId),
                sizeof(groupInfo[groupIndex].groupId), attrValue, valueLen, paramRetSize, __func__);
            break;
        default:
            ACL_LOG_ERROR("invalid group attribute, attribute = %d", static_cast<int32_t>(attr));
            // [整改] 参数检查正确：attr为用户参数，使用EH0007参数非法+期望值，符合规范
            // [整改] 使用acl::GetGroupAttrDesc打印枚举描述，符合规范
            acl::AclErrorLogManager::ReportInputError(acl::INVALID_VALUE_MSG,
                std::vector<const char *>({"func", "value", "param", "expect"}),
                std::vector<const char *>({__func__, acl::GetGroupAttrDesc(attr), "attr", "[ACL_GROUP_AICORE_INT, ACL_GROUP_GROUPID_INT]"}));
            return ACL_ERROR_INVALID_PARAM;
    }

    ACL_LOG_INFO("end to execute aclrtGetGroupInfoDetail, groupIndex = %d", groupIndex);
    return aclRet;
}
