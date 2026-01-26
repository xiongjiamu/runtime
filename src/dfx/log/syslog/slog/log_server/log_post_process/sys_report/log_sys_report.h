/**
 * @file log_sys_report.h
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

#ifndef LOG_SYS_REPORT_H
#define LOG_SYS_REPORT_H
#include "adcore_api.h"

#ifdef __cplusplus
extern "C" {
#endif
int32_t SysReportInit(void);
int32_t SysReportDestroy(void);
int32_t SysReportProcess(const CommHandle *handle, const void *value, uint32_t len);
#ifdef __cplusplus
}
#endif
#endif