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
 * 错误信息整改问题排查结果（runtime-errmsg-rectification）
 * 
 * 一、文件归属与错误码规范
 * 1. 本文件属于 ACL 模块，应使用 ACL 错误码（EH0001-EH0013），而非 Runtime 错误码（EE1001-EE1020）
 * 2. ACL 错误码定义见 error_code.json 中 "ACL Errors" 部分
 * 
 * 二、主要整改问题
 * 
 * 【问题1】用户错误未上报结构化错误（Line 48, 62, 75-76, 84-85, 97-98, 103-105, 110, 123-124, 129-130, 137-138, 153, 165-167, 172-173, 179, 186）
 * - 问题：多处使用 ACL_LOG_INNER_ERROR 或 ACL_LOG_CALL_ERROR 仅打印日志，未上报用户错误
 * - 影响：用户无法通过结构化错误信息自闭环问题
 * - 建议：根据错误类型使用 acl::AclErrorLogManager::ReportInputError + EH系列错误码
 * 
 * 【问题2】API调用序列错误应使用用户错误码（Line 97-98, 123-124, 165-167）
 * - 问题：aclInit 未执行属于用户 API 调用序列错误，使用了 ACL_LOG_INNER_ERROR（内部错误）
 * - 建议：使用 ReportInputError + INVALID_PARAM_MSG (EH0001) 或类似用户错误码
 * - 参考：ACL 未提供专门的 API 调用序列错误码，建议使用 EH0001 或 EH0009
 * 
 * 【问题3】重复初始化错误应使用用户错误码（Line 103-105）
 * - 问题：重复初始化 aclmdlInitDump 属于用户错误，使用了 ACL_LOG_INNER_ERROR（内部错误）
 * - 建议：使用 ReportInputError + INVALID_PARAM_MSG (EH0001)
 * 
 * 【问题4】配置文件解析失败应使用用户错误码（Line 75-76, 84-85, 137-138）
 * - 问题：配置文件解析失败属于用户配置问题，使用了 ACL_LOG_INNER_ERROR（内部错误）
 * - 建议：使用 ReportInputError + INVALID_FILE_MSG (EH0004) 或 INVALID_PATH_MSG (EH0003)
 * 
 * 【问题5】dump 未初始化应使用用户错误码（Line 129-130, 172-173）
 * - 问题：aclmdlSetDump/aclmdlFinalizeDump 在未初始化时调用属于用户 API 调用序列错误
 * - 建议：使用 ReportInputError + INVALID_PARAM_MSG (EH0001) 或类似用户错误码
 * 
 * 【问题6】用户配置错误应使用用户错误码（Line 62, 153）
 * - 问题：Adx::ADUMP_INPUT_FAILED 表示用户配置失败，但使用 ACL_LOG_INNER_ERROR（内部错误）
 * - 建议：使用 ReportInputError + INVALID_FILE_MSG (EH0004) 或 INVALID_PARAM_MSG (EH0001)
 * 
 * 【问题7】驱动接口调用使用错误宏（Line 48, 110, 186）
 * - 问题：AdxDataDumpServerInit/AdxDataDumpServerUnInit 是底层驱动接口，不应使用 ACL_LOG_INNER_ERROR/ACL_LOG_CALL_ERROR
 * - 建议：根据 runtime-errmsg-rectification skill 规则(d)，驱动接口应使用 RT_LOG() 打印日志
 * - 注意：AdxDataDumpServerInit/AdxDataDumpServerUnInit 可能是 adx 模块的接口，需确认是否属于驱动接口
 * 
 * 【问题8】日志描述缺少动词（Line 48, 62, 75-76, 84-85, 110, 137-138, 153, 179, 186）
 * - 问题：多处日志使用不完整动词，如 "dump server run failed" 应为 "Failed to run dump server"
 * - 建议：内部日志使用 "Failed to..." 句式，使用完整动词（initialize/parse/configure等）
 * 
 * 【问题9】内部错误上报位置问题（Line 48, 110）
 * - 问题：AdxDataDumpServerInit 失败是内部错误源头，应作为第一现场打印日志并上报
 * - 建议：确认是否需要上报内部错误，如果是则使用 ACL_LOG_INNER_ERROR，否则仅打印日志
 * 
 * 三、符合规范的地方
 * 
 * 【正确1】空指针检查使用正确宏（Line 133）
 * - ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dumpCfgPath) 正确上报用户错误 EH0008
 * - 这是唯一符合整改规范的地方
 * 
 * 四、整改优先级建议
 * 
 * 1. 高优先级：用户错误应上报结构化错误（问题1-6）
 * 2. 中优先级：驱动接口调用规范（问题7）
 * 3. 低优先级：日志描述格式优化（问题8）
 * 
 * 五、整改注意事项
 * 
 * 1. 不修改返回值（保持原有 aclError）
 * 2. 不修改日志级别（ERROR保持ERROR）
 * 3. 不修改业务逻辑（仅整改错误上报方式）
 * 4. ACL 使用 EH 系列错误码，Runtime 使用 EE 系列错误码，需区分
 * 5. 需确认 AdxDataDumpServerInit/AdxDataDumpServerUnInit 是否属于驱动接口
 * 6. 需确认 ACL 是否有内部错误码规范（类似 Runtime 的 EE9000 系列）
 * 
 * 六、相关参考文件
 * 
 * 1. src/dfx/error_manager/error_code.json — ACL 错误码定义（EH0001-EH0013）
 * 2. src/dfx/error_manager/error_manager.h — 错误上报宏定义
 * 3. src/acl/common/log_inner.h — ACL 错误码常量定义和上报接口
 * 4. .claude/skills/runtime-errmsg-rectification/SKILL.md — 整改规范文档
 */

