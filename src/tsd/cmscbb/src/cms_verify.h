/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMS_VERIFY_H
#define H_CMS_VERIFY_H
#include "../cmscbb_common/cmscbb_def.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef enum {
    CMSCBB_P7_TYPE_TS = 0,
    CMSCBB_P7_TYPE_VOUCHER = 1,
    CMSCBB_P7_TYPE_CODE = 2,
} CmscbbP7TypeUsage;

/*
 * Prototype    : InternalFreeMdInfo
 * Description  : free CMSCBB_VERIFY_DIGEST_INFO
 * Params
 *   [IN] digestInfo: verify digest info
 * Return Value : CVB_VOID
 *   Date              Author     Modification
 *   2015/11/10 14:52  tangzonglei  Create
 */
CVB_STATIC CVB_VOID InternalFreeMdInfo(CmscbbVerifyDigestInfo* digestInfo);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* H_CMS_VERIFY_H */
