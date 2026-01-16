/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef H_CMSCBB_LIST_H
#define H_CMSCBB_LIST_H
#include "cmscbb_list_def.h"
#include "cmscbb_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*
 * Prototype    : CmscbbListFreeCallback
 * Description  : function type of free list item callback
 * Params
 *   [IN] CVB_VOID*: function pointer
 * Return Value : CVB_VOID
 *   Date              Author     Modification
 *   2015/11/10 17:31  tangzonglei  Create
 */
typedef CVB_VOID (*CmscbbListFreeCallback)(CVB_VOID*);

/*
 * Prototype    : CmscbbListItemCmpCallback
 * Description  : function type of list search and sort callback
 * Params
 *   [IN] pExpect: expect function
 *   [IN] pActual: actual
 * Return Value : typedef CVB_INT
 *   Date              Author     Modification
 *   2015/11/10 18:05  tangzonglei  Create
 */
typedef CVB_INT (*CmscbbListItemCmpCallback)(const CVB_VOID* expect, const CVB_VOID* actual);

/*
 * Prototype    : CmscbbListAdd
 * Description  : add item into list.
 * Params
 *   [IN] pList: cmscbb list
 *   [IN] pItem: cms item object
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 17:30  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbListAdd(CmscbbListDummy* list, CVB_VOID* item);

/*
 * Prototype    : CmscbbListSort
 * Description  : sort items in the list.
 * Params
 *   [IN] pList: cmscbb list
 *   [IN] cmpCb:compare callback
 * Return Value : CMSCBB_ERROR_CODE
 *   Date              Author     Modification
 *   2015/11/10 17:30  tangzonglei  Create
 */
CMSCBB_ERROR_CODE CmscbbListSort(CmscbbListDummy* list, CmscbbListItemCmpCallback cmpCb);

/*
 * Prototype    : CmscbbListFree
 * Description  : free the list.
 * Params
 *   [IN] pList: cmscbb list
 *   [IN] freeCb: free callback
 * Return Value : CVB_VOID
 * Remarks      : all items in the list will be free through callback.
 *   Date              Author     Modification
 *   2015/11/10 17:30  tangzonglei  Create
 */
CVB_VOID CmscbbListFree(CmscbbListDummy* list, CmscbbListFreeCallback freeCb);

#define CMSCBB_LIST_ADD(list, pItem) CmscbbListAdd((CmscbbListDummy*)(CVB_VOID*)(list), pItem)
#define CMSCBB_LIST_SORT(list, cmp_cb) CmscbbListSort((CmscbbListDummy*)(CVB_VOID*)(list), (CmscbbListItemCmpCallback)(cmp_cb))
#define CMSCBB_LIST_FREE(list, free_cb) CmscbbListFree((CmscbbListDummy*)(CVB_VOID*)(list), (CmscbbListFreeCallback)(free_cb))

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_CMSCBB_LIST_H */
