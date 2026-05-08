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
 * ==================== 错误信息整改排查结果 ====================
 * 排查时间：2026-05-11
 * 排查范围：根据 runtime-errmsg-rectification skill 要求检查错误上报规范
 * 
 * 一、整体问题
 * -------------
 * 1. 【严重】缺少结构化错误上报：
 *    - 整个文件未使用 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR 上报结构化错误
 *    - 所有错误处理仅有返回值，不符合 Runtime 规范要求
 *    - Runtime 规范：用户错误应使用 REPORT_INPUT_ERROR + EE系列错误码（EE1001-EE1020）
 * 
 * 二、具体问题明细
 * ---------------
 * 
 * 2. 【第28、46、82、95行】空指针检查缺少错误上报：
 *    - 当前代码：if (cbFunc == nullptr) { return ACL_ERROR_INVALID_PARAM; }
 *    - 问题：空指针检查应使用 EE1004 错误码上报用户错误
 *    - 整改建议：
 *      方案1：使用专用宏 PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(cbFunc, ACL_ERROR_INVALID_PARAM)
 *      方案2：使用 REPORT_INPUT_ERROR("EE1004", "%s failed because %s cannot be a NULL pointer.", __func__, "cbFunc")
 *    - 受影响函数：
 *      * RegInitCallback (第28行)
 *      * UnRegInitCallback (第46行)
 *      * RegFinalizeCallback (第82行)
 *      * UnRegFinalizeCallback (第95行)
 * 
 * 3. 【第33、87行】错误码选择不当 - 重复注册：
 *    - 当前代码：if (type != ACL_REG_TYPE_OTHER && initCallbackMap_.count(type) != 0U) {
 *                 return ACL_ERROR_INTERNAL_ERROR;
 *               }
 *    - 问题：使用 ACL_ERROR_INTERNAL_ERROR（内部错误），但这是用户可控制的错误（重复注册）
 *    - 原因分析：用户重复注册同一个回调类型（非ACL_REG_TYPE_OTHER）是用户行为导致的错误
 *    - 整改建议：改用用户错误码 EE1018（API调用序列错误）
 *      示例：REPORT_INPUT_ERROR("EE1018", "%s failed. Reason: callback type %d is already registered.",
 *              __func__, type);
 *    - 受影响函数：
 *      * RegInitCallback (第33行)
 *      * RegFinalizeCallback (第87行)
 * 
 * 4. 【第51、100行】错误码选择不当 - 回调不存在检查：
 *    - 当前代码：if (initCallbackMap_.count(type) == 0U) { return ACL_ERROR_INTERNAL_ERROR; }
 *    - 问题：使用 ACL_ERROR_INTERNAL_ERROR，但这是用户错误（尝试取消注册不存在的回调）
 *    - 原因分析：用户传入一个未注册的 type 是用户参数错误
 *    - 整改建议：改用用户错误码 EE1017（参数非法+Reason）
 *      示例：REPORT_INPUT_ERROR("EE1017", "%s failed. Parameter %s is invalid. Reason: callback type %d is not registered.",
 *              __func__, "type", type);
 *    - 受影响函数：
 *      * UnRegInitCallback (第51行)
 *      * UnRegFinalizeCallback (第100行)
 * 
 * 5. 【第61、110行】错误码选择不当 - 回调函数不存在：
 *    - 当前代码：遍历后未找到匹配的 cbFunc，返回 ACL_ERROR_INTERNAL_ERROR
 *    - 问题：使用 ACL_ERROR_INTERNAL_ERROR，但这是用户错误（传入不存在的 cbFunc）
 *    - 原因分析：用户传入的回调函数指针不存在或未注册，是用户参数错误
 *    - 整改建议：改用用户错误码 EE1017 或 EE1001
 *      示例：REPORT_INPUT_ERROR("EE1017", "%s failed. Parameter %s is invalid. Reason: the specified callback function is not registered.",
 *              __func__, "cbFunc");
 *    - 受影响函数：
 *      * UnRegInitCallback (第61行)
 *      * UnRegFinalizeCallback (第110行)
 * 
 * 三、符合规范的部分
 * -----------------
 * 1. ✓ 未修改返回值：所有返回值保持 ACL_ERROR_INVALID_PARAM / ACL_ERROR_INTERNAL_ERROR 不变（符合要求）
 * 2. ✓ 未整改普通日志：本文件无 RT_LOG_ERROR 等普通日志，无需整改
 * 3. ✓ 无重复上报：当前无上报，整改时需确保每个错误场景只上报一次
 * 4. ✓ 业务逻辑未修改：仅排查，未修改任何业务逻辑
 * 
 * 四、整改优先级
 * -------------
 * [P0-严重] 添加结构化错误上报（所有错误场景）
 * [P1-高] 错误码分类调整：用户错误改用 EE1001-EE1020，不使用 ACL_ERROR_INTERNAL_ERROR
 * [P2-中] 使用专用宏简化空指针检查代码
 * 
 * 五、备注
 * -------
 * 1. 本文件属于 ACL 层（aclrt_impl），错误码使用应遵循 Runtime 规范（EE系列）
 * 2. 第20行单例模式的内存分配失败场景：注释已说明"让程序正常终止"，该场景不需要整改
 * 3. 第71、119行 callback 执行失败的错误：已正确返回 callback 返回值，无需额外上报（callback 自身处理）
 * 
 * ==================== 排查结束 ====================
 */

