/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <stdio.h>
#include <stdlib.h>
#include <securec.h>
#include <cmscbb_sdk.h>
#include <cmscbb_types.h>
#include <cmscbb_cms_vrf.h>

#include <openssl/evp.h>
#include <openssl/err.h>
#include <openssl/bn.h>
#include <openssl/rsa.h>
#include <openssl/ossl_typ.h>

#include "cmscbb_sdk_impl_opssl.h"

#ifndef CVB_OK
#define CVB_OK 0
#endif

#define DIGEST_SIZE_MD5 16
#define DIGEST_SIZE_SHA1 20
#define DIGEST_SIZE_SHA256 32
#define DIGEST_SIZE_SHA384 48
#define DIGEST_SIZE_SHA512 64

typedef enum hash_algo_st {
    HSAG_UNKNOW = 0,
    HSAG_MD5 = 1,
    HSAG_SHA1 = 2,
    HSAG_SHA256 = 3,
    HSAG_SHA384 = 4,
    HSAG_SHA512 = 5,
} HASH_ALGO;

typedef struct crypto_md_st {
    CVB_UINT32 st_size;
    EVP_MD_CTX *hash_handler;
    HASH_ALGO hash_algo;
} CRYPTO_MD;

typedef struct crypto_vrf_st {
    CVB_UINT32 st_size;
    EVP_MD_CTX *md_ctx;
    EVP_PKEY *pub;
} CRYPTO_VRF;

/*
 * Prototype    : CmscbbMalloc
 * Description  : Implementing Memory Allocations
 * Params
 * [IN] ppByte: Pointer to the allocated space
 * [IN] size: Bytes to allocate
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbMalloc(CVB_VOID **ppByte, CVB_SIZE_T size)
{
    if (ppByte == CVB_NULL) {
        CMSCBB_LOG_ERR("input ppByte is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    if (size == 0) {
        CMSCBB_LOG_INFO("input size is 0.\n");
        return CVB_SUCCESS;
    }

    *ppByte = malloc((unsigned int)size);
    if (*ppByte == CVB_NULL) {
        CMSCBB_LOG_ERR("malloc failed.\n");
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbFree
 * Description  : Implementing Memory Release
 * Params
 * [IN] ptr: Previously allocated memory block to be freed
 * Return Value : CVB_VOID
 */
CVB_VOID CmscbbFree(CVB_VOID *ptr)
{
    if (ptr == CVB_NULL) {
        return;
    }

    free(ptr);
    ptr = NULL;
}

/*
 * Prototype    : CmscbbMemCmp
 * Description  : Implementing Memory comparisons
 * Params
 * [IN] s1: First buffer
 * [IN] s2: Second buffer
 * [IN] n: Number of characters to compare
 * Return Value : int
 */
CVB_INT CmscbbMemCmp(const CVB_VOID *s1, const CVB_VOID *s2, CVB_SIZE_T n)
{
    if (s1 == NULL || s2 == NULL) {
        CMSCBB_LOG_ERR("input buffer is null.\n");
        return -1;
    }

    return (CVB_INT)memcmp(s1, s2, n);
}

/*
 * Prototype    : CmscbbStrNCmp
 * Description  : Implements string comparisons, specifying the length of the comparison
 * Params
 * [IN] s1: Null-terminated strings to compare
 * [IN] s2: Null-terminated strings to compare
 * [IN] n: Number of characters to compare
 * Return Value : int
 */
CVB_INT CmscbbStrNCmp(const CVB_CHAR *s1, const CVB_CHAR *s2, CVB_SIZE_T n)
{
    if (s1 == NULL || s2 == NULL) {
        CMSCBB_LOG_ERR("input buffer is null.\n");
        return -1;
    }

    return (CVB_INT)strncmp((const char *)s1, (const char *)s2, n);
}

/*
 * Prototype    : CmscbbStrStr
 * Description  : Implement string Search
 * Params
 * [IN] haystack: A pointer to the null-terminated string to search
 * [IN] needle: A pointer to the substring to search for
 * Return Value : const char*
 */
const CVB_CHAR *CmscbbStrStr(const CVB_CHAR *haystack, const CVB_CHAR *needle)
{
    if (haystack == NULL || needle == NULL) {
        CMSCBB_LOG_ERR("input pointer is null.\n");
        return NULL;
    }

    return (const CVB_CHAR *)strstr((const char *)haystack, (const char *)needle);
}

