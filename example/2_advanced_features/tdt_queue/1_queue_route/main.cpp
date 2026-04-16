/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <cstdint>
#include "acl/acl.h"
#include "acl/acl_tdt_queue.h"
#include "2_advanced_features/tdt_common_utils.h"
#include "utils.h"

namespace {
aclError CreateQueueWithAttr(const char *name, uint32_t depth, uint32_t *qid)
{
    if (qid == nullptr) {
        return ACL_ERROR_INVALID_PARAM;
    }

    acltdtQueueAttr *attr = acltdtCreateQueueAttr();
    if (attr == nullptr) {
        return ACL_ERROR_INVALID_PARAM;
    }

    aclError ret = acltdtSetQueueAttr(attr, ACL_TDT_QUEUE_DEPTH_UINT32, sizeof(depth), &depth);
    if ((ret == ACL_SUCCESS) && (name != nullptr)) {
        // ACL_TDT_QUEUE_NAME_PTR expects a pointer-sized payload that points to the queue name.
        const char *namePtr = name;
        ret = acltdtSetQueueAttr(attr, ACL_TDT_QUEUE_NAME_PTR, sizeof(namePtr), &namePtr);
    }
    if (ret == ACL_SUCCESS) {
        ret = acltdtCreateQueue(attr, qid);
    }

    (void)acltdtDestroyQueueAttr(attr);
    return ret;
}

aclError CreateQueue(const char *name, uint32_t depth, uint32_t *qid)
{
    aclError ret = CreateQueueWithAttr(name, depth, qid);
    if ((ret != ACL_ERROR_INVALID_PARAM) || (name == nullptr)) {
        return ret;
    }

    WARN_LOG(
        "CreateQueue with explicit name \"%s\" returned ACL_ERROR_INVALID_PARAM, retrying with an auto-generated "
        "queue name. This usually means the runtime rejected the fixed queue name, for example because a previous "
        "abnormal exit left a stale same-name queue behind.",
        name);
    return CreateQueueWithAttr(nullptr, depth, qid);
}

void UpdateFinalResultOnError(const char *apiName, aclError ret, int32_t &finalResult)
{
    if (ret == ACL_SUCCESS) {
        return;
    }
    ERROR_LOG("Operation failed: %s returned error code %d", apiName, static_cast<int32_t>(ret));
    finalResult = -1;
}

} // namespace

