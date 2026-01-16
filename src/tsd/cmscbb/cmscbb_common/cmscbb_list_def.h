/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef H_CMSCBB_LIST_DEF_H
#define H_CMSCBB_LIST_DEF_H
#include "cmscbb_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define CVB_LIST_MAX_COUNT 16

#define LIST_OF(elem) LIST_TYPE_##elem
#define DECLARE_LIST_OF(elem)           \
    typedef struct list_type_##elem {   \
        CVB_UINT32 num;                 \
        elem* data[CVB_LIST_MAX_COUNT]; \
    } LIST_TYPE_##elem

#define SEQUENCE_OF LIST_OF

typedef struct CmscbbListDummySt {
    CVB_UINT32 num;
    CVB_VOID* data[CVB_LIST_MAX_COUNT];
} CmscbbListDummy;

#define SET_OF(elem) SET_TYPE_##elem
#define DECLARE_SET_OF(elem, capacity) \
    typedef struct set_type_##elem {   \
        CVB_UINT32 num;                \
        elem data[(capacity)];         \
    } SET_TYPE_##elem

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* H_CMSCBB_LIST_DEF_H */
