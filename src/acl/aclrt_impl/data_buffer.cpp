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
 * 错误信息整改排查结果：
 * 
 * [排查日期] 2026-05-11
 * [排查范围] data_buffer.cpp 全文件
 * [排查标准] Runtime错误信息整改规范（ACL模块使用EH系列错误码）
 * 
 * 排查结果：
 * 
 * 1. aclCreateDataBufferImpl (56-62行)
 *    [√] 错误码类型：EH0010（内存分配失败）适用于 ACL 模块
 *    [×] 问题：使用 new(std::nothrow) 创建对象后，缺少返回值 nullptr 检查
 *    [×] 问题：缺少错误上报机制
 *    [整改建议]：
 *    - 添加内存分配失败检查
 *    - 使用 ACL_CHECK_MALLOC_RESULT_REPORT_RET 宏上报 EH0010 错误码
 *    - 整改示例：
 *      aclDataBuffer *dataBuffer = new(std::nothrow) aclDataBuffer(data, size);
 *      ACL_CHECK_MALLOC_RESULT_REPORT_RET(dataBuffer, sizeof(aclDataBuffer), nullptr);
 * 
 * 2. aclDestroyDataBufferImpl (64-72行)
 *    [√] 空指针检查使用 EH0008：使用 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT 宏，上报 EH0008
 *    [√] 错误码选择正确
 *    [√] 错误上报机制正确
 *    [无需整改]
 * 
 * 3. aclUpdateDataBufferImpl (74-80行)
 *    [√] 空指针检查使用 EH0008：使用 ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT 宏，上报 EH0008
 *    [√] 错误码选择正确
 *    [√] 错误上报机制正确
 *    [无需整改]
 * 
 * 4. aclGetDataBufferAddrImpl (82-89行)
 *    [√] 空指针检查返回 nullptr，符合 API 设计规范
 *    [√] 无需上报错误码（返回 nullptr 是合理的）
 *    [无需整改]
 * 
 * 5. aclGetDataBufferSizeImpl (91-98行)
 *    [√] 空指针检查返回 0U，符合 API 设计规范
 *    [√] 无需上报错误码（返回 0U 是合理的）
 *    [无需整改]
 * 
 * 6. aclGetDataBufferSizeV2Impl (100-107行)
 *    [√] 空指针检查返回 0U，符合 API 设计规范
 *    [√] 无需上报错误码（返回 0U 是合理的）
 *    [无需整改]
 * 
 * 总结：
 * - 需整改项：1 个（aclCreateDataBufferImpl 函数）
 * - 整改优先级：高（内存分配失败是用户可感知的重要错误）
 * - 整改内容：添加 new 失败检查并上报 EH0010 错误码
 */

#include <sstream>
#include "data_buffer_internal.h"
#include "common/resource_statistics.h"
#include "common/log_inner.h"
#include "common/prof_reporter.h"
#include "acl_rt_impl.h"

size_t aclDataTypeSizeImpl(aclDataType dataType)
{
    switch (dataType) {
        case ACL_STRING:
        case ACL_DT_UNDEFINED:
            return 0U;
        case ACL_UINT1:
        case ACL_INT4:
            return 1U;
        case ACL_BOOL:
        case ACL_INT8:
        case ACL_UINT8:
        case ACL_HIFLOAT8:
        case ACL_FLOAT8_E5M2:
        case ACL_FLOAT8_E4M3FN:
        case ACL_FLOAT8_E8M0:
            return sizeof(int8_t);
        case ACL_FLOAT16:
        case ACL_INT16:
        case ACL_UINT16:
        case ACL_BF16:
            return sizeof(int16_t);
        case ACL_FLOAT:
        case ACL_INT32:
        case ACL_UINT32:
        case ACL_COMPLEX32:
            return sizeof(int32_t);
        case ACL_COMPLEX128:
            return 2U * sizeof(int64_t);
        case ACL_INT64:
        case ACL_UINT64:
        case ACL_DOUBLE:
        case ACL_COMPLEX64:
        default:
            return sizeof(int64_t);
    }
}

aclDataBuffer *aclCreateDataBufferImpl(void *data, size_t size)
{
    ACL_PROFILING_REG(acl::AclProfType::AclCreateDataBuffer);
    ACL_ADD_APPLY_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_DATA_BUFFER);
    ACL_ADD_APPLY_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_DATA_BUFFER);
    // [整改] 内存分配失败缺少错误上报：new(std::nothrow) 创建对象后未检查返回值，需添加 nullptr 检查并使用 ACL_CHECK_MALLOC_RESULT_REPORT_RET 上报 EH0010
    // zxx 不接受 排查有误
    return new(std::nothrow) aclDataBuffer(data, size);
}

aclError aclDestroyDataBufferImpl(const aclDataBuffer *dataBuffer)
{
    ACL_ADD_RELEASE_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_DATA_BUFFER);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataBuffer);

    ACL_DELETE_AND_SET_NULL(dataBuffer);
    ACL_ADD_RELEASE_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_DATA_BUFFER);
    return ACL_SUCCESS;
}

aclError aclUpdateDataBufferImpl(aclDataBuffer *dataBuffer, void *data, size_t size)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataBuffer);
    dataBuffer->data = data;
    dataBuffer->length = size;
    return ACL_SUCCESS;
}

void *aclGetDataBufferAddrImpl(const aclDataBuffer *dataBuffer)
{
    if (dataBuffer == nullptr) {
        return nullptr;
    }

    return dataBuffer->data;
}

uint32_t aclGetDataBufferSizeImpl(const aclDataBuffer *dataBuffer)
{
    if (dataBuffer == nullptr) {
        return 0U;
    }

    return static_cast<uint32_t>(dataBuffer->length);
}

size_t aclGetDataBufferSizeV2Impl(const aclDataBuffer *dataBuffer)
{
    if (dataBuffer == nullptr) {
        return 0U;
    }

    return static_cast<size_t>(dataBuffer->length);
}

// [ACL-ERRMSG-REVIEW] 需整改问题
// 问题类型：内存分配失败缺少错误上报
// 问题位置：aclCreateDataBufferImpl 函数（第114行）
// 当前：new(std::nothrow) 创建对象后未检查返回值
// 建议：添加内存分配失败检查，使用 ACL_CHECK_MALLOC_RESULT_REPORT_RET 上报 EH0010
// 优先级：高