#include "dump.h"

#include <mutex>
#include <sstream>
#include <set>

#include "mmpa/mmpa_api.h"
#include "adx_datadump_server.h"
#include "adump_pub.h"

#include "common/json_parser.h"
#include "common/error_codes_inner.h"

#include "common/log_inner.h"
#include "utils/string_utils.h"
#include "aclrt_impl/acl_rt_impl_base.h"
#include "acl_rt_impl.h"

namespace {
    bool aclmdlInitDumpFlag = false;
    std::mutex aclDumpMutex;
    constexpr int32_t ADX_ERROR_NONE = 0;
}

namespace acl {
    AclDump &AclDump::GetInstance()
    {
        static AclDump aclDumpProc;
        return aclDumpProc;
    }

    aclError AclDump::HandleDumpCommand(const char *configStr, size_t size, const char *configPath)
    {
        ACL_LOG_INFO("start to execute HandleDumpCommand.");

        int32_t adxRet = AdxDataDumpServerInit();
        if (adxRet != ADX_ERROR_NONE) {
            // [整改] 问题7+9: 驱动接口调用应确认是否使用RT_LOG()；内部错误第一现场应考虑是否上报
            ACL_LOG_INNER_ERROR("[AdxDataDumpServer][Init]dump server run failed, adx errorCode = %d", adxRet);
            return ACL_ERROR_INTERNAL_ERROR;
        }
        acl::AclDump::GetInstance().SetAdxInitFromAclInitFlag(true);

        // base dump
        Adx::DumpConfigInfo configInfo;
        configInfo.dumpConfigPath = configPath;
        configInfo.dumpConfigData = configStr;
        configInfo.dumpConfigSize = size;
        adxRet = Adx::AdumpSetDumpConfig(configInfo);
        if (adxRet != ADX_ERROR_NONE) {
            // [整改] 问题1+6: 用户配置错误(ADUMP_INPUT_FAILED)应上报结构化错误，使用ReportInputError+EH0001/EH0004
            auto ret =
                (adxRet == Adx::ADUMP_INPUT_FAILED) ? ACL_ERROR_INVALID_DUMP_CONFIG : ACL_ERROR_INTERNAL_ERROR;
            ACL_LOG_INNER_ERROR("[Set][Dump]set dump config failed, adx errorCode = %d", adxRet);
            return ret;
        }

        return ACL_SUCCESS;
    }

    aclError AclDump::HandleDumpConfig(const char_t *const configPath)
    {
        ACL_LOG_INFO("start to execute HandleDumpConfig.");
        std::string configStr;
        aclError ret = acl::JsonParser::GetConfigStrFromFile(configPath, configStr);
        if (ret != ACL_SUCCESS) {
            // [整改] 问题1+4+8: 配置文件解析失败属于用户错误，应上报结构化错误；日志格式应改为"Failed to..."
            ACL_LOG_INNER_ERROR("Get config string from file[%s] failed, errorCode = %d",
                configPath, ret);
            return ret;
        }
        try {
            if (!configStr.empty()) {
                return HandleDumpCommand(configStr.c_str(), configStr.size(), configPath);
            }
        } catch (const nlohmann::json::exception &e) {
            // [整改] 问题1+4+8: 配置文件解析失败属于用户错误，应上报结构化错误；日志格式应改为"Failed to..."
            ACL_LOG_INNER_ERROR("[Convert][DumpConfig]parse json for config failed, exception:%s.",
                e.what());
            return ACL_ERROR_INVALID_DUMP_CONFIG;
        }
        ACL_LOG_INFO("HandleDumpConfig end in HandleDumpConfig.");
        return ACL_SUCCESS;
    }
} // namespace acl

