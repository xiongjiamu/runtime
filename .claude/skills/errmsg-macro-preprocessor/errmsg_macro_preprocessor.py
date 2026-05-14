#!/usr/bin/env python3
"""
ErrMsg Macro Preprocessor for CANN Runtime

输出：
1. ErrMsg上报宏列表（是否预置错误码、内部/外部）
2. 每个宏的完整展开链
3. 调用点列表：
   - 宏维度汇总（文件不同，宏相同）
   - 文件维度汇总（文件相同，宏不同）
   - 每个调用点的实际生效错误码
"""

import argparse
import json
import re
import sys
from collections import defaultdict
from dataclasses import dataclass, field
from datetime import datetime
from pathlib import Path

SCRIPT_DIR = Path(__file__).parent.resolve()
PROJECT_ROOT = SCRIPT_DIR.parent.parent.parent
ERROR_CODE_JSON = PROJECT_ROOT / "src/dfx/error_manager/error_code.json"

EXCLUDE_DIRS = ["tests", "ut", "stub", "acl"]
EXCLUDE_PATTERNS = ["#define", "##__VA_ARGS__"]

INTERNAL_ERROR_PATTERN = re.compile(r"^[A-Z]{2}9999$|^EE8888$|^E[0-9]9999$")
EXTERNAL_ERROR_PATTERN = re.compile(r"^[EW][A-Z0-9][0-9]{4}$")

RT_LOG_LEVEL_TO_ERR_MSG = {"RT_LOG_ERROR": "EE9999", "RT_LOG_WARNING": "WE9999"}

RT_MODULE_TYPE_TO_ERR_MSG = {
    "ERR_MODULE_AICPU": "E39999", "ERR_MODULE_DRV": "EL9999", "ERR_MODULE_HCCL": "EI9999",
    "ERR_MODULE_GE": "EE9999", "ERR_MODULE_PROFILE": "EK9999", "ERR_MODULE_TBE": "EZ9999",
    "ERR_MODULE_SYSTEM": "EE9999", "ERR_MODULE_RTS": "EE9999", "ERR_MODULE_FE": "E29999",
    "ERR_MODULE_AICPU_TIMEOUT": "E30008", "ERR_MODULE_INVALID_ARGUMENT": "EE1001",
}

ERROR_CODE_CONSTANTS = {
    "RT_INVALID_ARGUMENT_ERROR": "EE1001", "RT_INNER_ERROR": "EE9999", "RT_DRV_INNER_ERROR": "EL9999",
    "RT_NPU_COMMON_INNER_ERROR": "EZ9999", "RT_FE_INNER_ERROR": "E29999", "RT_AICPU_INNER_ERROR": "E39999",
    "RT_HCCL_INNER_ERROR": "EI9999", "RT_GE_INNER_ERROR": "EE8888", "RT_PROFILE_INNER_ERROR": "EK9999",
    "RT_STREAM_SYNC_TIMEOUT_INNER_ERROR": "EE1002", "RT_TBE_INNER_ERROR": "EZ9999", "RT_SYSTEM_INNER_ERROR": "EE9999",
    "RT_AICPU_TIMEOUT_ERROR": "E30008", "RT_TSD_SUBPROCESS_NUM_EXCEED_THE_LIMIT_ERROR": "E30003",
    "RT_TSD_SUBPROCESS_BINARY_FILE_DAMAGED": "E30004", "RT_TSD_DEVICE_DISCONNECTED": "E30005",
    "RT_TSD_DRV_HDC_SEND_FILE_FAILED_ERROR": "E30006", "RT_TSD_ADD_AICPUSD_TO_CGROUP_FAILED": "E30007",
    "RT_INNER_WARNING": "WE9999", "RT_ERROR_MEMORY_ALLOCATION": "EE9999",
}

RT_ERROR_CODE_TO_ERR_MSG = {
    "RT_ERROR_INVALID_VALUE": "EE1001", "RT_ERROR_CONTEXT_NULL": "EE1001", 
    "RT_ERROR_FEATURE_NOT_SUPPORT": "EE1001", "RT_ERROR_STREAM_SYNC_TIMEOUT": "EE1002",
    "RT_ERROR_MEMORY_ALLOCATION": "EE9999",
}