int main()
{
    const int32_t deviceId = 0;
    uint32_t srcQid = 0;
    uint32_t dstQid = 0;
    bool aclInitialized = false;
    bool deviceSet = false;
    bool srcQueueCreated = false;
    bool dstQueueCreated = false;
    bool routeAdded = false;
    bool bindAttempted = false;
    acltdtQueueRoute *route = nullptr;
    acltdtQueueRouteList *bindList = nullptr;
    acltdtQueueRouteQueryInfo *queryInfo = nullptr;
    acltdtQueueRouteList *queryList = nullptr;

    const int32_t result = [&]() -> int32_t {
        CHECK_ERROR(aclInit(nullptr));
        aclInitialized = true;
        CHECK_ERROR(aclrtSetDevice(deviceId));
        deviceSet = true;

        aclError ret = CreateQueue("route_src_queue", 4, &srcQid);
        if (ret != ACL_SUCCESS) {
            ERROR_LOG(
                "Operation failed: CreateQueue(\"route_src_queue\", 4, &srcQid) returned error code %d",
                static_cast<int32_t>(ret));
            return -1;
        }
        srcQueueCreated = true;

        ret = CreateQueue("route_dst_queue", 4, &dstQid);
        if (ret != ACL_SUCCESS) {
            ERROR_LOG(
                "Operation failed: CreateQueue(\"route_dst_queue\", 4, &dstQid) returned error code %d",
                static_cast<int32_t>(ret));
            return -1;
        }
        dstQueueCreated = true;

        route = acltdtCreateQueueRoute(srcQid, dstQid);
        if (!tdt::CheckNotNull(route, "acltdtCreateQueueRoute")) {
            return -1;
        }

        bindList = acltdtCreateQueueRouteList();
        if (!tdt::CheckNotNull(bindList, "acltdtCreateQueueRouteList")) {
            return -1;
        }
        CHECK_ERROR(acltdtAddQueueRoute(bindList, route));
        routeAdded = true;
        bindAttempted = true;
        CHECK_ERROR(acltdtBindQueueRoutes(bindList));

        queryInfo = acltdtCreateQueueRouteQueryInfo();
        if (!tdt::CheckNotNull(queryInfo, "acltdtCreateQueueRouteQueryInfo")) {
            return -1;
        }

        acltdtQueueRouteQueryMode mode = ACL_TDT_QUEUE_ROUTE_QUERY_SRC_AND_DST;
        CHECK_ERROR(acltdtSetQueueRouteQueryInfo(
            queryInfo,
            ACL_TDT_QUEUE_ROUTE_QUERY_MODE_ENUM,
            sizeof(mode),
            &mode));
        CHECK_ERROR(acltdtSetQueueRouteQueryInfo(
            queryInfo,
            ACL_TDT_QUEUE_ROUTE_QUERY_SRC_ID_UINT32,
            sizeof(srcQid),
            &srcQid));
        CHECK_ERROR(acltdtSetQueueRouteQueryInfo(
            queryInfo,
            ACL_TDT_QUEUE_ROUTE_QUERY_DST_ID_UINT32,
            sizeof(dstQid),
            &dstQid));

        queryList = acltdtCreateQueueRouteList();
        if (!tdt::CheckNotNull(queryList, "acltdtCreateQueueRouteList(query)")) {
            return -1;
        }
        CHECK_ERROR(acltdtQueryQueueRoutes(queryInfo, queryList));

        const size_t routeNum = acltdtGetQueueRouteNum(queryList);
        INFO_LOG("Queried route count: %zu", routeNum);

        if (routeNum > 0) {
            acltdtQueueRoute *routeView = acltdtCreateQueueRoute(srcQid, dstQid);
            if (!tdt::CheckNotNull(routeView, "routeView")) {
                return -1;
            }

            aclError ret = acltdtGetQueueRoute(queryList, 0, routeView);
            if (ret != ACL_SUCCESS) {
                (void)acltdtDestroyQueueRoute(routeView);
                ERROR_LOG("Operation failed: acltdtGetQueueRoute(queryList, 0, routeView) returned error code %d",
                    static_cast<int32_t>(ret));
                return -1;
            }

            uint32_t queriedSrc = 0;
            uint32_t queriedDst = 0;
            int32_t queriedStatus = 0;
            size_t paramSize = 0;

            ret = acltdtGetQueueRouteParam(
                routeView,
                ACL_TDT_QUEUE_ROUTE_SRC_UINT32,
                sizeof(queriedSrc),
                &paramSize,
                &queriedSrc);
            if (ret != ACL_SUCCESS) {
                (void)acltdtDestroyQueueRoute(routeView);
                ERROR_LOG(
                    "Operation failed: acltdtGetQueueRouteParam(routeView, ACL_TDT_QUEUE_ROUTE_SRC_UINT32, "
                    "sizeof(queriedSrc), &paramSize, &queriedSrc) returned error code %d",
                    static_cast<int32_t>(ret));
                return -1;
            }

            ret = acltdtGetQueueRouteParam(
                routeView,
                ACL_TDT_QUEUE_ROUTE_DST_UINT32,
                sizeof(queriedDst),
                &paramSize,
                &queriedDst);
            if (ret != ACL_SUCCESS) {
                (void)acltdtDestroyQueueRoute(routeView);
                ERROR_LOG(
                    "Operation failed: acltdtGetQueueRouteParam(routeView, ACL_TDT_QUEUE_ROUTE_DST_UINT32, "
                    "sizeof(queriedDst), &paramSize, &queriedDst) returned error code %d",
                    static_cast<int32_t>(ret));
                return -1;
            }

            ret = acltdtGetQueueRouteParam(
                routeView,
                ACL_TDT_QUEUE_ROUTE_STATUS_INT32,
                sizeof(queriedStatus),
                &paramSize,
                &queriedStatus);
            if (ret != ACL_SUCCESS) {
                (void)acltdtDestroyQueueRoute(routeView);
                ERROR_LOG(
                    "Operation failed: acltdtGetQueueRouteParam(routeView, ACL_TDT_QUEUE_ROUTE_STATUS_INT32, "
                    "sizeof(queriedStatus), &paramSize, &queriedStatus) returned error code %d",
                    static_cast<int32_t>(ret));
                return -1;
            }

            INFO_LOG("Route: src=%u dst=%u status=%d", queriedSrc, queriedDst, queriedStatus);
            CHECK_ERROR(acltdtDestroyQueueRoute(routeView));
        }
        return 0;
    }();

    int32_t finalResult = result;
    if (bindAttempted && routeAdded && (bindList != nullptr)) {
        UpdateFinalResultOnError(
            "acltdtUnbindQueueRoutes(bindList)",
            acltdtUnbindQueueRoutes(bindList),
            finalResult);
    }
    if (queryList != nullptr) {
        UpdateFinalResultOnError(
            "acltdtDestroyQueueRouteList(queryList)",
            acltdtDestroyQueueRouteList(queryList),
            finalResult);
    }
    if (queryInfo != nullptr) {
        UpdateFinalResultOnError(
            "acltdtDestroyQueueRouteQueryInfo(queryInfo)",
            acltdtDestroyQueueRouteQueryInfo(queryInfo),
            finalResult);
    }
    if (bindList != nullptr) {
        UpdateFinalResultOnError(
            "acltdtDestroyQueueRouteList(bindList)",
            acltdtDestroyQueueRouteList(bindList),
            finalResult);
    }
    if (route != nullptr) {
        UpdateFinalResultOnError("acltdtDestroyQueueRoute(route)", acltdtDestroyQueueRoute(route), finalResult);
    }
    if (dstQueueCreated) {
        UpdateFinalResultOnError("acltdtDestroyQueue(dstQid)", acltdtDestroyQueue(dstQid), finalResult);
    }
    if (srcQueueCreated) {
        UpdateFinalResultOnError("acltdtDestroyQueue(srcQid)", acltdtDestroyQueue(srcQid), finalResult);
    }
    if (deviceSet) {
        UpdateFinalResultOnError(
            "aclrtResetDeviceForce(deviceId)",
            aclrtResetDeviceForce(deviceId),
            finalResult);
    }
    if (aclInitialized) {
        UpdateFinalResultOnError("aclFinalize()", aclFinalize(), finalResult);
    }
    if (finalResult == 0) {
        INFO_LOG("Run the queue_route sample successfully.");
    }
    return finalResult;
}
