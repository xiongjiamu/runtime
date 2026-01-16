/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef _CMSCBB_SDK_IMPL_OPSSL_H_
#define _CMSCBB_SDK_IMPL_OPSSL_H_

#ifdef BUILD_IN_VERIFY_TOOL

/* log definition */
#define CMSCBB_LOG_ERR(format...)
#define CMSCBB_LOG_WARN(format...)
#define CMSCBB_LOG_INFO(format...)
#define CMSCBB_LOG_DEBUG(format...)
#define CMSCBB_LOG_EVENT(format...)

#else
#define MODULE_PKICMS "pkicms"

#define CMSCBB_LOG_ERR(fmt, ...)
#define CMSCBB_LOG_WARN(fmt, ...)
#define CMSCBB_LOG_INFO(fmt, ...)
#define CMSCBB_LOG_DEBUG(fmt, ...)
#define CMSCBB_LOG_EVENT(fmt, ...)
#endif

#define CHECK_ARGS_RETURN_IF_NULL_WITH_PRINTF(arg, errMsg) do {                                                   \
        if ((arg) == NULL) {                               \
            printf(errMsg);                                \
            return CVB_FALSE;                              \
        }                                                  \
    } while (0)

#endif
