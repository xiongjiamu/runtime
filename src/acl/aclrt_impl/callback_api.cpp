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
 * 1. 错误上报检查：
 *    - 文件中未使用 REPORT_INPUT_ERROR 或 REPORT_INNER_ERROR 宏，无错误上报需要整改。
 * 
 * 2. 日志打印检查：
 *    - 文件中未使用 RT_LOG_ERROR 等日志宏，无日志需要整改。
 * 
 * 3. 参数校验检查：
 *    - 4个函数均为简单的转发函数，直接调用 InitCallbackManager 的相应方法。
 *    - 未进行参数校验（如 type、cbFunc 空指针检查）。
 *    - 参数校验逻辑可能在 InitCallbackManager 内部实现，需进一步确认。
 * 
 * 4. 特殊场景检查：
 *    - 无 memcpy_s 等安全函数调用。
 *    - 无 new/malloc 内存分配。
 *    - 无驱动接口调用。
 *    - 无防御性编程逻辑。
 * 
 * 5. 返回值检查：
 *    - 函数直接返回 InitCallbackManager 方法的返回值，无返回值修改问题。
 * 
 * 排查结论：
 * - 该文件为简单的转发层，无错误信息整改项。
 * - 建议：如需在本层添加参数校验，应使用 REPORT_INPUT_ERROR 上报用户错误（如空指针使用 EE1004）。
 */

// zxx 该文件无需整改
#include "acl_rt_impl.h"
#include "init_callback_manager.h"

aclError aclInitCallbackRegisterImpl(aclRegisterCallbackType type, aclInitCallbackFunc cbFunc, void *userData)
{
    // [整改] 无错误上报和日志打印，为简单转发函数，无需整改
    return acl::InitCallbackManager::GetInstance().RegInitCallback(type, cbFunc, userData);
}

aclError aclInitCallbackUnRegisterImpl(aclRegisterCallbackType type, aclInitCallbackFunc cbFunc)
{
    // [整改] 无错误上报和日志打印，为简单转发函数，无需整改
    return acl::InitCallbackManager::GetInstance().UnRegInitCallback(type, cbFunc);
}

aclError aclFinalizeCallbackRegisterImpl(aclRegisterCallbackType type, aclFinalizeCallbackFunc cbFunc, void *userData)
{
    // [整改] 无错误上报和日志打印，为简单转发函数，无需整改
    return acl::InitCallbackManager::GetInstance().RegFinalizeCallback(type, cbFunc, userData);
}

aclError aclFinalizeCallbackUnRegisterImpl(aclRegisterCallbackType type, aclFinalizeCallbackFunc cbFunc)
{
    // [整改] 无错误上报和日志打印，为简单转发函数，无需整改
    return acl::InitCallbackManager::GetInstance().UnRegFinalizeCallback(type, cbFunc);
}

// [ACL-ERRMSG-REVIEW] 无需整改的问题
// 确认：该文件为简单转发层，无错误上报和日志打印