MACRO_INFO = {
    "REPORT_INNER_ERR_MSG": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "内部", "expansion_chain": ["REPORT_INNER_ERR_MSG(error_code, format, ...)", "→ error_message::ReportInnerErrMsg(error_code, format, ...)", "→ ErrorManager::ReportInterErrMessage(error_code, message)"]},
    "REPORT_PREDEFINED_ERR_MSG": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["REPORT_PREDEFINED_ERR_MSG(error_code, ...)", "→ error_message::ReportPredefinedErrMsg(error_code, ...)"]},
    "REPORT_USER_DEFINED_ERR_MSG": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["REPORT_USER_DEFINED_ERR_MSG(error_code, format, ...)", "→ error_message::ReportUserDefinedErrMsg(error_code, format, ...)"]},
    "REPORT_INNER_ERROR": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "内部", "expansion_chain": ["REPORT_INNER_ERROR(error_code, format, ...)", "→ error_message::ReportInnerError(...)", "→ ErrorManager::ReportInterErrMessage(error_code, message)"]},
    "REPORT_CALL_ERROR": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "内部", "expansion_chain": ["REPORT_CALL_ERROR(error_code, format, ...)", "→ REPORT_INNER_ERROR(error_code, format)", "→ ErrorManager::ReportInterErrMessage(error_code, message)"]},
    "REPORT_INPUT_ERROR": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["REPORT_INPUT_ERROR(error_code, key, value)", "→ ErrorManager::ATCReportErrMessage(error_code, key, value)"]},
    "REPORT_ENV_ERROR": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["REPORT_ENV_ERROR(error_code, key, value)", "→ ErrorManager::ATCReportErrMessage(error_code, key, value)"]},
    "RT_LOG_INNER_MSG": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999, RT_LOG_WARNING→WE9999", "internal_or_external": "内部", "expansion_chain": ["RT_LOG_INNER_MSG(level, format, ...)", "→ RT_LOG(level, format)", "→ REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[level])", "→ ErrorManager::ReportInterErrMessage(RT_LOG_LEVEL_TO_ERR_MSG[level])"], "dynamic_mapping": RT_LOG_LEVEL_TO_ERR_MSG, "dynamic_param_index": 0},
    "RT_LOG_CALL_MSG": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_GE→EE9999, ERR_MODULE_DRV→EL9999, ERR_MODULE_HCCL→EI9999, ERR_MODULE_AICPU→E39999, ERR_MODULE_FE→E29999, ERR_MODULE_PROFILE→EK9999, ERR_MODULE_TBE→EZ9999", "internal_or_external": "内部", "expansion_chain": ["RT_LOG_CALL_MSG(module_type, format, ...)", "→ RT_LOG(RT_LOG_ERROR, format)", "→ REPORT_CALL_ERROR(RT_MODULE_TYPE_TO_ERR_MSG[module_type])", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[module_type])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "RT_LOG_OUTER_MSG": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["RT_LOG_OUTER_MSG(error_code, format, ...)", "→ RT_LOG(RT_LOG_ERROR, format)", "→ ReportErrMsg(error_code)", "→ ErrorManager::ATCReportErrMessage(error_code)"]},
    "RT_LOG_OUTER_MSG_IMPL": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["RT_LOG_OUTER_MSG_IMPL(error_code, ...)", "→ ErrorCodeProcess(error_code)", "→ ErrorManager::ATCReportErrMessage(error_code)"]},
    "RT_LOG_OUTER_MSG_WITH_FUNC": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["RT_LOG_OUTER_MSG_WITH_FUNC(error_code, func, param)", "→ RT_LOG_OUTER_MSG_IMPL(error_code)", "→ ErrorManager::ATCReportErrMessage(error_code)"]},
    "RT_LOG_OUTER_MSG_INVALID_PARAM": {"error_code_type": "preset", "preset_error_code": "EE1003", "internal_or_external": "外部", "expansion_chain": ["RT_LOG_OUTER_MSG_INVALID_PARAM(param)", "→ RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003)", "→ ErrorManager::ATCReportErrMessage(EE1003)"]},
    "ZERO_RETURN_AND_MSG_OUTER": {"error_code_type": "preset", "preset_error_code": "EE1003", "internal_or_external": "外部", "expansion_chain": ["ZERO_RETURN_AND_MSG_OUTER(PARAM)", "→ COND_RETURN_AND_MSG_OUTER_WITH_PARAM(PARAM==0U)", "→ RT_LOG_OUTER_MSG_INVALID_PARAM(PARAM)", "→ ErrorManager::ATCReportErrMessage(EE1003)"]},
    "ZERO_RETURN_MSG": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_GE→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["ZERO_RETURN_MSG(PARAM)", "→ COND_RETURN_CALL_MSG_(CALL)", "→ RT_LOG_CALL_MSG(ERR_MODULE_GE)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "ZERO_RETURN_MSG_OUTER": {"error_code_type": "preset", "preset_error_code": "EE1001", "internal_or_external": "外部", "expansion_chain": ["ZERO_RETURN_MSG_OUTER(PARAM)", "→ COND_RETURN_MSG_(OUTER)", "→ RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR)", "→ ErrorManager::ATCReportErrMessage(EE1001)"]},
    "COND_RETURN_AND_MSG_OUTER_WITH_PARAM": {"error_code_type": "preset", "preset_error_code": "EE1003", "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_AND_MSG_OUTER_WITH_PARAM(COND, param)", "→ RT_LOG_OUTER_MSG_INVALID_PARAM(param)", "→ ErrorManager::ATCReportErrMessage(EE1003)"]},
    "COND_RETURN_AND_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_RETURN_AND_MSG_INNER(COND, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_RETURN_OUT_ERROR_MSG_CALL": {"error_code_type": "preset", "preset_error_code": "EE1001", "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_OUT_ERROR_MSG_CALL(COND, format)", "→ RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR)", "→ ErrorManager::ATCReportErrMessage(EE1001)"]},
    "NULL_PTR_RETURN_MSG_OUTER": {"error_code_type": "preset", "preset_error_code": "EE1004", "internal_or_external": "外部", "expansion_chain": ["NULL_PTR_RETURN_MSG_OUTER(PTR)", "→ RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004)", "→ ErrorManager::ATCReportErrMessage(EE1004)"]},
    "NULL_STREAM_PTR_RETURN_MSG": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["NULL_STREAM_PTR_RETURN_MSG(STREAM)", "→ NULL_PTR_RETURN_MSG(STREAM)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "RT_LOG_INNER_DETAIL_MSG": {"error_code_type": "input", "error_code_param_index": 0, "internal_or_external": "外部", "expansion_chain": ["RT_LOG_INNER_DETAIL_MSG(errCode)", "→ ErrorMessageUtils::RuntimeErrorMessage(errCode)", "→ REPORT_ENV_ERROR(errCode)", "→ ErrorManager::ATCReportErrMessage(errCode)"]},
    "COND_RETURN_ERROR_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_RETURN_ERROR_MSG_INNER(COND, ERRCODE, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "ERROR_RETURN_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["ERROR_RETURN_MSG_INNER(ERRCODE, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "NULL_PTR_RETURN_MSG": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["NULL_PTR_RETURN_MSG(PARAM)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_GOTO_MSG_OUTER": {"error_code_type": "input", "error_code_param_index": 3, "internal_or_external": "外部", "expansion_chain": ["COND_GOTO_MSG_OUTER(COND, LABEL, ERROR, RTERRCODE, ERRCODE)", "→ RT_LOG_OUTER_MSG_IMPL(ERRCODE)", "→ ErrorManager::ATCReportErrMessage(ERRCODE)"]},
    "NULL_PTR_PROC_RETURN_ERROR_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["NULL_PTR_PROC_RETURN_ERROR_MSG_INNER(PTR, ERR, PROC)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_PROC_RETURN_ERROR_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_PROC_RETURN_ERROR_MSG_INNER(COND, ERRCODE, PROC, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "ERROR_PROC_RETURN_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["ERROR_PROC_RETURN_MSG_INNER(ERRCODE, PROC, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "ERROR_GOTO_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "ERROR_PROC_GOTO_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["ERROR_PROC_GOTO_MSG_INNER(ERRCODE, LABEL, PROC, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_PROC_GOTO_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_PROC_GOTO_MSG_INNER(COND, LABEL, PROC, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(COND, LABEL, ERROR, ERRCODE, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "NULL_PTR_GOTO_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["NULL_PTR_GOTO_MSG_INNER(PTR, LABEL, ERROR, ERRCODE)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_PROC_RETURN_AND_MSG_OUTER": {"error_code_type": "input", "error_code_param_index": 2, "internal_or_external": "外部", "expansion_chain": ["COND_PROC_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE, PROC)", "→ RT_LOG_OUTER_MSG_IMPL(ERRCODE)", "→ ErrorManager::ATCReportErrMessage(ERRCODE)"]},
    "COND_RETURN_EXT_ERRCODE_AND_MSG_INNER": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_LOG_ERROR→EE9999", "preset_mapping_fixed": True, "internal_or_external": "内部", "expansion_chain": ["COND_RETURN_EXT_ERRCODE_AND_MSG_INNER(COND, format)", "→ RT_LOG_INNER_MSG(RT_LOG_ERROR, format)", "→ ErrorManager::ReportInterErrMessage(EE9999)"]},
    "COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER": {"error_code_type": "input", "error_code_param_index": 2, "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE)", "→ RT_LOG_OUTER_MSG_IMPL(ERRCODE)", "→ ErrorManager::ATCReportErrMessage(ERRCODE)"]},
    "COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM": {"error_code_type": "preset", "preset_error_code": "EE1003", "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM(COND, param)", "→ RT_LOG_OUTER_MSG_INVALID_PARAM(param)", "→ ErrorManager::ATCReportErrMessage(EE1003)"]},
    "COND_RETURN_EXT_WARNCODE_AND_MSG_OUTER": {"error_code_type": "input", "error_code_param_index": 2, "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_EXT_WARNCODE_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE)", "→ RT_LOG_OUTER_MSG_IMPL(ERRCODE)", "→ ErrorManager::ATCReportErrMessage(ERRCODE)"]},
    "PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE": {"error_code_type": "preset", "preset_error_code": "EE1004", "internal_or_external": "外部", "expansion_chain": ["PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(PTR, RET_CODE)", "→ RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004)", "→ ErrorManager::ATCReportErrMessage(EE1004)"]},
    "NULL_PTR_PROC_RETURN_ERROR_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["NULL_PTR_PROC_RETURN_ERROR_MSG_CALL(MODULE_TYPE, PTR, ERR, PROC)", "→ RT_LOG_CALL_MSG(MODULE_TYPE)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_PROC_RETURN_ERROR_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["COND_PROC_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, PROC, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "ERROR_GOTO_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "ERROR_PROC_GOTO_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["ERROR_PROC_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, PROC, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_PROC_GOTO_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["COND_PROC_GOTO_MSG_CALL(MODULE_TYPE, COND, LABEL, PROC, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_RETURN_ERROR_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["COND_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(MODULE_TYPE, COND, LABEL, ERROR, ERRCODE, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "NULL_PTR_GOTO_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["NULL_PTR_GOTO_MSG_CALL(MODULE_TYPE, PTR, LABEL, ERROR, ERRCODE)", "→ RT_LOG_CALL_MSG(MODULE_TYPE)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "ERROR_RETURN_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["ERROR_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "ERROR_PROC_RETURN_MSG_CALL": {"error_code_type": "preset_mapping", "preset_mapping_content": "ERR_MODULE_xxx→Exxxxx", "internal_or_external": "内部", "expansion_chain": ["ERROR_PROC_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, PROC, format)", "→ RT_LOG_CALL_MSG(MODULE_TYPE, format)", "→ ErrorManager::ReportInterErrMessage(RT_MODULE_TYPE_TO_ERR_MSG[MODULE_TYPE])"], "dynamic_mapping": RT_MODULE_TYPE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_PROC_RETURN_OUT_ERROR_MSG_CALL": {"error_code_type": "preset", "preset_error_code": "EE1001", "internal_or_external": "外部", "expansion_chain": ["COND_PROC_RETURN_OUT_ERROR_MSG_CALL(COND, ERRCODE, PROC, format)", "→ RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR, format)", "→ ErrorManager::ATCReportErrMessage(EE1001)"]},
    "REPORT_FUNC_ERROR_REASON": {"error_code_type": "preset_mapping", "preset_mapping_content": "RT_ERROR_INVALID_VALUE→EE1001, RT_ERROR_CONTEXT_NULL→EE1001, RT_ERROR_FEATURE_NOT_SUPPORT→EE1001, RT_ERROR_STREAM_SYNC_TIMEOUT→EE1002, default→EE9999", "internal_or_external": "内部/外部", "expansion_chain": ["REPORT_FUNC_ERROR_REASON(rtErrCode, funcName)", "→ ErrorMessageUtils::FuncErrorReason(rtErrCode)", "→ RT_LOG_OUTER_MSG或RT_LOG_CALL_MSG", "→ ErrorManager::ReportInterErrMessage或ATCReportErrMessage"], "dynamic_mapping": RT_ERROR_CODE_TO_ERR_MSG, "dynamic_param_index": 0},
    "COND_RETURN_AND_MSG_OUTER": {"error_code_type": "input", "error_code_param_index": 2, "internal_or_external": "外部", "expansion_chain": ["COND_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE)", "→ RT_LOG_OUTER_MSG_IMPL(ERRCODE)", "→ ErrorManager::ATCReportErrMessage(ERRCODE)"]},
    "COND_RETURN_WITH_EXT_ERRCODE": {"error_code_type": "preset", "preset_error_code": "EE1001/EE9999", "internal_or_external": "内部/外部", "expansion_chain": ["COND_RETURN_WITH_EXT_ERRCODE(COND, ERRCODE, format)", "→ if ERRCODE==RT_ERROR_INVALID_VALUE: RT_LOG_OUTER_MSG(RT_INVALID_ARGUMENT_ERROR)→EE1001", "→ else: RT_LOG_INNER_MSG(RT_LOG_ERROR)→EE9999"]},
}

TARGET_MACRO_NAMES = set(MACRO_INFO.keys())

@dataclass
class CallSite:
    file: str
    line: int
    macro_name: str
    raw_call: str
    arguments: list = field(default_factory=list)
    actual_error_code: str = ""
    error_code_source: str = ""

class ErrorCodeClassifier:
    def __init__(self, json_path: Path):
        self.predefined_codes = set()
        if json_path.exists():
            with open(json_path, 'r') as f:
                data = json.load(f)
            for item in data.get("error_info_list", []):
                code = item.get("ErrCode", "")
                if code: self.predefined_codes.add(code)

class CallSiteScanner:
    def __init__(self):
        self.call_sites = defaultdict(list)

    def scan_paths(self, paths: list) -> dict:
        patterns = {name: re.compile(r'\b' + re.escape(name) + r'\s*\(', re.MULTILINE) for name in TARGET_MACRO_NAMES}
        for path_str in paths:
            path = Path(path_str)
            if not path.exists(): continue
            if path.is_file(): self._scan_file(path, patterns)
            elif path.is_dir(): self._scan_dir(path, patterns)
        return dict(self.call_sites)

    def _scan_dir(self, dir_path: Path, patterns: dict):
        for ext in ('*.cpp', '*.c', '*.cc', '*.hpp', '*.h'):
            for fp in dir_path.rglob(ext):
                if any(excl in str(fp) for excl in EXCLUDE_DIRS): continue
                self._scan_file(fp, patterns)

    def _scan_file(self, filepath: Path, patterns: dict):
        try:
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f: lines = f.readlines()
        except: return
        rel = str(filepath.relative_to(PROJECT_ROOT)) if filepath.is_relative_to(PROJECT_ROOT) else str(filepath)
        for ln, line in enumerate(lines, 1):
            if any(p in line for p in EXCLUDE_PATTERNS): continue
            stripped = line.strip()
            if stripped.endswith('\\'): continue
            clean = line[:line.find('//')] if '//' in line else line
            for name, pat in patterns.items():
                for m in pat.finditer(clean):
                    raw_full = clean[m.start():].strip()
                    if self._needs_more_lines(raw_full):
                        for next_ln in range(ln, min(ln + 10, len(lines))):
                            next_clean = lines[next_ln][:lines[next_ln].find('//')] if '//' in lines[next_ln] else lines[next_ln]
                            raw_full += ' ' + next_clean.strip()
                            if not self._needs_more_lines(raw_full): break
                    raw_display = raw_full[:80]
                    args = self._extract_args(raw_full)
                    code, src = self._determine_error_code(name, args)
                    self.call_sites[name].append(CallSite(file=rel, line=ln, macro_name=name, raw_call=raw_display, arguments=args[:5], actual_error_code=code, error_code_source=src))

    def _needs_more_lines(self, raw: str) -> bool:
        if '(' not in raw: return True
        depth = 0
        in_str = False
        for c in raw:
            if c == '"' and (len(raw) > 0 and raw[raw.index(c)-1] != '\\'): in_str = not in_str
            if not in_str:
                if c == '(': depth += 1
                elif c == ')': depth -= 1
        return depth > 0

    def _extract_args(self, raw: str) -> list:
        if '(' not in raw: return []
        end = raw.rfind(')')
        if end < 0: return []
        args_str = raw[raw.find('(')+1:end]
        args, depth, cur = [], 0, ""
        for c in args_str:
            if c in '({[': depth += 1; cur += c
            elif c in ')}]': depth -= 1; cur += c
            elif c == ',' and depth == 0: args.append(cur.strip()); cur = ""
            else: cur += c
        if cur.strip(): args.append(cur.strip())
        return args

    def _determine_error_code(self, name: str, args: list) -> tuple:
        info = MACRO_INFO.get(name, {})
        ec_type = info.get("error_code_type", "unknown")
        if ec_type == "preset":
            return (info.get("preset_error_code", ""), "preset")
        if ec_type == "preset_mapping":
            mapping = info.get("dynamic_mapping", {})
            idx = info.get("dynamic_param_index", -1)
            if idx >= 0 and len(args) > idx:
                val = args[idx].strip()
                for k, c in mapping.items():
                    if k in val or val == k:
                        return (c, f"preset_mapping:{k}")
            if info.get("preset_mapping_fixed"):
                content = info.get("preset_mapping_content", "")
                if "→" in content:
                    first_mapping = content.split(",")[0].strip()
                    if "→" in first_mapping:
                        code = first_mapping.split("→")[1].strip()
                        key = first_mapping.split("→")[0].strip()
                        return (code, f"preset_mapping:{key}")
            return ("", "preset_mapping:unknown")
        if ec_type == "input":
            idx = info.get("error_code_param_index", 0)
            if len(args) > idx:
                val = args[idx].strip()
                code = self._extract_exxxx(val)
                if code: return (code, f"input")
            return ("", "input:missing")
        return ("", "unknown")

    def _extract_exxxx(self, p: str) -> str:
        p = p.strip()
        if p.startswith('"') and p.endswith('"'):
            c = p[1:-1]
            if EXTERNAL_ERROR_PATTERN.match(c) or INTERNAL_ERROR_PATTERN.match(c): return c
        if EXTERNAL_ERROR_PATTERN.match(p) or INTERNAL_ERROR_PATTERN.match(p): return p
        if p.startswith("ErrorCode::"):
            c = p.replace("ErrorCode::", "")
            if EXTERNAL_ERROR_PATTERN.match(c) or INTERNAL_ERROR_PATTERN.match(c): return c
        for const, c in ERROR_CODE_CONSTANTS.items():
            if const in p: return c
        return ""

class MarkdownReportGenerator:
    def __init__(self, call_sites, classifier):
        self.call_sites = call_sites
        self.classifier = classifier

    def generate(self, out: Path) -> str:
        lines = []
        lines.extend(self._header())
        lines.extend(self._macro_table())
        lines.extend(self._expansion_chains())
        lines.extend(self._by_macro())
        lines.extend(self._by_file())
        lines.extend(self._footer())
        content = '\n'.join(lines)
        with open(out, 'w', encoding='utf-8') as f: f.write(content)
        return content

    def _header(self): return ["# ErrMsg宏分析报告", "", f"> 生成时间: {datetime.now().isoformat()}", ""]

    def _macro_table(self):
        lines = ["## 1. ErrMsg上报宏列表", "", "| 宏名 | 是否预置错误码 | 内部/外部 |", "|---|---|---|"]
        for n, i in sorted(MACRO_INFO.items()):
            t = i.get("error_code_type", "unknown")
            if t == "preset": d = f"预置错误码（{i.get('preset_error_code', '')}）"
            elif t == "preset_mapping": d = f"预置映射规则（{i.get('preset_mapping_content', '')}）"
            elif t == "input": d = f"输入错误码（第{i.get('error_code_param_index',0)+1}个参数需传入Exxxx）"
            else: d = "未知"
            lines.append(f"| `{n}` | {d} | {i.get('internal_or_external','未知')} |")
        lines.extend(["", "---", ""])
        return lines

    def _expansion_chains(self):
        lines = ["## 2. 宏展开链详解", ""]
        sec = 1
        for n, i in sorted(MACRO_INFO.items()):
            lines.append(f"### 2.{sec} `{n}`")
            lines.append("")
            for s in i.get("expansion_chain", []): lines.append(f"- {s}")
            lines.append("")
            sec += 1
        lines.extend(["---", ""])
        return lines

    def _by_macro(self):
        lines = ["## 3. 调用点列表（宏维度汇总）", ""]
        sec = 1
        for n, s in sorted(self.call_sites.items(), key=lambda x: len(x[1]), reverse=True):
            if not s: continue
            lines.append(f"### 3.{sec} `{n}` ({len(s)}次调用)")
            lines.append("")
            lines.append("| 文件 | 行号 | 实际生效错误码 | 错误码来源 | 调用代码 |")
            lines.append("|---|---|---|---|---|")
            for c in s:
                lines.append(f"| {c.file} | {c.line} | {c.actual_error_code or '-'} | {c.error_code_source} | `{c.raw_call[:50]}` |")
            lines.append("")
            sec += 1
        lines.extend(["---", ""])
        return lines

    def _by_file(self):
        lines = ["## 4. 调用点列表（文件维度汇总）", ""]
        file_sites = defaultdict(list)
        for s in self.call_sites.values():
            for c in s: file_sites[c.file].append(c)
        sec = 1
        for fp, s in sorted(file_sites.items(), key=lambda x: len(x[1]), reverse=True):
            if not s: continue
            lines.append(f"### 4.{sec} `{fp}` (共{len(s)}次ErrMsg上报)")
            lines.append("")
            lines.append("| 行号 | 宏名 | 实际生效错误码 | 错误码来源 | 调用代码 |")
            lines.append("|---|---|---|---|---|")
            for c in sorted(s, key=lambda x: x.line):
                lines.append(f"| {c.line} | `{c.macro_name}` | {c.actual_error_code or '-'} | {c.error_code_source} | `{c.raw_call[:50]}` |")
            lines.append("")
            sec += 1
        lines.extend(["---", ""])
        return lines

    def _footer(self): return ["## 5. 附录", "", "| 类型 | 格式 | 说明 |", "|---|---|---|", "| 内部错误 | xx9999 | EE9999, EL9999等 |", "| 外部预定义 | Exxxxx | 定义在error_code.json |", "", "---", f"*报告由 errmsg_macro_preprocessor.py 生成*"]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scan", nargs="+", required=True)
    parser.add_argument("--output", default="errmsg_macro_report.md")
    args = parser.parse_args()
    classifier = ErrorCodeClassifier(ERROR_CODE_JSON)
    scanner = CallSiteScanner()
    call_sites = scanner.scan_paths(args.scan)
    total = sum(len(s) for s in call_sites.values())
    identified = sum(1 for s in call_sites.values() for c in s if c.actual_error_code)
    generator = MarkdownReportGenerator(call_sites, classifier)
    generator.generate(Path(args.output))
    print(f"Report: {args.output}, Total: {total}, Identified: {identified}")
    return 0

if __name__ == "__main__": sys.exit(main())