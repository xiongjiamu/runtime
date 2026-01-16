/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_TYPES_H
#define H_CMSCBB_TYPES_H

#if defined(__KERNEL__) && defined(__linux__)
#include <linux/types.h>
#else
#include <stdio.h>
#endif
#include <stdarg.h>

/* CVB: CMS Verify CBB */
typedef unsigned char   CVB_UINT8;
typedef char            CVB_INT8;
typedef unsigned short  CVB_UINT16;
typedef short           CVB_INT16;

#if defined(__LP64__) || defined(__64BIT__)
typedef unsigned int    CVB_UINT32;
typedef int             CVB_INT32;
typedef unsigned long long  CVB_ULONG;
typedef long long           CVB_LONG;
#else   /* int length is 16 for 16bit system */
typedef unsigned long   CVB_UINT32;
typedef long            CVB_INT32;
typedef unsigned long   CVB_ULONG;
typedef unsigned long   CVB_LONG;
#endif

typedef unsigned char   CVB_BYTE;
typedef char            CVB_CHAR;
typedef CVB_UINT32      CVB_BOOL;
typedef int             CVB_INT;
typedef unsigned int    CVB_UINT;
typedef size_t          CVB_SIZE_T;

typedef void*           CVB_FILE_HANDLE;
typedef va_list         cvb_va_list;

#define BIT_COUNT_OF_BYTE 8


#if defined(_MSC_VER)
typedef __int64 CVB_TIME_T;
#else
typedef long long CVB_TIME_T;
#endif

#define CMSCBB_MAX_INT  ((CVB_UINT32)-1)

#ifndef __CVB_NO_SEC_64BIT
#if defined(_MSC_VER)
typedef unsigned __int64  CVB_UINT64;
typedef __int64  CVB_INT64;
typedef uintptr_t       CVB_PTR;
#else
#   if defined(__linux__)
#       if !defined(__KERNEL__)
#           include <stdint.h>
#       endif
typedef uintptr_t       CVB_PTR;
#   else
typedef CVB_ULONG       CVB_PTR;
#       if defined(__vxworks__)
#           if !defined(VXWORKS_VERSION) && !defined(__INCvxTypesh)
#               error "not able to identify vxworks platform"
#           endif  /* VXWORKS_VERSION */
#       endif  /* __vxworks__ */
#       if defined(VXWORKS_VERSION) || defined(__INCvxTypesh)
#           include <vxWorks.h>
#       else
#           include <inttypes.h>
#       endif  /* VXWORKS_VERSION */
#   endif  /* __linux__ */
#   if (defined(__GNUC__) && (__GNUC__< 3))
typedef unsigned long long  CVB_UINT64;
typedef long long  CVB_INT64;
#   else
typedef uint64_t CVB_UINT64;
typedef int64_t CVB_INT64;
#   endif
#endif  /* _MSC_VER */

#endif /* __CVB_NO_SEC_64BIT */

/* define error code */
typedef CVB_UINT32 CMSCBB_ERROR_CODE;


#ifndef CVB_SUCCESS
#define CVB_SUCCESS     0
#endif

#ifndef CVB_NULL
#define CVB_NULL        0
#endif
#ifndef CVB_TRUE
#define CVB_TRUE        (CVB_BOOL)(1)
#endif
#ifndef CVB_FALSE
#define CVB_FALSE       (CVB_BOOL)(0)
#endif
#ifndef CVB_VOID
#define CVB_VOID        void
#endif

#define CMSCBB_VA_START(lst, start_arg)  va_start(lst, start_arg);
#define CMSCBB_VA_END(lst)  va_end(lst)

/* maximum big integer length */
#define CMSCBB_MAX_INT_DIGITS 512UL

/* big integer define, big-endian */
typedef struct CmscbbBigIntSt {
    CVB_UINT32  uiLength;
    CVB_BYTE    aVal[CMSCBB_MAX_INT_DIGITS];
} CmscbbBigInt;

typedef struct CmscbbDatetimeSt {
    CVB_UINT16 uYear;
    CVB_UINT8 uMonth;
    CVB_UINT8 uDay;
    CVB_UINT8 uHour;
    CVB_UINT8 uMinute;

    CVB_UINT16 uMillSecond;
    CVB_UINT8 uSecond;
    CVB_UINT8 uUtcFlag;    /* 0: not UTC, 1: UTC */
    CVB_UINT8 uUtcHour;
    CVB_UINT8 uUtcMinute;
} CmscbbDatetime;

typedef struct CmscbbKeyAlgSt {
    CmscbbBigInt* n;
    CmscbbBigInt* e;
    CVB_UINT32 hashAlg;
    CVB_UINT32 encAlg;
    CVB_UINT32 mgfAlg;
    CVB_INT32 saltLen;
    CVB_INT32 trailerField;
} CmscbbKeyAndAlgInfo;

#endif /* H_CMSCBB_TYPES_H */
