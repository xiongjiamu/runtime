/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_BASE64_H
#define H_CMSCBB_BASE64_H

#include "cmscbb_config.h"

#if CMSCBB_SUPPORT_PEM
#include "cmscbb_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*
 * Prototype    : CmscbbBase64Decode
 * Description  : decode base64 stream
 * Params
 *   [IN] encoded: encode by base64
 *   [IN] encodedLen: encode length
 *   [IN] decoded: decode from  base64
 *   [IN] decodedLen: decode length
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/02 15:22  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbBase64Decode(const CVB_CHAR* encoded, CVB_UINT32 encodedLen,
    CVB_BYTE* decoded, CVB_UINT32* decodedLen);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* H_CMSCBB_BASE64_H */

#endif
