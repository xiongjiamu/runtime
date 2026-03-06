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
 * @file msnpureport_options_stub.c
 * @brief Stub implementations for msnpureport_options unit tests.
 *        Only external symbols referenced by msnpureport_options.c are stubbed here.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include "msnpureport_common.h"
#include "msnpureport_utils.h"
#include "msnpureport_print.h"
#include "msnpureport_config.h"
#include "msnpureport_level.h"
#include "log_level.h"
#include "log_error_code.h"

/* --------------------------------------------------------
 * msnpureport_utils stubs
 * -------------------------------------------------------- */

bool MsnIsDockerEnv(void)
{
    return false;
}

bool MsnIsPoolEnv(void)
{
    return false;
}

int32_t MsnCheckDeviceId(uint32_t deviceId)
{
    (void)deviceId;
    return EN_OK;
}

int32_t MsnGetDevIDs(uint32_t *devNum, uint32_t *idArray, uint32_t length)
{
    (void)idArray;
    (void)length;
    if (devNum != NULL) {
        *devNum = 0;
    }
    return EN_OK;
}

int32_t MsnGetDevMasterId(uint32_t devLogicId, uint32_t *phyId, int64_t *devMasterId)
{
    (void)devLogicId;
    if (phyId != NULL) { *phyId = 0; }
    if (devMasterId != NULL) { *devMasterId = 0; }
    return EN_OK;
}

void MsnToUpper(char *str, uint32_t len)
{
    if (str == NULL) {
        return;
    }
    for (uint32_t i = 0; i < len && str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

void *MsnMalloc(size_t size)
{
    return malloc(size);  /* NOLINT */
}

void MsnFree(void *buffer)
{
    free(buffer);  /* NOLINT */
}

/* --------------------------------------------------------
 * msnpureport_print stubs
 * -------------------------------------------------------- */

static int32_t g_printMode = PRINT_STDOUT;
static int32_t g_logLevel  = LOG_INFO;

const char *MsnpuGetLocalTimeForLog(void)
{
    return "";
}

void MsnSetLogPrintMode(int32_t mode)
{
    g_printMode = mode;
}

int32_t MsnGetLogPrintMode(void)
{
    return g_printMode;
}

void MsnPrintSetLogLevel(int32_t level)
{
    g_logLevel = level;
}

int32_t MsnPrintGetLogLevel(void)
{
    return g_logLevel;
}

/* --------------------------------------------------------
 * msnpureport_config stub
 * -------------------------------------------------------- */

int32_t MsnConfig(const ArgInfo *argInfo)
{
    (void)argInfo;
    return EN_OK;
}

/* --------------------------------------------------------
 * msnpureport_report stub (referenced by msnpureport_options.c)
 * -------------------------------------------------------- */

int32_t MsnReport(ArgInfo *argInfo)
{
    (void)argInfo;
    return EN_OK;
}

/* --------------------------------------------------------
 * msnpureport_level stubs
 * -------------------------------------------------------- */

/* Returns NULL to simulate "module not found" in most tests.
 * Individual tests that need a valid module can override via mockcpp. */
const ModuleInfo *GetModuleInfoByName(const char *name)
{
    (void)name;
    return NULL;
}

/* Returns a valid level (LOG_INFO = 6) so MsnCheckLevelStr passes for global/event.
 * Tests that exercise module-level parsing should use mockcpp to override. */
int32_t GetLevelIdByName(const char *name)
{
    (void)name;
    return LOG_INFO;  /* valid level */
}

/* --------------------------------------------------------
 * log_common stubs (LogStrToInt, LogStrlen)
 * -------------------------------------------------------- */

/* Simple decimal-only parser; sufficient for UT purposes. */
int32_t LogStrToInt(const char *str, int64_t *value)
{
    if (str == NULL || value == NULL) {
        return -1; /* LOG_SUCCESS == 0, any non-zero is failure */
    }
    char *endptr = NULL;
    long long tmp = strtoll(str, &endptr, 10);
    if (endptr == str || *endptr != '\0') {
        return -1;
    }
    *value = (int64_t)tmp;
    return 0; /* LOG_SUCCESS */
}

uint32_t LogStrlen(const char *str)
{
    if (str == NULL) {
        return 0;
    }
    return (uint32_t)strlen(str);
}

/* --------------------------------------------------------
 * mmpa stubs (getopt-related)
 * -------------------------------------------------------- */

/* In UT we call HandleLogLevelCmd directly, bypassing mmGetOptLong/mmGetOptArg.
 * These stubs satisfy the linker in case other translation units reference them. */
static const char *g_stubOptArg = "info";

const char *mmGetOptArg(void)
{
    return g_stubOptArg;
}

void MsnpureportStubSetOptArg(const char *arg)
{
    g_stubOptArg = arg;
}