/*
 * Prototype    : CmscbbStrChr
 * Description  : Implement string Search
 * Params
 * [IN] s: Null-terminated source string
 * [IN] c: Character to be located
 * Return Value : char*
 */
CVB_CHAR *CmscbbStrChr(const CVB_CHAR *s, CVB_CHAR c)
{
    if (s == NULL) {
        CMSCBB_LOG_ERR("input string is null.\n");
        return NULL;
    }

    return (CVB_CHAR *)strchr((char *)s, (int)c);
}

/*
 * Prototype    : CmscbbStrlen
 * Description  : Implementation computes string length
 * Params
 * [IN] s: Null-terminated string
 * Return Value : CVB_SIZE_T
 */
CVB_UINT32 CmscbbStrlen(const CVB_CHAR *s)
{
    if (s == NULL) {
        CMSCBB_LOG_ERR("input string is null.\n");
        return 0;
    }

    return (CVB_UINT32)strlen((const char *)s);
}

/*
 * Prototype    : CmscbbStrCmp
 * Description  : Implementing string Comparisons
 * Params
 * [IN] s1: Null-terminated strings to compare
 * [IN] s2: Null-terminated strings to compare
 * Return Value : int
 */
CVB_INT CmscbbStrCmp(const CVB_CHAR *s1, const CVB_CHAR *s2)
{
    size_t len1, len2;

    if (s1 == NULL || s2 == NULL) {
        CMSCBB_LOG_ERR("input string is null.\n");
        return -1;
    }

    if (s1 == s2) {
        return 0;
    }

    len1 = strlen((const char *)s1);
    len2 = strlen((const char *)s2);
    if (len1 != len2) {
        return -1;
    }

    return strncmp((const char *)s1, (const char *)s2, len1);
}

#if CMSCBB_SUPPORT_FILE
/*
 * Prototype    : CmscbbFileOpen
 * Description  : Implement File Open
 * Params
 * [IN] path: File name
 * [IN] mode: Kind of access that's enabled
 * Return Value : CVB_FILE_HANDLE
 */
CVB_FILE_HANDLE CmscbbFileOpen(const CVB_CHAR *path, const CVB_CHAR *mode)
{
    FILE *pfile = CVB_NULL;
    char *real_path = NULL;

    if ((path == NULL) || (mode == NULL)) {
        CMSCBB_LOG_ERR("Parameter is invalid. (path_is_null=%d; modeis_is_null=%d)\n", (path == NULL), (mode == NULL));
        return CVB_NULL;
    }

    if (strnlen(path, PATH_MAX) >= PATH_MAX) {
        CMSCBB_LOG_ERR("path length is invalid\n");
        return CVB_NULL;
    }

    real_path = malloc(PATH_MAX);
    if (real_path == NULL) {
        CMSCBB_LOG_ERR("malloc fail\n");
        return CVB_NULL;
    }

    if (memset_s(real_path, PATH_MAX, 0, PATH_MAX) != 0) {
        free(real_path);
        CMSCBB_LOG_ERR("memset_s fail\n");
        real_path = NULL;
        return CVB_NULL;
    }

    if (realpath((const char *)path, real_path) == NULL) {
        free(real_path);
        CMSCBB_LOG_ERR("realpath fail\n");
        real_path = NULL;
        return CVB_NULL;
    }

    pfile = fopen((const char *)real_path, (const char *)mode);
    if (pfile == CVB_NULL) {
        free(real_path);
        real_path = NULL;
        CMSCBB_LOG_ERR("fopen file failed.\n");
        return CVB_NULL;
    }
    free(real_path);
    real_path = NULL;

    return (CVB_FILE_HANDLE)pfile;
}

/*
 * Prototype    : CmscbbFileRead
 * Description  : Implementing file Reads
 * Params
 * [IN] ptr: Storage location for data
 * [IN] size: Item size in bytes
 * [IN] fp: Pointer to FILE structure
 * Return Value : CVB_UINT32
 */
CVB_SIZE_T CmscbbFileRead(CVB_VOID *ptr, CVB_SIZE_T size, CVB_FILE_HANDLE fp)
{
    FILE *pfile = (FILE *)fp;
    if (pfile == NULL) {
        CMSCBB_LOG_ERR("file handle is null.\n");
        return 0;
    }
    return fread(ptr, 1, size, pfile);
}

