/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef RT_UTEST_STUB_H
#define RT_UTEST_STUB_H

#include <string>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <list>
#include <deque>
#include "runtime/dev.h"
#include "rt_model.h"

#define REPORT_CALL_ERROR REPORT_INNER_ERROR
#define REPORT_INNER_ERROR(error_code, fmt, ...) \
    error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, (error_code), (fmt), ##__VA_ARGS__)
#define REPORT_INPUT_ERROR(error_code, key, value) \
    ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
#define REPORT_ENV_ERROR(error_code, key, value) ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)

namespace error_message {
std::string TrimPath(const std::string& str);
#ifdef __GNUC__
int FormatErrorMessage(char* str_dst, size_t dst_max, const char* format, ...) __attribute__((format(printf, 3, 4)));
#define TRIM_PATH(x) strrchr(x, '/') ? strrchr(x, '/') + 1 : (x)
void ReportInnerError(
    const char_t* file_name, const char_t* func, uint32_t line, const std::string error_code, const char_t* format, ...)
    __attribute__((format(printf, 5, 6)));
#else
int FormatErrorMessage(char* str_dst, size_t dst_max, const char* format, ...);
#define TRIM_PATH(x) strrchr(x, '\\') ? strrchr(x, '\\') + 1 : (x)
void ReportInnerError(const char_t* file_name, const char_t* func, uint32_t line, const std::string error_code,
    const char_t* format, ...);
#endif

struct Context {
    uint64_t work_stream_id;
    std::string first_stage;
    std::string second_stage;
    std::string log_header;
};

struct ErrorItem {
    std::string error_id;
    std::string error_title;
    std::string error_message;
    std::string possible_cause;
    std::string solution;
    // args_map作用于有error_id对应的json文件配置时，填充error_message对象
    std::map<std::string, std::string> args_map;
    std::string report_time;

    friend bool operator==(const ErrorItem& lhs, const ErrorItem& rhs) noexcept
    {
        return (lhs.error_id == rhs.error_id) && (lhs.error_message == rhs.error_message) &&
               (lhs.possible_cause == rhs.possible_cause) && (lhs.solution == rhs.solution);
    }
};
} // namespace error_message

constexpr size_t const LIMIT_PER_MESSAGE = 1024U;

class ErrorManager {
public:
    using ErrorItem = error_message::ErrorItem;
    static ErrorManager& GetInstance();
    void SetStage(const std::string& firstStage, const std::string& secondStage);
    void ATCReportErrMessage(
        std::string error_code, const std::vector<std::string>& key = {}, const std::vector<std::string>& value = {});
    int Init();
    int ReportInterErrMessage(std::string error_code, const std::string& error_msg);
    std::string GetErrorMessage();
    const std::string& GetLogHeader();
    std::vector<ErrorItem> GetRawErrorMessages();
    int32_t SetRawErrorMessages(const std::vector<ErrorItem>& items);
    error_message::Context &GetErrorManagerContext();
    void SetErrorContext(error_message::Context error_context);
private:
    ErrorManager() = default;
    ~ErrorManager() = default;

    ErrorManager(const ErrorManager &) = delete;
    ErrorManager(ErrorManager &&) = delete;
    ErrorManager &operator=(const ErrorManager &)& = delete;
    ErrorManager &operator=(ErrorManager &&)& = delete;
    thread_local static error_message::Context error_context_;
};
#endif