aclError aclmdlInitDumpImpl()
{
    ACL_LOG_INFO("start to execute aclmdlInitDump.");
    if (!acl::GetAclInitFlag()) {
        // [整改] 问题1+2: API调用序列错误(aclInit未执行)属于用户错误，应上报结构化错误，使用ReportInputError+EH0001/EH0009
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlInitDump is not supported because it does not execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (aclmdlInitDumpFlag) {
        // [整改] 问题1+3: 重复初始化属于用户错误，应上报结构化错误，使用ReportInputError+EH0001
        ACL_LOG_INNER_ERROR("[Check][InitDumpFlag]repeatedly initialized dump in aclmdlInitDump, "
            "only initialized once");
        return ACL_ERROR_REPEAT_INITIALIZE;
    }

    const int32_t adxRet = AdxDataDumpServerInit();
    if (adxRet != ADX_ERROR_NONE) {
        // [整改] 问题7+8+9: 驱动接口应确认使用RT_LOG()；日志应改为"Failed to initialize dump server"；内部错误应考虑是否上报
        ACL_LOG_CALL_ERROR("[AdxDataDumpServer][Init]dump server run failed, adx errorCode = %d", adxRet);
        return ACL_ERROR_INTERNAL_ERROR;
    }

    aclmdlInitDumpFlag = true;
    ACL_LOG_INFO("successfully initialized dump in aclmdlInitDump.");
    return ACL_SUCCESS;
}

aclError aclmdlSetDumpImpl(const char *dumpCfgPath)
{
    ACL_LOG_INFO("start to execute aclmdlSetDump.");
    if (!acl::GetAclInitFlag()) {
        // [整改] 问题1+2: API调用序列错误(aclInit未执行)属于用户错误，应上报结构化错误，使用ReportInputError+EH0001/EH0009
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlSetDump is not supported because it does not execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (!aclmdlInitDumpFlag) {
        // [整改] 问题1+5: dump未初始化属于用户API调用序列错误，应上报结构化错误，使用ReportInputError+EH0001/EH0009
        ACL_LOG_INNER_ERROR("[Check][aclmdlInitDumpFlag]dump is not initialized in aclmdlInitDump");
        return ACL_ERROR_DUMP_NOT_RUN;
    }

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dumpCfgPath);  // [正确] 空指针检查正确上报EH0008
    std::string configStr;
    aclError ret = acl::JsonParser::GetConfigStrFromFile(dumpCfgPath, configStr);
    if (ret != ACL_SUCCESS) {
        // [整改] 问题1+4+8: 配置文件解析失败属于用户错误，应上报结构化错误；日志格式应改为"Failed to..."
        ACL_LOG_INNER_ERROR("Get config string from file[%s] failed, errorCode = %d",
            dumpCfgPath, ret);
        return ret;
    }

    // base dump
    if (!configStr.empty()) {
        ACL_LOG_INFO("Start to set dump.");
        Adx::DumpConfigInfo configInfo;
        configInfo.dumpConfigPath = dumpCfgPath;
        configInfo.dumpConfigData = configStr.c_str();
        configInfo.dumpConfigSize = configStr.size();
        const auto adxRet = Adx::AdumpSetDumpConfig(configInfo);
        if (adxRet != ADX_ERROR_NONE) {
            // [整改] 问题1+6+8: 用户配置错误(ADUMP_INPUT_FAILED)应上报结构化错误；日志格式应改为"Failed to set dump config"
            ret =
                (adxRet == Adx::ADUMP_INPUT_FAILED) ? ACL_ERROR_INVALID_DUMP_CONFIG : ACL_ERROR_INTERNAL_ERROR;
            ACL_LOG_INNER_ERROR("[Set][Dump]set dump config failed, adx errorCode = %d", adxRet);
            return ret;
        }
    }
    ACL_LOG_INFO("set dump config successfully.");
    return ACL_SUCCESS;
}

aclError aclmdlFinalizeDumpImpl()
{
    ACL_LOG_INFO("start to execute aclmdlFinalizeDump.");
    if (!acl::GetAclInitFlag()) {
        // [整改] 问题1+2: API调用序列错误(aclInit未执行)属于用户错误，应上报结构化错误，使用ReportInputError+EH0001/EH0009
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlFinalizeDump is not supported because it does not "
            "execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (!aclmdlInitDumpFlag) {
        // [整改] 问题1+5: dump未初始化属于用户API调用序列错误，应上报结构化错误，使用ReportInputError+EH0001/EH0009
        ACL_LOG_INNER_ERROR("[Check][aclmdlInitDumpFlag]dump is not initialized in aclmdlInitDump");
        return ACL_ERROR_DUMP_NOT_RUN;
    }

    // close adump opened
    int32_t adxRet = Adx::AdumpUnSetDump();
    if (adxRet != ADX_ERROR_NONE) {
        // [整改] 问题1+8: 内部错误应评估是否需要上报结构化错误；日志格式应改为"Failed to unset dump"
        ACL_LOG_INNER_ERROR("[Set][Dump]set dump off failed, adx errorCode = %d", adxRet);
        return ACL_ERROR_INTERNAL_ERROR;
    }

    // close dump server
    adxRet = AdxDataDumpServerUnInit();
    if (adxRet != ADX_ERROR_NONE) {
        // [整改] 问题7+8: 驱动接口应确认使用RT_LOG()；日志格式应改为"Failed to uninitialize dump server"
        ACL_LOG_CALL_ERROR("[AdxDataDumpServer][UnInit]generate dump file failed in disk, adx errorCode = %d", adxRet);
        return ACL_ERROR_INTERNAL_ERROR;
    }

    aclmdlInitDumpFlag = false;
    ACL_LOG_INFO("successfully execute aclmdlFinalizeDump, the dump task completed!");
    return ACL_SUCCESS;
}
