/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "basic_component/message_builder/tsd_message_builder.h"

#include <exception>

#include "inc/process_mode_manager.h"
#include "log.h"

namespace tsd {
namespace {
constexpr uint32_t PER_OS_CHIP_NUM = 4U;
constexpr uint64_t PROCESS_OPEN_MAX_ENV_CNT = 128UL;
constexpr uint64_t PROCESS_OPEN_MAX_EXT_PARAM_CNT = 128UL;
}  // namespace

void TsdMessageBuilder::FillDeviceIds(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx)
{
    msg.set_device_id(ctx.logicDeviceId % PER_OS_CHIP_NUM);
    msg.set_real_device_id(ctx.logicDeviceId);
}

void TsdMessageBuilder::FillLogLevels(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx)
{
    LogLevel * const level = msg.mutable_log_level();
    if (level != nullptr) {
        level->set_log_level(ctx.logLevel);
    }
    CcecpuLogLevel * const ccecpuLogLevel = msg.mutable_ccecpu_log_level();
    if (ccecpuLogLevel != nullptr) {
        ccecpuLogLevel->set_ccecpu_log_level(ctx.ccecpuLogLevel);
    }
    AicpuLogLevel * const aicpuLogLevel = msg.mutable_aicpu_log_level();
    if (aicpuLogLevel != nullptr) {
        aicpuLogLevel->set_aicpu_log_level(ctx.aicpuLogLevel);
    }
}

TSD_StatusT TsdMessageBuilder::FillProcessPid(HDCMessage &msg, const process_sign &procSign)
{
    ProcessSignPid * const signPid = msg.mutable_proc_sign_pid();
    if (signPid == nullptr) {
        TSD_ERROR("mutable proc_sign_pid failed");
        return TSD_INTERNAL_ERROR;
    }
    signPid->set_proc_pid(static_cast<uint32_t>(procSign.tgid));
    return TSD_OK;
}

TSD_StatusT TsdMessageBuilder::FillProcessSign(HDCMessage &msg, const process_sign &procSign)
{
    ProcessSignPid * const signPid = msg.mutable_proc_sign_pid();
    if (signPid == nullptr) {
        TSD_ERROR("mutable proc_sign_pid failed");
        return TSD_INTERNAL_ERROR;
    }
    signPid->set_proc_pid(static_cast<uint32_t>(procSign.tgid));
    const std::string signStr(procSign.sign);
    signPid->set_proc_sign(signStr);
    return TSD_OK;
}

TSD_StatusT TsdMessageBuilder::BuildOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                            const TsdStartStatusInfo &startInfo)
{
    msg.set_rank_size(ctx.rankSize);
    msg.set_start_hccp(startInfo.startHccp_ || ctx.isStartedHccp);
    msg.set_start_cp(startInfo.startCp_);
    msg.set_profiling_mode(static_cast<uint32_t>(ctx.profilingMode));
    FillDeviceIds(msg, ctx);
    FillLogLevels(msg, ctx);
    if (FillProcessSign(msg, ctx.procSign) != TSD_OK) {
        return TSD_INTERNAL_ERROR;
    }
    msg.set_check_code(ctx.packageCheckCode);
    msg.set_extendpkg_check_code(ctx.extendPackageCheckCode);
    msg.set_ascendcpppkg_check_code(ctx.ascendcppPackageCheckCode);
    msg.set_type(HDCMessage::TSD_START_PROC_MSG);
    msg.set_device_mode(ctx.deviceMode);
    msg.set_aicpu_sched_mode(static_cast<uint32_t>(ctx.aicpuSchedMode));
    msg.set_tsdclient_capability_level(ctx.tsdClientCapabilityLevel);
    AscendAicpuPath * const ascendAicpuPath = msg.mutable_ascend_aicpu_path();
    if (ascendAicpuPath == nullptr) {
        TSD_ERROR("mutable ascend aicpu path error");
        return TSD_INTERNAL_ERROR;
    }
    ascendAicpuPath->set_ascend_aicpu_path(ctx.ascendAicpuPath);
    return TSD_OK;
}

TSD_StatusT TsdMessageBuilder::BuildQsOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                              const TsdStartStatusInfo &startInfo)
{
    const TSD_StatusT ret = BuildOpenMsg(msg, ctx, startInfo);
    if (ret != TSD_OK) {
        return ret;
    }
    msg.set_type(HDCMessage::TSD_START_QS_MSG);
    qsInitGroupName * const groupName = msg.mutable_qs_init_group_name();
    if (groupName == nullptr) {
        TSD_ERROR("mutable qs_init_group_name failed");
        return TSD_INTERNAL_ERROR;
    }
    groupName->set_qs_init_group_name(ctx.qsInitGrpName);
    msg.set_sched_policy(ctx.schedPolicy);
    if (!ctx.ascendInstallPath.empty()) {
        msg.set_ascend_install_path(ctx.ascendInstallPath);
    }
    return TSD_OK;
}

TSD_StatusT TsdMessageBuilder::BuildCloseMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx)
{
    FillDeviceIds(msg, ctx);
    msg.set_type(HDCMessage::TSD_CLOSE_PROC_MSG);
    msg.set_rank_size(ctx.rankSize);
    return FillProcessPid(msg, ctx.procSign);
}

