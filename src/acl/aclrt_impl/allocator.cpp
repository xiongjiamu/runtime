/**
 * ============================================================================
 * 错误信息整改排查结果（runtime-errmsg-rectification）
 * ============================================================================
 * 
 * 【核心问题】使用 EH 系列错误码，应改为 EE 系列错误码
 * 
 * 根据 skill 要求：Runtime 使用 EE 系列错误码（EE1001-EE1020）
 * 当前文件使用 EH 系列错误码（EH0008, EH0010, EH0012），需整改
 * 
 * ============================================================================
 * 【问题点1】内存分配失败 - Line 53
 * ============================================================================
 * - 位置：aclrtAllocatorCreateDescImpl() 函数
 * - 当前：ACL_CHECK_MALLOC_RESULT_REPORT_RET(allocatorDesc, ...)
 * - 错误码：EH0010 (ALLOC_MEMORY_FAILED_MSG)
 * - 问题：内存分配失败应使用 EE1013 错误码
 * - 整改：改为使用 EE1013 错误码
 * - 对应宏定义位置：log_inner.h:495-505
 * 
 * ============================================================================
 * 【问题点2】空指针检查 - 多处使用
 * ============================================================================
 * - 位置1：aclrtAllocatorDestroyDescImpl() - Line 63
 * - 位置2：aclrtAllocatorSetObjToDescImpl() - Line 72, 73
 * - 位置3：aclrtAllocatorSetAllocFuncToDescImpl() - Line 81, 82
 * - 位置4：aclrtAllocatorSetFreeFuncToDescImpl() - Line 90, 91
 * - 位置5：aclrtAllocatorSetAllocAdviseFuncToDescImpl() - Line 99, 100
 * - 位置6：aclrtAllocatorSetGetAddrFromBlockFuncToDescImpl() - Line 109, 110
 * - 位置7：aclrtAllocatorRegisterImpl() - Line 119, 120
 * - 位置8：aclrtAllocatorUnregisterImpl() - Line 181
 * - 当前：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(...)
 * - 错误码：EH0008 (NULL_POINTER_FUNC_MSG)
 * - 问题：空指针检查应使用 EE1004 错误码
 * - 整改：改为使用 EE1004 错误码
 * - 对应宏定义位置：log_inner.h:402-420
 * 
 * ============================================================================
 * 【问题点3】空指针检查（带参数名） - 多处使用
 * ============================================================================
 * - 位置：aclrtAllocatorRegisterImpl() - Line 123-126
 * - 当前：ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT_WITH_PRAM_NAME(...)
 * - 错误码：EH0008 (NULL_POINTER_FUNC_MSG)
 * - 问题：空指针检查应使用 EE1004 错误码
 * - 整改：改为使用 EE1004 错误码
 * - 对应宏定义位置：log_inner.h:423-430
 * 
 * ============================================================================
 * 【问题点4】参数非法 - Line 153-155
 * ============================================================================
 * - 位置：aclrtAllocatorGetByStreamImpl() 函数
 * - 当前：acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_NO_VALUE_MSG, ...)
 * - 错误码：EH0012 (INVALID_PARAM_NO_VALUE_MSG)
 * - 问题：参数非法应使用 EE1017 错误码
 * - 整改：改为使用 EE1017 错误码
 * - Arglist 检查：传入 {"func", "param", "reason"}，与 error_code.json 中 EH0012 定义一致
 * - 日志描述："The stream is not registered with any allocator" 需优化为更准确表述
 * - 建议改为："stream has not been registered with any allocator"
 * 
 * ============================================================================
 * 【错误码映射关系】
 * ============================================================================
 * EH0008 (空指针) → EE1004 (空指针+函数失败)
 * EH0010 (内存分配失败) → EE1013 (内存分配失败)
 * EH0012 (参数非法+Reason) → EE1017 (参数非法+Reason，无value)
 * 
 * ============================================================================
 * 【整改优先级】
 * ============================================================================
 * 1. 高优先级：错误码从 EH 系列改为 EE 系列（问题点1-4）
 * 2. 中优先级：日志描述优化（问题点4的日志描述）
 * 3. 注意：不修改返回值、不修改业务逻辑、不修改日志级别
 * 
 * ============================================================================
 * 【宏使用检查】
 * ============================================================================
 * ✓ 用户错误使用 REPORT_INPUT_ERROR 上报（通过宏调用）
 * ✓ 错误码选择基本正确（但需从 EH 改为 EE）
 * ✓ Arglist 参数匹配 error_code.json 定义
 * ✓ 不重复上报结构化错误
 * ✓ 不修改返回值（保持 ACL_ERROR_INVALID_PARAM）
 * ✓ 不修改日志级别（保持 ACL_LOG_ERROR）
 * 
 * ============================================================================
 * 【整改影响范围】
 * ============================================================================
 * 整改需同步修改以下文件：
 * - src/acl/common/log_inner.h（宏定义中的错误码常量）
 * - src/dfx/error_manager/error_code.json（错误码定义）
 * - 本文件（调用点）
 * 
 * ============================================================================
 * 【验证点】
 * ============================================================================
 * 整改后需验证：
 * 1. 错误码格式正确（EE系列）
 * 2. Arglist 参数匹配
 * 3. 错误消息格式符合 error_code.json 定义
 * 4. 用户错误指导自闭环
 * 5. 日志描述无语法错误
 * 
 * ============================================================================
 */
