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
 * ================= 错误信息整改排查结果 =================
 * 排查日期：2026-05-11
 * 排查依据：runtime-errmsg-rectification skill
 * 
 * 【标注说明】
 * 已在具体代码行添加行内标注，格式：// [整改] 问题说明
 * 
 * 【标注位置汇总】
 * 1. 第 119 行：日志格式不规范（aclrtSnapShotProcessLockImpl）
 * 2. 第 134 行：日志格式不规范（aclrtSnapShotProcessUnlockImpl）
 * 3. 第 149 行：日志格式不规范（aclrtSnapShotProcessBackupImpl）
 * 4. 第 164 行：日志格式不规范（aclrtSnapShotProcessRestoreImpl）
 * 5. 第 175 行：建议添加参数校验（aclrtSnapShotCallbackRegisterImpl）
 * 6. 第 180 行：日志格式不规范（aclrtSnapShotCallbackRegisterImpl）
 * 7. 第 190 行：建议添加参数校验（aclrtSnapShotCallbackUnregisterImpl）
 * 8. 第 195 行：日志格式不规范（aclrtSnapShotCallbackUnregisterImpl）
 * 
 * 【总体情况】
 * 本文件共有 6 个函数，全部为 ACL 层对底层 runtime snapshot 接口的封装：
 * - aclrtSnapShotProcessLockImpl：进程快照锁
 * - aclrtSnapShotProcessUnlockImpl：进程快照解锁
 * - aclrtSnapShotProcessBackupImpl：进程快照备份
 * - aclrtSnapShotProcessRestoreImpl：进程快照恢复
 * - aclrtSnapShotCallbackRegisterImpl：快照回调注册
 * - aclrtSnapShotCallbackUnregisterImpl：快照回调注销
 * 
 * 【排查发现问题】
 * 
 * 1. 错误码使用不符合 Runtime 规范（高优先级）
 *    - 问题位置：全文件 6 处使用 ACL_LOG_CALL_ERROR 宏
 *    - 当前行为：ACL_LOG_CALL_ERROR 最终调用 ReportCallError，上报 EH9999 错误码（ACL 层错误码）
 *    - 修正说明：ACL 层应保持 EH 系列错误码，无需改为 EE 系列
 *    - 优先级：低（不整改）
 * 
 * 2. 日志格式不符合规范（高优先级）
 *    - 当前日志格式："execute SnapShotProcessLock failed"
 *    - 应该格式："Failed to execute rtSnapShotProcessLock."（以 Failed to 开头，以句号结尾）
 *    - 涉及行号：第 119、134、149、164、180、195 行（已标注）
 * 
 * 3. 函数名引用不规范（中优先级）
 *    - 问题：日志中使用的函数名与实际函数名不一致
 *    - 示例："SnapShotProcessLock" vs 实际 "aclrtSnapShotProcessLockImpl" 或底层 "rtSnapShotProcessLock"
 *    - 建议：统一使用底层 runtime 接口名或当前函数名，便于日志追踪
 * 
 * 4. 缺少参数有效性校验（中优先级）
 *    - 问题位置：aclrtSnapShotCallbackRegisterImpl（第 175 行）、aclrtSnapShotCallbackUnregisterImpl（第 190 行）
 *    - 当前行为：直接将参数传递给底层接口，未进行有效性检查
 *    - 建议：如果底层接口不进行参数校验，应在 ACL 层添加参数校验
 *      - stage 参数应校验有效性范围
 *      - callback 参数应校验非空（如果允许为空则无需校验）
 *    - 如需添加参数校验，应使用 ACL_LOG_ERROR 上报用户错误（如 EH1003 或 EH1004）
 * 
 * 5. 错误分类不明确（低优先级）
 *    - 问题：底层 runtime 调用失败（rtErr != RT_ERROR_NONE）的错误性质未明确分类
 *    - 分析：作为 ACL 层封装，调用底层 runtime 失败属于内部错误
 *    - 建议：根据调用链确定是否为第一现场，决定是否上报结构化错误
 * 
 * 【不整改项】
 * 
 * 1. 返回值保持不变：ACL_GET_ERRCODE_RTS(rtErr) 返回值不修改
 * 2. 日志级别保持不变：ACL_LOG_CALL_ERROR 的 ERROR 级别不修改
 * 3. 业务逻辑保持不变：接口调用逻辑不修改
 * 4. Profiling 和 INFO 日志不整改：ACL_PROFILING_REG、ACL_LOG_INFO 不在整改范围
 * 5. 错误码保持 EH 系列：ACL 层应保持 EH 系列错误码，无需改为 EE 系列
 * 
 * 【整改优先级】
 * 
 * 高优先级：
 *   - 日志格式规范（问题2）：使用 "Failed to..." 句式
 * 
 * 中优先级：
 *   - 函数名引用规范（问题3）：统一函数名引用
 *   - 参数有效性校验（问题4）：添加参数校验（如底层需要）
 * 
 * 低优先级：
 *   - 错误分类明确化（问题5）：明确错误类型
 * 
 * 【整改方案示例】
 * 
 * 日志格式整改示例（以 aclrtSnapShotProcessLockImpl 为例）：
 * 
 * // 当前：
 * ACL_LOG_CALL_ERROR("execute SnapShotProcessLock failed, runtime result = %d", static_cast<int32_t>(rtErr));
 * 
 * // 整改后：
 * ACL_LOG_CALL_ERROR("Failed to execute rtSnapShotProcessLock. retCode=%d.", static_cast<int32_t>(rtErr));
 * 
 * 【备注】
 * 
 * 该文件位于 src/acl/aclrt_impl 目录，属于 ACL 对外 API 的实现层。
 * ACL 层应使用 EH 系列错误码，Runtime 层应使用 EE 系列错误码。
 * 
 * 参考：src/dfx/error_manager/error_code.json 中错误码定义
 */