/*
 * Prototype    : CmscbbFileClose
 * Description  : Implement file shutdown
 * Params
 * [IN] fp: Pointer to FILE structure
 * Return Value : int
 */
CMSCBB_ERROR_CODE CmscbbFileClose(CVB_FILE_HANDLE fp)
{
    CMSCBB_ERROR_CODE ret;
    FILE *fp_tmp = (FILE *)fp;
    if (fp_tmp == CVB_NULL) {
        return CMSCBB_ERR_UNDEFINED;
    }

    ret = (CMSCBB_ERROR_CODE)fclose(fp_tmp);
    fp_tmp = NULL;
    return ret;
}

/*
 * Prototype    : CmscbbFileGetSize
 * Description  : Achieve get file length
 * Params
 * [IN] fp: Pointer to FILE structure
 * Return Value : CVB_INT64
 */
CVB_UINT64 CmscbbFileGetSize(CVB_FILE_HANDLE fp)
{
    int ret;
    FILE *fp_tmp = (FILE *)fp;
    long cur0;
    long nFileContent;

    if (fp_tmp == CVB_NULL) {
        CMSCBB_LOG_ERR("input para is null.\n");
        return 0;
    }

    cur0 = (long)ftell(fp_tmp);
    if (cur0 < 0) {
        CMSCBB_LOG_ERR("ftell failed.\n");
        return 0;
    }

    ret = fseek(fp_tmp, 0, SEEK_END);
    if (ret != 0) {
        CMSCBB_LOG_ERR("fseek failed. (ret=%d)\n", ret);
        return 0;
    }

    nFileContent = (long)ftell(fp_tmp);
    ret = fseek(fp_tmp, cur0, SEEK_SET);
    if (ret != 0) {
        CMSCBB_LOG_ERR("fseek failed. (ret=%d)\n", ret);
        return 0;
    }

    if ((nFileContent < 0) || (nFileContent > UINT_MAX)) {
        CMSCBB_LOG_ERR("file size is out of range. (size=%ld)\n", nFileContent);
        return 0;
    }

    return (CVB_UINT64)(long long)nFileContent;
}
#endif

#if CMSCBB_ENABLE_LOG
/*
 * Prototype    : CmscbbLogPrint
 * Description  : Record log
 * Params
 * [IN] log_level: Log level
 * [IN] filename: file that produces the log
 * [IN] line: Line number that produces the log
 * [IN] function: function that produces the log
 * [IN] rc: error id
 * [IN] log: log String
 * Return Value : CVB_VOID
 */
CVB_VOID CmscbbLogPrint(CMSCBB_LOG_TYPE logLevel, const CVB_CHAR *filename, CVB_INT line, const CVB_CHAR *function,
    CMSCBB_ERROR_CODE rc, const CVB_CHAR *log)
{
    /* do not print any log */
    return;
}
#endif

CVB_VOID cvb_openssl_uninit(void)
{
    /* 此处函数是释放OPENSSL的公共资源，但是之后仍有任务可能使用该资源
     * 故不能在此清除。原来进行清除操作是为了防止内存泄露，但该内存
     * 固定，即使不释放也不会持续泄露。因此综合考虑两种方式的影响，
     * 在此不对资源进行清除操作
     */
    ERR_clear_error();
}

/*
 * Prototype    : CmscbbMdCreateCtx
 * Description  : Implementation creation Summary context
 * Params
 * [OUT] md_ctx: return Summary context
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbMdCreateCtx(CMSCBB_CRYPTO_MD_CTX *mdCtx)
{
    CMSCBB_ERROR_CODE ret;
    CRYPTO_MD *pMd = CVB_NULL;

    if (mdCtx == CVB_NULL) {
        CMSCBB_LOG_ERR("para is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    ret = CmscbbMalloc((CVB_VOID **)&pMd, sizeof(CRYPTO_MD));
    if (ret != CVB_SUCCESS) {
        CMSCBB_LOG_ERR("CmscbbMalloc failed. (ret=%d)\n", ret);
        return ret;
    }

    ret = memset_s((CVB_VOID *)pMd, sizeof(CRYPTO_MD), 0, sizeof(CRYPTO_MD));
    if (ret != CVB_SUCCESS) {
        CmscbbFree(pMd);
        pMd = NULL;
        CMSCBB_LOG_ERR("memset_s failed. (ret=%d)\n", ret);
        return ret;
    }

    pMd->st_size = sizeof(CRYPTO_MD);
    *mdCtx = (CMSCBB_CRYPTO_MD_CTX)pMd;
    return CVB_SUCCESS;
}

/* 根据哈希算法id创建openssl的哈希算法句柄 */
static const EVP_MD *_cvb_get_openssl_evpmd(CVB_UINT32 hash_id)
{
    const EVP_MD *md_handler = NULL;

    switch (hash_id) {
        case CMSCBB_HASH_SHA256:
            md_handler = EVP_sha256();
            break;
        case CMSCBB_HASH_SHA384:
            md_handler = EVP_sha384();
            break;
        case CMSCBB_HASH_SHA512:
            md_handler = EVP_sha512();
            break;
        default:
            CMSCBB_LOG_ERR("invalid algorithm.\n");
            break;
    }

    return md_handler;
}