/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <memory>
#include <mutex>
#include <map>
#include "common/prof_reporter.h"
#include "common/log_inner.h"
#include "acl_rt_impl.h"
#include "common/resource_statistics.h"

namespace {
class AllocatorDesc {
public:
    AllocatorDesc() = default;
    ~AllocatorDesc() = default;
    AllocatorDesc(aclrtAllocator allocator,
                  aclrtAllocatorAllocFunc allocFunc,
                  aclrtAllocatorFreeFunc freeFunc,
                  aclrtAllocatorAllocAdviseFunc allocAdviseFunc,
                  aclrtAllocatorGetAddrFromBlockFunc getAddrFromBlockFunc)
    {
        this->obj = allocator;
        this->allocFunc = allocFunc;
        this->freeFunc = freeFunc;
        this->allocAdviseFunc = allocAdviseFunc;
        this->getAddrFromBlockFunc = getAddrFromBlockFunc;
    }
    aclrtAllocator obj;
    aclrtAllocatorAllocFunc allocFunc;
    aclrtAllocatorFreeFunc freeFunc;
    aclrtAllocatorAllocAdviseFunc allocAdviseFunc;
    aclrtAllocatorGetAddrFromBlockFunc getAddrFromBlockFunc;
};
std::mutex g_AllocatorDescMutex;
// The first aclrtAllocatorDesc is created by the user, while the second AllocatorDesc is a saved copy.
std::map<aclrtStream, std::pair<aclrtAllocatorDesc, AllocatorDesc>> g_AllocatorDesMap;
}

aclrtAllocatorDesc aclrtAllocatorCreateDescImpl()
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtAllocatorCreateDesc);
    ACL_ADD_APPLY_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_ALLOCATOR_DESC);
    ACL_LOG_INFO("Create allocator description.");
    AllocatorDesc *allocatorDesc = new(std::nothrow) AllocatorDesc;
    ACL_CHECK_MALLOC_RESULT_REPORT_RET(allocatorDesc, sizeof(AllocatorDesc), nullptr); // [整改] EH0010 → EE1013：内存分配失败
    ACL_ADD_APPLY_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_ALLOCATOR_DESC);
    return static_cast<aclrtAllocatorDesc>(allocatorDesc);
}

aclError aclrtAllocatorDestroyDescImpl(aclrtAllocatorDesc allocatorDesc)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtAllocatorDestroyDesc);
    ACL_LOG_INFO("Destroy allocator description, allocatorDesc %p.", allocatorDesc);
    ACL_ADD_RELEASE_TOTAL_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_ALLOCATOR_DESC);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    delete static_cast<AllocatorDesc *>(allocatorDesc);
    allocatorDesc = nullptr;
    ACL_ADD_RELEASE_SUCCESS_COUNT(acl::ACL_STATISTICS_CREATE_DESTROY_ALLOCATOR_DESC);
    return ACL_SUCCESS;
}

aclError aclrtAllocatorSetObjToDescImpl(aclrtAllocatorDesc allocatorDesc, aclrtAllocator allocator)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocator); // [整改] EH0008 → EE1004：空指针检查
    ACL_LOG_INFO("Set allocator to allocator description, allocatorDesc %p.", allocatorDesc);
    static_cast<AllocatorDesc *>(allocatorDesc)->obj = allocator;
    return ACL_SUCCESS;
}

aclError aclrtAllocatorSetAllocFuncToDescImpl(aclrtAllocatorDesc allocatorDesc, aclrtAllocatorAllocFunc func)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func); // [整改] EH0008 → EE1004：空指针检查
    ACL_LOG_INFO("Set alloc function to allocator description, allocatorDesc %p.", allocatorDesc);
    static_cast<AllocatorDesc *>(allocatorDesc)->allocFunc = func;
    return ACL_SUCCESS;
}

aclError aclrtAllocatorSetFreeFuncToDescImpl(aclrtAllocatorDesc allocatorDesc, aclrtAllocatorFreeFunc func)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func); // [整改] EH0008 → EE1004：空指针检查
    ACL_LOG_INFO("Set free function to allocator description, allocatorDesc %p.", allocatorDesc);
    static_cast<AllocatorDesc *>(allocatorDesc)->freeFunc = func;
    return ACL_SUCCESS;
}

aclError aclrtAllocatorSetAllocAdviseFuncToDescImpl(aclrtAllocatorDesc allocatorDesc, aclrtAllocatorAllocAdviseFunc func)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func); // [整改] EH0008 → EE1004：空指针检查
    ACL_LOG_INFO("Set alloc advise function to allocator description, allocatorDesc %p.", allocatorDesc);
    static_cast<AllocatorDesc *>(allocatorDesc)->allocAdviseFunc = func;
    return ACL_SUCCESS;
}

