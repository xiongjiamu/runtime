/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_ASN1_DECODE_H
#define H_CMSCBB_ASN1_DECODE_H
#include "../cms/cmscbb_templ.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*
 * Prototype    : RelocateTemplate
 * Description  : Address of static pointer in redirect template
 * Params
 *   [IN] asn1Item: asn1 object
 *   [IN] reloc_off: reset loaction offset
 * Return Value : None
 *   Date              Author     Modification
 *   2016/08/03 13:36  tangzonglei  Create
 */
CVB_VOID RelocateTemplate(CmscbbAsn1Item* asn1Item, CVB_ULONG relocOff);

/*
 * Prototype    : CmscbbAsnDecode
 * Description  : decode a DER encoded asn item
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/11 9:55  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbAsnDecode(const CVB_BYTE* buf, CVB_UINT32 bufLen, struct CmscbbAsn1ItemSt* asnItem,
    CVB_BYTE flag, CVB_VOID** result, CVB_UINT32* decodedLen);

CMSCBB_ERROR_CODE CmscbbDecodeSeq(CmscbbBuf* b, CVB_VOID* v, CVB_UINT32* bytesDecoded, const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbDecodeOctet(CmscbbBuf *b, CVB_VOID *v, CVB_UINT32 *bytesDecoded,
    const CmscbbAsn1Template *templ);

CMSCBB_ERROR_CODE CmscbbDecodeMap(CmscbbBuf* b, CVB_VOID* v, CVB_UINT32* bytesDecoded, const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbDecodeSetof(CmscbbBuf* b, CVB_VOID* v, CVB_UINT32* bytesDecoded,
    const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbOidToExku(CmscbbBuf *b, CVB_VOID *v, CVB_UINT32 *bytesDecoded, const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbBitsToInt(CmscbbBuf *b, CVB_VOID *v, CVB_UINT32 *bytesDecoded, const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbDecodeInt(CmscbbBuf* b, CVB_VOID* v, CVB_UINT32* bytesDecoded, const CmscbbAsn1Template* templ);

CMSCBB_ERROR_CODE CmscbbDecodeBits(CmscbbBuf *b, CVB_VOID *v, CVB_UINT32 *bytesDecoded,
    const CmscbbAsn1Template* templ);
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_CMSCBB_ASN1_DECODE_H */
