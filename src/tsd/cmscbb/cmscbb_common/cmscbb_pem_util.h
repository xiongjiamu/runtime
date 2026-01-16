/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_PEM_UTIL_H
#define H_CMSCBB_PEM_UTIL_H

#include "cmscbb_cms_def.h"
#include "../cmscbb_common/cmscbb_def.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#if CMSCBB_SUPPORT_PEM
/*
 * Prototype    : CmscbbDecodeCertCrl
 * Description  : decode crl-bundle, which contains both crl list and cert list
 * Params
 *   [IN] vrf: data for verify context
 *   [IN] content: The data for the signature content
 *   [IN] contentLength: length of the signature content
 *   [IN,OUT] certList: list of X509 certificate
 *   [IN,OUT] crlList: list of X509 crl
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 14:59  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbDecodeCertCrl(CmscbbVrf* vrf, const CVB_BYTE* content,
    CVB_UINT32 contentLength, LIST_OF(CmscbbX509Cert)* certList, LIST_OF(CmscbbX509Crl)* crlList);

/*
 * Prototype    : CmscbbPemDecodeCms
 * Description  : decode PEM format CMS
 * Params
 *   [IN] vrf: data for verify context
 *   [IN] pszPem: pem header
 *   [IN] nSigLength: signed of  length
 *   [OUT] p7signed: pkcs7 singed content
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 12:01  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbPemDecodeCms(CmscbbVrf* vrf, const CVB_CHAR* pszPem, CVB_UINT32 nSigLength,
    CmscbbPkcs7Content** p7signed);
#endif

/*
 * Prototype    : CmscbbDecodeStreamCertCrl
 * Description  : decode crl-bundle, which contains both crl list and cert list
 * Params
 *   [IN] vrf: data for verify context
 *   [IN] content: The data for the signature content
 *   [IN] contentLength: the length of signature content
 *   [IN,OUT] certList: a list of X509 certificate
 *   [IN,OUT] crlList: a list of X509 crl
 * Return Value : CVB_STATIC CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 15:06  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbDecodeStreamCertCrl(CmscbbVrf* vrf, const CVB_BYTE* content,
    CVB_UINT32 contentLength, LIST_OF(CmscbbX509Cert)* certList, LIST_OF(CmscbbX509Crl)* crlList);

#if CMSCBB_SUPPORT_CRL_COMPARE
/*
 * Prototype    : CmscbbDecodeAndCheckCertCrl
 * Description  : decode crl and then check the crl num limit;
 * Params
 *   [IN] vrf: data for decode context
 *   [IN] content: to be decode crl;
 *   [IN] contentLength: the length of crl
 *   [IN,OUT] certList: a list of X509 certificate
 *   [IN,OUT] crlList: a list of X509 crl
 * Return Value : CVB_STATIC CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2021/02/21 15:06  yangdingfu  Create
 */
CMSCBB_ERROR_CODE CmscbbDecodeAndCheckCrl(CmscbbVrf* vrf, const CVB_BYTE* content,
    CVB_UINT32 contentLength, LIST_OF(CmscbbX509Cert)* certList, LIST_OF(CmscbbX509Crl)* crlList);
#endif /* CMSCBB_SUPPORT_CRL_COMPARE */

/*
 * Prototype    : CmscbbDecodeSignature
 * Description  : Parsing the CMS signature.
 * Params
 *   [IN] vrf: data for decode context
 *   [IN] signature: to be decode signature;
 *   [IN] sigLen: the length of signature
 *   [OUT] p7signed: CmscbbPkcs7Content
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbDecodeSignature(CmscbbVrf* vrf, const CVB_BYTE* signature, CVB_UINT32 sigLen,
    CmscbbPkcs7Content** p7signed);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_CMSCBB_PEM_UTIL_H */