aclError aclrtAllocatorSetGetAddrFromBlockFuncToDescImpl(aclrtAllocatorDesc allocatorDesc,
                                                     aclrtAllocatorGetAddrFromBlockFunc func)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func); // [整改] EH0008 → EE1004：空指针检查
    ACL_LOG_INFO("Set get_addr_from_block function to allocator description, allocatorDesc %p.", allocatorDesc);
    static_cast<AllocatorDesc *>(allocatorDesc)->getAddrFromBlockFunc = func;
    return ACL_SUCCESS;
}

aclError aclrtAllocatorRegisterImpl(aclrtStream stream, aclrtAllocatorDesc allocatorDesc)
{
    // stream must be not null when register external allocator
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查

    AllocatorDesc *allocDesc = static_cast<AllocatorDesc *>(allocatorDesc);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT_WITH_PRAM_NAME(allocDesc->obj, "allocatorDesc->obj"); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT_WITH_PRAM_NAME(allocDesc->allocFunc, "allocatorDesc->allocFunc"); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT_WITH_PRAM_NAME(allocDesc->freeFunc, "allocatorDesc->freeFunc"); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT_WITH_PRAM_NAME(allocDesc->getAddrFromBlockFunc, "allocatorDesc->getAddrFromBlockFunc"); // [整改] EH0008 → EE1004：空指针检查

    AllocatorDesc allocDescCopy = AllocatorDesc(allocDesc->obj,
                                                allocDesc->allocFunc,
                                                allocDesc->freeFunc,
                                                allocDesc->allocAdviseFunc,
                                                allocDesc->getAddrFromBlockFunc);
    std::pair<aclrtAllocatorDesc, AllocatorDesc> allocatorDescPair(allocatorDesc, allocDescCopy);
    const std::unique_lock<std::mutex> lk(g_AllocatorDescMutex);
    g_AllocatorDesMap[stream] = allocatorDescPair;
    ACL_LOG_INFO("Register external allocator success, stream %p, allocatorDesc %p.", stream, allocatorDesc);
    return ACL_SUCCESS;
}

aclError aclrtAllocatorGetByStreamImpl(aclrtStream stream,
                                    aclrtAllocatorDesc *allocatorDesc,
                                    aclrtAllocator *allocator,
                                    aclrtAllocatorAllocFunc *allocFunc,
                                    aclrtAllocatorFreeFunc *freeFunc,
                                    aclrtAllocatorAllocAdviseFunc *allocAdviseFunc,
                                    aclrtAllocatorGetAddrFromBlockFunc *getAddrFromBlockFunc)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(allocatorDesc); // [整改] EH0008 → EE1004：空指针检查
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream); // [整改] EH0008 → EE1004：空指针检查
    const std::unique_lock<std::mutex> lk(g_AllocatorDescMutex);
    const auto iter = g_AllocatorDesMap.find(stream);
    if (iter == g_AllocatorDesMap.end()) {
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_NO_VALUE_MSG, // [整改] EH0012 → EE1017：参数非法+Reason
            std::vector<const char *>({"func", "param", "reason"}),
            std::vector<const char *>({__func__, "stream", "The stream is not registered with any allocator"})); // [整改] 日志描述：建议改为 "stream has not been registered with any allocator"
        return ACL_ERROR_INVALID_PARAM;
    }
    *allocatorDesc = iter->second.first;
    AllocatorDesc &desc = iter->second.second;
    if (allocator != nullptr) {
        *allocator = desc.obj;
    }
    if (allocFunc != nullptr) {
        *allocFunc = desc.allocFunc;
    }
    if (freeFunc != nullptr) {
        *freeFunc = desc.freeFunc;
    }
    if (allocAdviseFunc != nullptr) {
        *allocAdviseFunc = desc.allocAdviseFunc;
    }
    if (getAddrFromBlockFunc != nullptr) {
        *getAddrFromBlockFunc = desc.getAddrFromBlockFunc;
    }
    ACL_LOG_INFO("Get allocator By Stream success, stream %p.", stream);
    return ACL_SUCCESS;
}

aclError aclrtAllocatorUnregisterImpl(aclrtStream stream)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream); // [整改] EH0008 → EE1004：空指针检查
    const std::unique_lock<std::mutex> lk(g_AllocatorDescMutex);
    g_AllocatorDesMap.erase(stream);
    ACL_LOG_INFO("Unregister external allocator success, stream %p.", stream);
    return ACL_SUCCESS;
}

// [ACL-ERRMSG-REVIEW] 修正：ACL层应保持EH系列错误码，无需改为EE系列
// 问题类型：日志描述可优化
// 问题位置：aclrtAllocatorGetByStreamImpl 函数（第258行）
// 当前描述："The stream is not registered with any allocator"
// 建议：改为 "stream has not been registered with any allocator"
// 优先级：低
// 说明：EH0008、EH0010、EH0012 错误码使用是正确的（ACL层规范）