#include "init_callback_manager.h"
#include "acl/acl_base.h"
#include "acl_rt_impl_base.h"

namespace acl {
InitCallbackManager &InitCallbackManager::GetInstance()
{
    // 单例模式上下文不做判空和捕获异常，内存分配失败这种极端情况让程序正常终止，比引入更复杂的错误处理逻辑更合理
    // 这里单例在堆上申请且内存不显式释放，是考虑到so卸载顺序的问题，延长单例的生命周期确保不引入异常
    static InitCallbackManager *instance = new InitCallbackManager();
    return *instance;
}

InitCallbackManager::InitCallbackManager(){}

aclError InitCallbackManager::RegInitCallback(aclRegisterCallbackType type, aclInitCallbackFunc cbFunc, void *userData)
{
    if (cbFunc == nullptr) {
        // [整改] 空指针检查缺少结构化错误上报，应使用EE1004错误码上报用户错误
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INVALID_PARAM;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (type != ACL_REG_TYPE_OTHER && initCallbackMap_.count(type) != 0U) {
        // [整改] 错误码选择不当：重复注册是用户可控制的错误，应使用EE1018而非ACL_ERROR_INTERNAL_ERROR
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INTERNAL_ERROR;
    }
    initCallbackMap_.insert({type, {cbFunc, userData}});
    // 已经初始化的情况下，需要立即执行
    if (GetAclInitFlag()) {
        auto &configData = GetConfigPathStr();
        (void)cbFunc(configData.c_str(), configData.size(), userData);
    }
    return ACL_SUCCESS;
}

aclError InitCallbackManager::UnRegInitCallback(aclRegisterCallbackType type, aclInitCallbackFunc cbFunc)
{
    if (cbFunc == nullptr) {
        // [整改] 空指针检查缺少结构化错误上报，应使用EE1004错误码上报用户错误
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INVALID_PARAM;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (initCallbackMap_.count(type) == 0U) {
        // [整改] 错误码选择不当：尝试取消注册不存在的回调类型是用户参数错误，应使用EE1017而非ACL_ERROR_INTERNAL_ERROR
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INTERNAL_ERROR;
    }
    const auto range = initCallbackMap_.equal_range(type);
    for (auto it = range.first; it != range.second;) {
        if (it->second.first == cbFunc) {
            initCallbackMap_.erase(it);
            return ACL_SUCCESS;
        }
        ++it;
    }
    // [整改] 错误码选择不当：传入不存在的回调函数指针是用户参数错误，应使用EE1017而非ACL_ERROR_INTERNAL_ERROR
    // zxx 不接受 原因：原来不打error日志
    return ACL_ERROR_INTERNAL_ERROR;
}

aclError InitCallbackManager::NotifyInitCallback(aclRegisterCallbackType type,
                                                 const char *configStr, size_t len)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    const auto range = initCallbackMap_.equal_range(type);
    for (auto it = range.first; it != range.second; ++it) {
        // callback可以保证不为空
        auto ret = it->second.first(configStr, len, it->second.second);
        if (ret != ACL_SUCCESS) {
            return ret;
        }
    }
    return ACL_SUCCESS;
}

aclError InitCallbackManager::RegFinalizeCallback(aclRegisterCallbackType type, aclFinalizeCallbackFunc cbFunc,
                                                   void *userData)
{
    if (cbFunc == nullptr) {
        // [整改] 空指针检查缺少结构化错误上报，应使用EE1004错误码上报用户错误
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INVALID_PARAM;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (type != ACL_REG_TYPE_OTHER && finalizeCallbackMap_.count(type) != 0U) {
        // [整改] 错误码选择不当：重复注册是用户可控制的错误，应使用EE1018而非ACL_ERROR_INTERNAL_ERROR
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INTERNAL_ERROR;
    }
    finalizeCallbackMap_.insert({type, {cbFunc, userData}});
    return ACL_SUCCESS;
}

aclError InitCallbackManager::UnRegFinalizeCallback(aclRegisterCallbackType type, aclFinalizeCallbackFunc cbFunc)
{
    if (cbFunc == nullptr) {
        // [整改] 空指针检查缺少结构化错误上报，应使用EE1004错误码上报用户错误
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INVALID_PARAM;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (finalizeCallbackMap_.count(type) == 0U) {
        // [整改] 错误码选择不当：尝试取消注册不存在的回调类型是用户参数错误，应使用EE1017而非ACL_ERROR_INTERNAL_ERROR
        // zxx 不接受 原因：原来不打error日志
        return ACL_ERROR_INTERNAL_ERROR;
    }
    const auto range = finalizeCallbackMap_.equal_range(type);
    for (auto it = range.first; it != range.second;) {
        if (it->second.first == cbFunc) {
            finalizeCallbackMap_.erase(it);
            return ACL_SUCCESS;
        }
        ++it;
    }
    // [整改] 错误码选择不当：传入不存在的回调函数指针是用户参数错误，应使用EE1017而非ACL_ERROR_INTERNAL_ERROR
    // zxx 不接受 原因：原来不打error日志
    return ACL_ERROR_INTERNAL_ERROR;
}

aclError InitCallbackManager::NotifyFinalizeCallback(aclRegisterCallbackType type)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    const auto range = finalizeCallbackMap_.equal_range(type);
    for (auto it = range.first; it != range.second; ++it) {
        // callback可以保证不为空
        auto ret = it->second.first(it->second.second);
        if (ret != ACL_SUCCESS) {
            return ret;
        }
    }
    return ACL_SUCCESS;
}
}