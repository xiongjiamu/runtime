/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_COMMON_H
#define H_CMSCBB_COMMON_H
#include "cmscbb_plt_def.h"
#include "cmscbb_types.h"

#define CMSCBB_LOG_NAME "cmscbb_log.log"
#define CMSCBB_FUNCTION_NAME "cmscbb_function.name"

#if CMSCBB_ENABLE_LOG
CVB_VOID CmscbbLogCallback(CMSCBB_LOG_TYPE logLevel, const CVB_CHAR* filename, CVB_INT line,
    const CVB_CHAR* function, CMSCBB_ERROR_CODE rc, const CVB_CHAR* msg, ...);

#ifndef CMSCBB_LOG_LEVEL
#define CMSCBB_LOG_LEVEL 1
#endif

#if CMSCBB_LOG_LEVEL >= 0
#define CVB_LOG_ERROR(rc, msg) CmscbbLogCallback(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg))
#define CVB_LOG_ERROR1(rc, msg, arg1) CmscbbLogCallback(CMSCBB_LOG_TYPE_ERROR, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg), (arg1))
#endif
#if CMSCBB_LOG_LEVEL >= 1
#define CVB_LOG_WARNING(rc, msg) CmscbbLogCallback(CMSCBB_LOG_TYPE_WARNING, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg))
#define CVB_LOG_WARNING1(rc, msg, arg1) CmscbbLogCallback(CMSCBB_LOG_TYPE_WARNING, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg), (arg1))
#endif
#if CMSCBB_LOG_LEVEL >= 2
#define CVB_LOG_INFO(rc, msg) CmscbbLogCallback(CMSCBB_LOG_TYPE_INFO, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg))
#define CVB_LOG_INFO1(rc, msg, arg1) CmscbbLogCallback(CMSCBB_LOG_TYPE_INFO, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg), (arg1))
#endif
#if CMSCBB_LOG_LEVEL >= 3
#define CVB_LOG_DEBUG(rc, msg) CmscbbLogCallback(CMSCBB_LOG_TYPE_DEBUG, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg))
#define CVB_LOG_DEBUG1(rc, msg, arg1) CmscbbLogCallback(CMSCBB_LOG_TYPE_DEBUG, (const CVB_CHAR*)CMSCBB_LOG_NAME, __LINE__, (const CVB_CHAR*)__FUNCTION__, (rc), (const CVB_CHAR*)(msg), (arg1))
#endif
#endif

#ifndef CVB_LOG_ERROR
#define CVB_LOG_ERROR(rc, msg)
#endif
#ifndef CVB_LOG_ERROR1
#define CVB_LOG_ERROR1(rc, msg, arg1)
#endif
#ifndef CVB_LOG_WARNING
#define CVB_LOG_WARNING(rc, msg)
#endif
#ifndef CVB_LOG_WARNING1
#define CVB_LOG_WARNING1(rc, msg, arg1)
#endif
#ifndef CVB_LOG_INFO
#define CVB_LOG_INFO(rc, msg)
#endif
#ifndef CVB_LOG_INFO1
#define CVB_LOG_INFO1(rc, msg, arg1)
#endif
#ifndef CVB_LOG_DEBUG
#define CVB_LOG_DEBUG(rc, msg)
#endif
#ifndef CVB_LOG_DEBUG1
#define CVB_LOG_DEBUG1(rc, msg, arg1)
#endif

#define CVB_FAILED(ret) ((ret) != CVB_SUCCESS)

#define CVB_GOTO_ERR_IF_FAIL(ret)     \
    if (CVB_FAILED(ret)) {            \
        CVB_LOG_DEBUG(ret, CVB_NULL); \
        goto CVB_ERR;                 \
    }
#define CVB_GOTO_ERR_IF_FAIL_LOG(ret) \
    if (CVB_FAILED(ret)) {            \
        CVB_LOG_ERROR(ret, CVB_NULL); \
        goto CVB_ERR;                 \
    }

#define CVB_GOTO_ERR_IF(cond, err_code)    \
    if (cond) {                            \
        CVB_LOG_DEBUG(err_code, CVB_NULL); \
        ret = (err_code);                  \
        goto CVB_ERR;                      \
    }
#define CVB_GOTO_ERR_WITH_LOG_IF(cond, err_code) \
    if (cond) {                                  \
        CVB_LOG_ERROR(err_code, CVB_NULL);       \
        ret = (err_code);                        \
        goto CVB_ERR;                            \
    }
#define CVB_GOTO_ERR_WITH_LOG_IF2(cond, err_code, msg) \
    if (cond) {                                        \
        CVB_LOG_ERROR(err_code, (msg));                \
        ret = (err_code);                              \
        goto CVB_ERR;                                  \
    }

/*
 * Prototype    : CmscbbMktime
 * Params
 *   [IN] datetime: datetime struct
 * Return Value : CVB_TIME_T
 *   Date              Author     Modification
 *   2015/08/14 17:43  tangzonglei  Create
 */
CVB_TIME_T CmscbbMktime(const CmscbbDatetime* datetime);

/*
 * Prototype    : CmscbbMallocWith0
 * Description  : implement
 * Params
 *   [IN] byte: bytes
 *   [IN] size:  size of bytes
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/08/11 12:17  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbMallocWith0(CVB_VOID** byte, CVB_SIZE_T size);

/*
 * Prototype    : CmscbbFreeWithNullCheck
 * Description  : implement
 * Params
 *   [IN] ptr: ptr
 */
CVB_VOID CmscbbFreeWithNullCheck(CVB_VOID* ptr);

#endif /* H_CMSCBB_COMMON_H */