TSD_StatusT TsdMessageBuilder::BuildUpdateProfilingMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                                       const uint32_t flag)
{
    FillDeviceIds(msg, ctx);
    msg.set_type(HDCMessage::TSD_UPDATE_PROIFILING_MSG);
    msg.set_profiling_mode(flag);
    msg.set_rank_size(ctx.rankSize);
    return FillProcessPid(msg, ctx.procSign);
}

void TsdMessageBuilder::SetCapabilityMsgType(HDCMessage &msg, const int32_t type)
{
    switch (type) {
        case TSD_CAPABILITY_PIDQOS: {
            msg.set_type(HDCMessage::TSD_GET_PID_QOS);
            break;
        }
        case TSD_CAPABILITY_LEVEL:
        case TSD_CAPABILITY_BUILTIN_UDF:
        case TSD_CAPABILITY_MUTIPLE_HCCP: {
            msg.set_type(HDCMessage::TSD_GET_SUPPORT_CAPABILITY_LEVEL);
            break;
        }
        case TSD_CAPABILITY_OM_INNER_DEC: {
            msg.set_type(HDCMessage::TSD_SUPPORT_OM_INNER_DEC);
            break;
        }
        case TSD_CAPABILITY_ADPROF: {
            msg.set_type(HDCMessage::TSD_GET_SUPPORT_ADPROF);
            break;
        }
        default: {
            break;
        }
    }
}

TSD_StatusT TsdMessageBuilder::BuildCapabilityMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                                  const int32_t type)
{
    SetCapabilityMsgType(msg, type);
    FillDeviceIds(msg, ctx);
    return FillProcessPid(msg, ctx.procSign);
}

bool TsdMessageBuilder::SetSubProcParams(HDCMessage &msg, const ProcOpenArgs *procArgs)
{
    if (procArgs == nullptr) {
        return false;
    }
    if ((procArgs->envCnt > PROCESS_OPEN_MAX_ENV_CNT) || (procArgs->extParamCnt > PROCESS_OPEN_MAX_EXT_PARAM_CNT)) {
        TSD_ERROR("input param error envCnt:%llu, extParamCnt:%llu", procArgs->envCnt, procArgs->extParamCnt);
        return false;
    }
    HelperSubProcess * const subProcessInfo = msg.mutable_helper_sub_proc();
    if (subProcessInfo == nullptr) {
        return false;
    }
    try {
        subProcessInfo->set_process_type(static_cast<uint32_t>(procArgs->procType));
        if ((procArgs->filePath != nullptr) && (procArgs->pathLen != 0)) {
            const std::string filePath(procArgs->filePath, procArgs->pathLen);
            subProcessInfo->set_file_path(filePath);
            TSD_INFO("filePath:%s", filePath.c_str());
        }
        if ((procArgs->procType == TSD_SUB_PROC_BUILTIN_UDF) || (procArgs->procType == TSD_SUB_PROC_UDF)) {
            for (uint64_t index = 0; index < procArgs->envCnt; index++) {
                EnvPara *envParam = subProcessInfo->add_env_list();
                if (envParam == nullptr) {
                    return false;
                }
                const std::string envName(procArgs->envParaList[index].envName, procArgs->envParaList[index].nameLen);
                const std::string envValue(procArgs->envParaList[index].envValue, procArgs->envParaList[index].valueLen);
                TSD_INFO("input envName:%s, envValue:%s", envName.c_str(), envValue.c_str());
                envParam->set_env_name(envName);
                envParam->set_env_value(envValue);
            }
        }
        for (uint64_t index = 0; index < procArgs->extParamCnt; index++) {
            const std::string extParam(procArgs->extParamList[index].paramInfo, procArgs->extParamList[index].paramLen);
            TSD_INFO("cnt:%llu, extra parameters:%s, len:%llu", index, extParam.c_str(),
                     procArgs->extParamList[index].paramLen);
            subProcessInfo->add_ext_param_list(extParam);
        }
    } catch (std::exception &e) {
        TSD_ERROR("input str is invalid reason:%s", e.what());
        return false;
    }
    return true;
}

TSD_StatusT TsdMessageBuilder::BuildSubProcOpenMsg(HDCMessage &msg, const ProcessModeMessageBuildContext &ctx,
                                                   const ProcOpenArgs *procArgs)
{
    if (!SetSubProcParams(msg, procArgs)) {
        TSD_ERROR("input param is error, SetSubProcParams failed");
        return TSD_INTERNAL_ERROR;
    }
    if (!ctx.ascendInstallPath.empty()) {
        msg.set_ascend_install_path(ctx.ascendInstallPath);
        TSD_RUN_INFO("runtimePkgPath:%s", ctx.ascendInstallPath.c_str());
    }
    if ((procArgs != nullptr) && (procArgs->procType == SubProcType::TSD_SUB_PROC_HCCP)) {
        LogLevel * const level = msg.mutable_log_level();
        if (level != nullptr) {
            level->set_log_level(ctx.logLevel);
        }
    }
    msg.set_type(HDCMessage::TSD_OPEN_SUB_PROC);
    FillDeviceIds(msg, ctx);
    return FillProcessSign(msg, ctx.procSign);
}
}  // namespace tsd