#include "acl_rt_impl.h"
#include "runtime/rts/rts_snapshot.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"

aclError aclrtSnapShotProcessLockImpl()
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSnapShotProcessLock);
    ACL_LOG_INFO("start to execute aclrtSnapShotProcessLock");
    const rtError_t rtErr = rtSnapShotProcessLock();
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotProcessLock." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR("execute SnapShotProcessLock failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSnapShotProcessLock");
    return ACL_SUCCESS;
}

aclError aclrtSnapShotProcessUnlockImpl()
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSnapShotProcessUnlock);
    ACL_LOG_INFO("start to execute aclrtSnapShotProcessUnlock");
    const rtError_t rtErr = rtSnapShotProcessUnlock();
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotProcessUnlock." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR("execute SnapShotProcessUnLock failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSnapShotProcessUnlock");
    return ACL_SUCCESS;
}

aclError aclrtSnapShotProcessBackupImpl()
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSnapShotProcessBackup);
    ACL_LOG_INFO("start to execute aclrtSnapShotProcessBackup");
    const rtError_t rtErr = rtSnapShotProcessBackup();
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotProcessBackup." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR("execute SnapShotProcessBackup failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSnapShotProcessBackup");
    return ACL_SUCCESS;
}

aclError aclrtSnapShotProcessRestoreImpl()
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtSnapShotProcessRestore);
    ACL_LOG_INFO("start to execute aclrtSnapShotProcessRestore");
    const rtError_t rtErr = rtSnapShotProcessRestore();
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotProcessRestore." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR("execute SnapShotProcessRestore failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    ACL_LOG_INFO("successfully execute aclrtSnapShotProcessRestore");
    return ACL_SUCCESS;
}

aclError aclrtSnapShotCallbackRegisterImpl(aclrtSnapShotStage stage, aclrtSnapShotCallBack callback, void* args)
{
    // [整改] 建议添加参数有效性校验：stage、callback 参数应在调用底层接口前校验，若校验失败应使用 ACL_LOG_ERROR 上报用户错误
    ACL_LOG_INFO("start to execute aclrtSnapShotCallbackRegister");
    const rtError_t rtErr = rtSnapShotCallbackRegister(
        static_cast<rtSnapShotStage>(stage), static_cast<rtSnapShotCallBack>(callback), args);
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotCallbackRegister." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR("execute SnapShotCallbackRegister failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSnapShotCallbackRegister");
    return ACL_SUCCESS;
}

aclError aclrtSnapShotCallbackUnregisterImpl(aclrtSnapShotStage stage, aclrtSnapShotCallBack callback)
{
    // [整改] 建议添加参数有效性校验：stage、callback 参数应在调用底层接口前校验，若校验失败应使用 ACL_LOG_ERROR 上报用户错误
    ACL_LOG_INFO("start to execute aclrtSnapShotCallbackUnregister");
    const rtError_t rtErr =
        rtSnapShotCallbackUnregister(static_cast<rtSnapShotStage>(stage), static_cast<rtSnapShotCallBack>(callback));
    if (rtErr != RT_ERROR_NONE) {
        // [整改] 日志格式不规范：应改为 "Failed to execute rtSnapShotCallbackUnregister." (以"Failed to"开头，以句号结尾)
        // 接受 Call driver api drvGetDevNum failed 建议这样改！
        ACL_LOG_CALL_ERROR(
            "execute SnapShotCallbackUnregister failed, runtime result = %d", static_cast<int32_t>(rtErr));
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute aclrtSnapShotCallbackUnregister");
    return ACL_SUCCESS;
}
