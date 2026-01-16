/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "../cmscbb_common/cmscbb_plt_proxy.h"
#include "cmscbb_config.h"
#include "cmscbb_err_def.h"
#include "cmscbb_sdk.h"
#include "../cmscbb_common/cmscbb_common.h"

#if CMSCBB_WITHOUT_SECUREC == 0
#include "securec.h"
#endif

#if CMSCBB_ENABLE_LOG
#ifndef MAX_LOG_STR_LEN
#define MAX_LOG_STR_LEN 2048
#endif
#ifndef CMSCBB_LOG_LEVEL
#define CMSCBB_LOG_LEVEL CMSCBB_LOG_TYPE_ERROR
#endif

CVB_VOID CmscbbLogCallback(CMSCBB_LOG_TYPE logLevel, const CVB_CHAR* filename, CVB_INT line, const CVB_CHAR* function,
    CMSCBB_ERROR_CODE rc, const CVB_CHAR* msg, ...)
{
    if (filename == CVB_NULL || function == CVB_NULL) {
        return;
    }

    if ((CVB_UINT)logLevel <= CMSCBB_LOG_LEVEL) {
        CVB_CHAR* log = CVB_NULL;
        CMSCBB_ERROR_CODE ret = CmscbbMallocWith0((CVB_VOID**)&log, MAX_LOG_STR_LEN);
        if (CVB_FAILED(ret)) {
#if CMSCBB_LOG_FOUNCTION_NAME
            CmscbbLogPrint(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__,
                           CMSCBB_ERR_SYS_MEM_ALLOC, (const CVB_CHAR*)"Allocate memory for log message failed.");
            CmscbbLogPrint(logLevel, filename, line, function, rc, msg);
#else
            CmscbbLogPrint(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, CMSCBB_FUNCTION_NAME,
                           CMSCBB_ERR_SYS_MEM_ALLOC, (const CVB_CHAR*)"Allocate memory for log message failed.");
            CmscbbLogPrint(logLevel, filename, line, CMSCBB_FUNCTION_NAME, rc, msg);
#endif
            return;
        }

        if (msg != CVB_NULL) {
            cvb_va_list vargs;
            CVB_INT nPrinted;

            CMSCBB_VA_START(vargs, msg);
            nPrinted = vsnprintf_s(log, MAX_LOG_STR_LEN, MAX_LOG_STR_LEN - 1, msg, vargs);
            CMSCBB_VA_END(vargs);
            (CVB_VOID)vargs;

            if (nPrinted <= 0) {
#if CMSCBB_LOG_FOUNCTION_NAME
                CmscbbLogPrint(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__,
                               (CMSCBB_ERROR_CODE)ret, (const CVB_CHAR*)"format log message failed.");
                CmscbbLogPrint(logLevel, filename, line, function, rc, msg);
#else
                CmscbbLogPrint(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, CMSCBB_FUNCTION_NAME,
                               (CMSCBB_ERROR_CODE)ret, (const CVB_CHAR*)"format log message failed.");
                CmscbbLogPrint(logLevel, filename, line, CMSCBB_FUNCTION_NAME, rc, msg);
#endif
                CmscbbFreeWithNullCheck(log);
                return;
            }
        }
#if CMSCBB_LOG_FOUNCTION_NAME
        CmscbbLogPrint(logLevel, filename, line, function, rc, log);
#else
        CmscbbLogPrint(logLevel, filename, line, CMSCBB_FUNCTION_NAME, rc, log);
#endif
        CmscbbFreeWithNullCheck(log);
    }
}
#endif

CMSCBB_ERROR_CODE CmscbbMallocWith0(CVB_VOID** byte, CVB_SIZE_T size)
{
    CMSCBB_ERROR_CODE ret;
    if (byte == CVB_NULL) {
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    ret = CmscbbMalloc(byte, size);
    if (ret != 0 || *byte == CVB_NULL) {
        return ret;
    }

    ret = (CMSCBB_ERROR_CODE)memset_s(*byte, size, 0, size);
    if (ret != 0) {
        CmscbbFree(*byte);
        return ret;
    }

    return ret;
}

CVB_VOID CmscbbFreeWithNullCheck(CVB_VOID* ptr)
{
    if (ptr == CVB_NULL) {
        return;
    }

    CmscbbFree(ptr);
}

CVB_TIME_T CmscbbMktime(const CmscbbDatetime* datetime)
{
    unsigned int year;
    unsigned int mon;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int sec;

    CVB_TIME_T vYear;
    CVB_TIME_T vMonth;
    CVB_TIME_T vDay;

    if (datetime == CVB_NULL) {
        return 0;
    }

    year = (CVB_UINT16)(datetime->uYear > START_TIME_YEAR ? datetime->uYear : datetime->uYear + START_TIME_YEAR);
    mon = datetime->uMonth;
    day = datetime->uDay;
    hour = datetime->uHour;
    minute = datetime->uMinute;
    sec = datetime->uSecond;

    mon -= MOV_FEB_TO_END;
    if ((int)mon <= 0) { /* 1..12 -> 11,12,1..10 */
        mon += MONTH_NUM_IN_ONE_YEAR; /* Puts Feb last since it has leap day */
        year -= ONE_YEAR;
    }

    /* Avoid 64-bit division here, because 32bit kernel does not provide native support for 64bit division */
    vYear = (CVB_TIME_T)(year / LEAP_YEAR) + (CVB_TIME_T)(year / LEAP_YEAR_EX) - (CVB_TIME_T)(year / LEAP_YEAR_EX_EX);
    vMonth = (CVB_TIME_T)(DAY_NUM_IN_ONE_LEAP_YEAR * mon / MONTH_NUM_IN_ONE_YEAR);
    vDay = (CVB_TIME_T)day + (CVB_TIME_T)year * DAY_NUM_IN_ONE_YEAR - DAYS_BEFORE_1970;

    return (((vYear + vMonth + vDay) * HOUR_NUM_IN_ONE_DAY + (CVB_TIME_T)hour) * /* now have hours */
        SECOND_NUM_IN_ONE_MINUTE + (CVB_TIME_T)minute) * /* now have minutes */
        SECOND_NUM_IN_ONE_MINUTE + (CVB_TIME_T)sec; /* finally seconds */
}

