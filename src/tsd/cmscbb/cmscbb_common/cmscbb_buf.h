/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_BUF_H
#define H_CMSCBB_BUF_H
#include "cmscbb_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* End OF Buffer */
#define CMSCBB_EOB (CVB_UINT32)(-1)

typedef enum CmscbbBufSeekWayEm {
    CBSW_SET = 0,
    CBSW_CURRENT = 1
} CmscbbBufSeekWay;

typedef struct CmscbbBufSt {
    const CVB_BYTE* val;
    CVB_UINT32 bufLen;
    CVB_UINT32 cursor;
} CmscbbBuf;

/*
 * Prototype    : CmscbbBufInit
 * Description  : Initialize read-only buffer with memory data.
 * Params
 *   [IN] pBuf: buffer
 *   [IN] pVal: valid
 *   [IN] nValLen: valid length
 * Return Value : CMSCBB_ERROR_CODE
 * Remarks      : extern memory data is attached into this buffer,
 *   so don't free the memory before buffer destroy.
 *   Date              Author     Modification
 *   2015/11/10 19:17  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbBufInit(CmscbbBuf* buf, const CVB_BYTE* val, CVB_UINT32 valLen);

/*
 * Prototype    : CmscbbBufGet
 * Description  : get 1 byte from the buffer.
 * Params
 *   [IN] pBuf: buffer
 *   [IN] pByte: byte
 * Return Value : CMSCBB_ERROR_CODE
 * Remarks      : buffer's read point will increase by 1.
 *   Date              Author     Modification
 *   2015/11/10 19:19  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbBufGet(CmscbbBuf* buf, CVB_BYTE* byte);

/*
 * Prototype    : CmscbbBufSeek
 * Description  : Change the current read point.
 * Params
 *   [IN] pBuf: buffer
 *   [IN] iPos: position
 *   [IN] way: way to seek the buffer
 * Return Value : CMSCBB_ERROR_CODE
   Author     Modification
 *   2015/11/10 19:22  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbBufSeek(CmscbbBuf* buf, CVB_INT32 pos, CmscbbBufSeekWay way);

#ifdef __cplusplus
}
#endif

#endif /* H_CMSCBB_BUF_H */
