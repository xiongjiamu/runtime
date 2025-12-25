/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "error_manager.h"
using ErrorItem = error_message::ErrorItem;

ErrorManager &ErrorManager::GetInstance() {
  static ErrorManager instance;
  return instance;
}

void ErrorManager::SetStage(const std::string& firstStage, const std::string& secondStage)
{
    error_context_.first_stage = first_stage;
    error_context_.second_stage = second_stage;
}

const std::string& ErrorManager::GetLogHeader()
{
    if ((error_context_.first_stage == "") && (error_context_.second_stage == "")) {
        error_context_.log_header = "";
    } else {
        error_context_.log_header = "[" + error_context_.first_stage + "][" + error_context_.second_stage + "]";
    }
    return error_context_.log_header;
}

int ErrorManager::Init()
{
    return 0;
}

void ErrorManager::ATCReportErrMessage(std::string error_code, const std::vector<std::string> &key,
                                       const std::vector<std::string> &value)
{
    return;
}

std::string ErrorManager::GetErrorMessage()
{
    std::string message = "";
    return message;
}

int ErrorManager::ReportInterErrMessage(std::string error_code, const std::string &error_msg)
{
    return 0;
}

int error_message::FormatErrorMessage(char *str_dst, size_t dst_max, const char *format, ...)
{
    return 1;
}

void error_message::ReportInnerError(const char_t *file_name, const char_t *func, uint32_t line, const std::string error_code,
                      const char_t *format, ...) {
  (void)file_name;
  (void)func;
  (void)line;
  (void)error_code;
  (void)format;
  return;
}

std::vector<ErrorItem> ErrorManager::GetRawErrorMessages()
{
    std::vector<ErrorItem> item{};
    return item;
}

int32_t ErrorManager::SetRawErrorMessages(const std::vector<ErrorItem>& items)
{
    (void)items;
    return 0;
}

thread_local error_message::Context ErrorManager::error_context_ = {0UL, "", "", ""};
error_message::Context &ErrorManager::GetErrorManagerContext()
{
    error_message::Context ctx;
    return ctx;
}

void ErrorManager::SetErrorContext(error_message::Context error_context)
{
    (void)error_context;
    return;
}
