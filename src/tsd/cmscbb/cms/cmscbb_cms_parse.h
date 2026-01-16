/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_CMS_PARSE_H
#define H_CMSCBB_CMS_PARSE_H
#include "cmscbb_cms_def.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*
 * Prototype    : CmscbbPkcs7DecodeSigned
 * Description  : Decode CMS, which is encoded by DER
 * Params
 *   [IN] encodedP7: bytes encoded by pkcs7
 *   [IN] encodedLength: the length of pkcs7 content
 *   [OUT] sign: pkcs7 signed content
 *   [OUT] bytesDecoded: decoded result
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 20:17  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbPkcs7DecodeSigned(const CVB_BYTE* encodedP7, CVB_UINT32 encodedLength,
    CmscbbPkcs7Content** sign, CVB_UINT32* bytesDecoded);

/*
 * Prototype    : CmscbbPkcs7FreeSigned
 * Description  : Free CMS
 * Params
 *   [IN] freeSigned: pkcs7 signed content
 * Return Value : CVB_VOID
 *   Date              Author     Modification
 *   2015/11/10 20:18  tangzonglei  Create
 */
CVB_VOID CmscbbPkcs7FreeSigned(CmscbbPkcs7Content* freeSigned);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* H_CMSCBB_CMS_PARSE_H */