/*
 * Prototype    : CmscbbMdInit
 * Description  : Implementation initialization Summary
 * Params
 * [IN] md_ctx: Summary context
 * [IN] hash_id: digest ID
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbMdInit(CMSCBB_CRYPTO_MD_CTX mdCtx, CVB_UINT32 hashId)
{
    CRYPTO_MD *pMd = (CRYPTO_MD *)mdCtx;
    const EVP_MD *md = NULL;

    if (pMd == CVB_NULL) {
        CMSCBB_LOG_ERR("pMd is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    pMd->hash_handler = EVP_MD_CTX_new();
    if (pMd->hash_handler == NULL) {
        CMSCBB_LOG_ERR("EVP_MD_CTX_new failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    EVP_MD_CTX_reset(pMd->hash_handler);

    md = _cvb_get_openssl_evpmd(hashId);
    if (md == NULL) {
        EVP_MD_CTX_free(pMd->hash_handler);
        pMd->hash_handler = NULL;
        CMSCBB_LOG_ERR("_cvb_get_openssl_evpmd failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    if (!EVP_DigestInit_ex(pMd->hash_handler, md, NULL)) {
        EVP_MD_CTX_free(pMd->hash_handler);
        pMd->hash_handler = NULL;
        CMSCBB_LOG_ERR("EVP_DigestInit_ex failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbMdUpdate
 * Description  : The calculation of the original text by the realization abstract
 * Params
 * [IN] md_ctx: Summary context
 * [IN] data: Original data
 * [IN] len: Original data length
 * Return Value : CMSCBB_ERROR_CODE
 * Remarks      : Requirements can be segmented to calculate the summary
 */
