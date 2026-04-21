/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "log_print_syslog.h"
#include "log_system_api.h"
#include <stdio.h>
#include <time.h>
#include <stdarg.h>
#include <string.h>

// 定义日志文件路径
const char* LOG_FILE_PATH = "/var/log/myapp.log";

// 自定义日志函数，模拟 syslog 的行为
void LogPrintSys(int32_t priority, const char* format, ...) {
    FILE* fp = fopen(LOG_FILE_PATH, "a"); // 以追加模式打开
    if (fp == NULL) {
        // 如果连日志文件都打不开，打印到 stderr 防止静默失败
        fprintf(stderr, "Error: Cannot open log file %s\n", LOG_FILE_PATH);
        return;
    }

    // 1. 获取当前时间
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char time_buffer[20];
    strftime(time_buffer, 20, "%Y-%m-%d %H:%M:%S", tm_info);

    // 2. 格式化日志内容
    va_list args;
    va_start(args, format);
    
    // 打印时间戳 + 优先级 + 内容
    fprintf(fp, "[%s] [%d] ", time_buffer, priority);
    vfprintf(fp, format, args); // 支持变长参数
    fprintf(fp, "\n"); // 换行

    va_end(args);

    fclose(fp);
}