CMSCBB_ERROR_CODE CmscbbMdUpdate(CMSCBB_CRYPTO_MD_CTX mdCtx, const CVB_BYTE *data, CVB_UINT32 len)
{
    CRYPTO_MD *pMd = (CRYPTO_MD *)mdCtx;

    if (pMd == CVB_NULL || data == CVB_NULL || len == 0) {
        CMSCBB_LOG_ERR("invalid para.\n");
        return CMSCBB_ERR_UNDEFINED;
    }

    if (!EVP_DigestUpdate(pMd->hash_handler, (void *)data, len)) {
        CMSCBB_LOG_ERR("EVP_DigestUpdate failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbMdFinal
 * Description  : Implementation gets the final summary result
 * Params
 * [IN] md_ctx: Summary context
 * [OUT] digest: digest
 * [OUT] len: digest length
 * [IN] digestMaxLen: digest max length
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbMdFinal(CMSCBB_CRYPTO_MD_CTX mdCtx, CVB_BYTE *digest, CVB_UINT32 *len,
    const CVB_UINT32 *digestMaxLen)
{
    int ret;
    CRYPTO_MD *pMd = (CRYPTO_MD *)mdCtx;

    if (pMd == CVB_NULL || digest == CVB_NULL || len == CVB_NULL || digestMaxLen == CVB_NULL) {
        CMSCBB_LOG_ERR("input para is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    ret = EVP_DigestFinal(pMd->hash_handler, digest, (unsigned int *)len);
    if (!ret) {
        CMSCBB_LOG_ERR("EVP_DigestFinal failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbMdDestoryCtx
 * Description  : destory Summary context
 * Params
 * [IN] md_ctx: Summary context
 * Return Value : CVB_VOID
 */
CVB_VOID CmscbbMdDestoryCtx(CMSCBB_CRYPTO_MD_CTX mdCtx)
{
    CRYPTO_MD *pMd = (CRYPTO_MD *)mdCtx;

    if (pMd == CVB_NULL) {
        CMSCBB_LOG_ERR("input para is null.\n");
        return;
    }

    EVP_MD_CTX_free(pMd->hash_handler);
    pMd->hash_handler = NULL;
    CmscbbFree(pMd);
    pMd = NULL;

    /* 删除openssl的缓存资源 */
    cvb_openssl_uninit();
}

/*
 * Prototype    : CmscbbCryptoVerifyCreateCtx
 * Description  : create crypto validation context
 * Params
 * [OUT] ctx: return crypto validation context
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbCryptoVerifyCreateCtx(CMSCBB_CRYPTO_VRF_CTX *ctx)
{
    CMSCBB_ERROR_CODE ret;
    CRYPTO_VRF *pVrf = CVB_NULL;

    if (ctx == CVB_NULL) {
        CMSCBB_LOG_ERR("input ctx is null.\n");
        return CMSCBB_ERR_UNDEFINED;
    }

    ret = CmscbbMalloc((CVB_VOID **)&pVrf, sizeof(CRYPTO_VRF));
    if (ret != CVB_SUCCESS) {
        CMSCBB_LOG_ERR("CmscbbMalloc failed. (ret=%d)\n", ret);
        return ret;
    }

    ret = memset_s((CVB_VOID *)pVrf, sizeof(CRYPTO_VRF), 0, sizeof(CRYPTO_VRF));
    if (ret != CVB_SUCCESS) {
        CMSCBB_LOG_ERR("memset_s failed. (ret=%d)\n", ret);
        CmscbbFree(pVrf);
        pVrf = NULL;
        return ret;
    }

    pVrf->st_size = sizeof(CRYPTO_VRF);
    *ctx = (CMSCBB_CRYPTO_VRF_CTX)pVrf;
    return ret;
}

#if CMSCBB_SUPPORT_RSAPSS
/* support RSA pkcs1_v1.5 and RSA PSS */
CMSCBB_ERROR_CODE CmscbbCryptoVerifyInit(CMSCBB_CRYPTO_VRF_CTX vrf_ctx, CmscbbKeyAndAlgInfo *info)
{
    CRYPTO_VRF *pVrf = (CRYPTO_VRF *)vrf_ctx;
    const EVP_MD *md_handler = NULL;
    EVP_PKEY *pubKey = NULL;
    RSA *rsa = NULL;
    if (pVrf == CVB_NULL || info == CVB_NULL || info->e->uiLength == 0 || info->n->uiLength == 0) {
        CMSCBB_LOG_ERR("input para is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    pubKey = EVP_PKEY_new();
    if (pubKey == CVB_NULL) {
        CMSCBB_LOG_ERR("EVP_PKEY_new failed.\n");
        return CMSCBB_ERR_PKI_CRYPTO_DIGEST_INIT;
    }
    if (info->encAlg == CMSCBB_ENC_RSA) {
        EVP_PKEY_set_type(pubKey, EVP_PKEY_RSA);
    }
    if (info->encAlg == CMSCBB_ENC_RSA_PSS) {
        EVP_PKEY_set_type(pubKey, EVP_PKEY_RSA_PSS);
    }

    rsa = RSA_new();
    if (rsa == CVB_NULL) {
        CMSCBB_LOG_ERR("RSA_new failed.\n");
        EVP_PKEY_free(pubKey);
        pVrf->pub = NULL;
        return CMSCBB_ERR_PKI_CRYPTO_DIGEST_INIT;
    }
    if (RSA_set0_key(rsa, BN_bin2bn(info->n->aVal, (int)info->n->uiLength, NULL),
        BN_bin2bn(info->e->aVal, (int)info->e->uiLength, NULL), NULL) == 0) {
        CMSCBB_LOG_ERR("RSA_set0_key failed.\n");
        EVP_PKEY_free(pubKey);
        pVrf->pub = NULL;
        return CMSCBB_ERR_PKI_CRYPTO_DIGEST_INIT;
    }
    if (info->encAlg == CMSCBB_ENC_RSA) {
        EVP_PKEY_assign_RSA(pubKey, rsa);
    }
    if (info->encAlg == CMSCBB_ENC_RSA_PSS) {
        EVP_PKEY_assign(pubKey, EVP_PKEY_RSA_PSS, rsa);
    }
    pVrf->pub = pubKey;
    md_handler = _cvb_get_openssl_evpmd(info->hashAlg);
    if (md_handler == NULL) {
        CMSCBB_LOG_ERR("_cvb_get_openssl_evpmd failed.\n");
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    pVrf->md_ctx = EVP_MD_CTX_new();
    if (pVrf->md_ctx == NULL) {
        CMSCBB_LOG_ERR("EVP_MD_CTX_new failed.\n");
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }
    EVP_MD_CTX_reset(pVrf->md_ctx);

    if (!EVP_VerifyInit_ex(pVrf->md_ctx, md_handler, NULL)) {
        CMSCBB_LOG_ERR("EVP_VerifyInit_ex failed.\n");
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_PKI_CRYPTO_DIGEST_INIT;
    }

    return CVB_SUCCESS;
}
#else
/* only support RSA pkcs1_v1.5 */
/*
 * Prototype    : CmscbbCryptoVerifyInit
 * Description  : init RSAValidation context
 * Params
 * [IN] vrf_ctx: RSAValidation context
 * [IN] e: E Value of Public key
 * [IN] n: n Value of Public key
 * [IN] cmscbb_hashid: hash id
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbCryptoVerifyInit(CMSCBB_CRYPTO_VRF_CTX vrfCtx, const CmscbbBigInt *e, const CmscbbBigInt *n,
    CVB_UINT32 hash_id)
{
    CRYPTO_VRF *pVrf = (CRYPTO_VRF *)vrfCtx;
    const EVP_MD *md_handler = 0;
    EVP_PKEY *pubKey = NULL;
    RSA *rsa = NULL;

    if (pVrf == CVB_NULL || e == CVB_NULL || n == CVB_NULL) {
        CMSCBB_LOG_ERR("input para is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    /* 创建公钥计算句柄 */
    pubKey = EVP_PKEY_new();
    if (pubKey == NULL) {
        CMSCBB_LOG_ERR("EVP_PKEY_new failed.\n");
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    pubKey->type = EVP_PKEY_type(EVP_PKEY_RSA);

    /* 创建rsa算法句柄，并设置公钥数据 */
    rsa = RSA_new();
    if (rsa == NULL) {
        CMSCBB_LOG_ERR("RSA_new failed.\n");
        EVP_PKEY_free(pubKey);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    rsa->n = BN_bin2bn(n->aVal, (int)n->uiLength, NULL);
    rsa->e = BN_bin2bn(e->aVal, (int)e->uiLength, NULL);

    /* 绑定rsa算法到公钥计算句柄中 */
    EVP_PKEY_assign_RSA(pubKey, rsa);
    pVrf->pub = pubKey;

    /* 获取摘要算法句柄 */
    md_handler = _cvb_get_openssl_evpmd(hash_id);
    if (md_handler == NULL) {
        CMSCBB_LOG_ERR("_cvb_get_openssl_evpmd failed.\n");
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    /* 初始化摘要计算句柄 */
    pVrf->md_ctx = EVP_MD_CTX_new();
    if (pVrf->md_ctx == NULL) {
        CMSCBB_LOG_ERR("EVP_MD_CTX_new failed.\n");
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_MEM_ALLOC;
    }

    EVP_MD_CTX_reset(pVrf->md_ctx);

    /* 把摘要算法绑定到摘要计算中 */
    if (!EVP_VerifyInit_ex(pVrf->md_ctx, md_handler, NULL)) {
        CMSCBB_LOG_ERR("EVP_VerifyInit_ex failed.\n");
        EVP_MD_CTX_free(pVrf->md_ctx);
        pVrf->md_ctx = NULL;
        EVP_PKEY_free(pVrf->pub);
        pVrf->pub = NULL;
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    return CVB_SUCCESS;
}
#endif
/*
 * Prototype    : CmscbbCryptoVerifyUpdate
 * Description  : Implementing RSA Validation calculations
 * Params
 * [IN] vrf_ctx: RSAValidation context
 * [IN] data: RSASignature data
 * [IN] len: RSAData length
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbCryptoVerifyUpdate(CMSCBB_CRYPTO_VRF_CTX vrfCtx, const CVB_BYTE *data, CVB_UINT32 len)
{
    CRYPTO_VRF *pVrf = (CRYPTO_VRF *)vrfCtx;

    if ((pVrf == CVB_NULL) || (data == CVB_NULL) || (len == 0)) {
        CMSCBB_LOG_ERR("input para is invalid.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    if (!EVP_VerifyUpdate(pVrf->md_ctx, data, len)) {
        CMSCBB_LOG_ERR("EVP_VerifyUpdate failed.\n");
        return CMSCBB_ERR_SYS_UNKNOWN;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbCryptoVerifyFinal
 * Description  : get RSAValidation results
 * Params
 * [IN] vrf_ctx: RSAValidation context
 * [IN] signature: RSASignature data
 * [IN] len: RSAData length
 * [OUT] r_result: return Validation results
 * Return Value : CMSCBB_ERROR_CODE
 */
CMSCBB_ERROR_CODE CmscbbCryptoVerifyFinal(CMSCBB_CRYPTO_VRF_CTX vrfCtx, const CVB_BYTE *signature, CVB_UINT32 len,
    CVB_INT *result)
{
    CMSCBB_ERROR_CODE ret;
    CRYPTO_VRF *pVrf = (CRYPTO_VRF *)vrfCtx;
    CVB_UINT32 nHashLen;
    CVB_BYTE *pbNew = NULL;
    int rc;

    if (result == CVB_NULL) {
        CMSCBB_LOG_ERR("r_result is null.\n");
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    if (pVrf == CVB_NULL || signature == CVB_NULL || pVrf->pub == NULL) {
        CMSCBB_LOG_ERR("in para is invalid.\n");
        *result = 0;
        return CMSCBB_ERR_CONTEXT_INVALID_PARAM;
    }

    /* 8位向上对齐 */
    nHashLen = ((len + sizeof(unsigned long) - 1) / sizeof(unsigned long)) * sizeof(unsigned long);
    if (len == nHashLen) {
        /* 获取RSA校验结果 */
        rc = EVP_VerifyFinal(pVrf->md_ctx, (const unsigned char *)signature, len, pVrf->pub);
    } else {
        /* 如果没对齐，前面填0 */
        ret = CmscbbMalloc((CVB_VOID **)&pbNew, nHashLen);
        if ((ret != CVB_SUCCESS) || (pbNew == NULL)) {
            CMSCBB_LOG_ERR("CmscbbMalloc failed.\n");
            return ret;
        }

        ret = memset_s(pbNew, nHashLen, 0, nHashLen);
        if (ret != 0) {
            CMSCBB_LOG_ERR("memset_s failed. (ret=%d)\n", ret);
            CmscbbFree(pbNew);
            pbNew = NULL;
            return ret;
        }

        ret = memcpy_s(pbNew + nHashLen - len, len, signature, len);
        if (ret != 0) {
            CMSCBB_LOG_ERR("memcpy_s failed. (ret=%d)\n", ret);
            CmscbbFree(pbNew);
            pbNew = NULL;
            return ret;
        }

        /* 获取RSA校验结果 */
        rc = EVP_VerifyFinal(pVrf->md_ctx, pbNew, nHashLen, pVrf->pub);
        CmscbbFree(pbNew);
        pbNew = NULL;
    }

    if (rc == 1) {
        *result = 1;
    } else {
        *result = 0;
    }

    return CVB_SUCCESS;
}

/*
 * Prototype    : CmscbbCryptoVerifyDestroyCtx
 * Description  : destroy RSAValidation context
 * Params
 * [IN] vrf_ctx: RSAValidation context
 * Return Value : CVB_VOID
 */
CVB_VOID CmscbbCryptoVerifyDestroyCtx(CMSCBB_CRYPTO_VRF_CTX vrfCtx)
{
    CRYPTO_VRF *pVrf = (CRYPTO_VRF *)vrfCtx;

    if (pVrf == CVB_NULL) {
        CMSCBB_LOG_ERR("in para is null.\n");
        return;
    }

    EVP_MD_CTX_free(pVrf->md_ctx);
    pVrf->md_ctx = NULL;
    EVP_PKEY_free(pVrf->pub);
    pVrf->pub = NULL;
    CmscbbFree(pVrf);
    pVrf = NULL;
    cvb_openssl_uninit();
    return;
}
