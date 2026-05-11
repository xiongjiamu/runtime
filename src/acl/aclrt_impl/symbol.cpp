/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "acl_rt_impl.h"
#include "runtime/rt_inner_symbols.h"
#include "runtime/mem.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"

namespace {
// 对标 CUDA: cudaMemcpyFromSymbol 仅支持 cudaMemcpyDeviceToHost 和 cudaMemcpyDefault
aclError MemcpyFromSymbolKindCheck(const aclrtMemcpyKind kind, rtMemcpyKind_t &rtKind)
{
    switch (kind) {
        case ACL_MEMCPY_DEVICE_TO_HOST:
            rtKind = RT_MEMCPY_DEVICE_TO_HOST;
            return ACL_SUCCESS;
        case ACL_MEMCPY_DEFAULT:
            rtKind = RT_MEMCPY_DEFAULT;
            return ACL_SUCCESS;
        default:
            ACL_LOG_ERROR("[Check][MemcpyFromSymbolKind]kind[%d] must be ACL_MEMCPY_DEVICE_TO_HOST or ACL_MEMCPY_DEFAULT",
                static_cast<int32_t>(kind));
            acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
                std::vector<const char *>({"param", "value", "reason"}),
                std::vector<const char *>({"kind", std::to_string(kind).c_str(),
                "MemcpyFromSymbol kind must be ACL_MEMCPY_DEVICE_TO_HOST or ACL_MEMCPY_DEFAULT."}));
            return ACL_ERROR_INVALID_PARAM;
    }
}

// 对标 CUDA: cudaMemcpyToSymbol 仅支持 cudaMemcpyHostToDevice 和 cudaMemcpyDefault
aclError MemcpyToSymbolKindCheck(const aclrtMemcpyKind kind, rtMemcpyKind_t &rtKind)
{
    switch (kind) {
        case ACL_MEMCPY_HOST_TO_DEVICE:
            rtKind = RT_MEMCPY_HOST_TO_DEVICE;
            return ACL_SUCCESS;
        case ACL_MEMCPY_DEFAULT:
            rtKind = RT_MEMCPY_DEFAULT;
            return ACL_SUCCESS;
        default:
            ACL_LOG_ERROR("[Check][MemcpyToSymbolKind]kind[%d] must be ACL_MEMCPY_HOST_TO_DEVICE or ACL_MEMCPY_DEFAULT",
                static_cast<int32_t>(kind));
            acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
                std::vector<const char *>({"param", "value", "reason"}),
                std::vector<const char *>({"kind", std::to_string(kind).c_str(),
                "MemcpyToSymbol kind must be ACL_MEMCPY_HOST_TO_DEVICE or ACL_MEMCPY_DEFAULT."}));
            return ACL_ERROR_INVALID_PARAM;
    }
}
}

aclError aclrtGetSymbolAddressImpl(const void *symbol, void **devPtr)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetSymbolAddress);
    ACL_LOG_DEBUG("start to execute aclrtGetSymbolAddress");

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(devPtr);

    size_t size = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, devPtr, &size);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtGetSymbolSizeImpl(const void *symbol, size_t *size)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetSymbolSize);
    ACL_LOG_DEBUG("start to execute aclrtGetSymbolSize");

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(size);

    void *devPtr = nullptr;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, size);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtMemcpyFromSymbolImpl(void *dst, size_t dstMax, const void *symbol,
                                    size_t count, size_t offset, aclrtMemcpyKind kind)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtMemcpyFromSymbol);
    ACL_LOG_DEBUG("start to execute aclrtMemcpyFromSymbol, count = %zu, offset = %zu", count, offset);

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dst);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_POSITIVE(count);
    ACL_REQUIRES_POSITIVE(dstMax);

    if (count > dstMax) {
        ACL_LOG_ERROR("[Check][Count]count[%zu] must be smaller than dstMax[%zu]", count, dstMax);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"count", std::to_string(count).c_str(), "must be smaller than dstMax"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    rtMemcpyKind_t rtKind = RT_MEMCPY_DEVICE_TO_HOST;
    const aclError aclErr = MemcpyFromSymbolKindCheck(kind, rtKind);
    if (aclErr != ACL_SUCCESS) {
        return aclErr;
    }

    void *devPtr = nullptr;
    size_t symbolSize = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, &symbolSize);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if ((offset + count) > symbolSize) {
        ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]",
            offset, count, symbolSize);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"offset+count", std::to_string(offset + count).c_str(),
            "must be <= symbolSize"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    void *srcAddr = static_cast<void *>(static_cast<uint8_t *>(devPtr) + offset);
    const rtError_t copyErr = rtMemcpy(dst, dstMax, srcAddr, count, rtKind);
    if (copyErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtMemcpy failed, runtime result = %d", copyErr);
        return ACL_GET_ERRCODE_RTS(copyErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtMemcpyFromSymbolAsyncImpl(void *dst, size_t dstMax, const void *symbol,
                                         size_t count, size_t offset, aclrtMemcpyKind kind,
                                         aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtMemcpyFromSymbolAsync);
    ACL_LOG_DEBUG("start to execute aclrtMemcpyFromSymbolAsync, count = %zu, offset = %zu", count, offset);

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dst);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_POSITIVE(count);
    ACL_REQUIRES_POSITIVE(dstMax);

    if (count > dstMax) {
        ACL_LOG_ERROR("[Check][Count]count[%zu] must be smaller than dstMax[%zu]", count, dstMax);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"count", std::to_string(count).c_str(), "must be smaller than dstMax"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    rtMemcpyKind_t rtKind = RT_MEMCPY_DEVICE_TO_HOST;
    const aclError aclErr = MemcpyFromSymbolKindCheck(kind, rtKind);
    if (aclErr != ACL_SUCCESS) {
        return aclErr;
    }

    void *devPtr = nullptr;
    size_t symbolSize = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, &symbolSize);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if ((offset + count) > symbolSize) {
        ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]",
            offset, count, symbolSize);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"offset+count", std::to_string(offset + count).c_str(),
            "must be <= symbolSize"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    void *srcAddr = static_cast<void *>(static_cast<uint8_t *>(devPtr) + offset);
    const rtError_t copyErr = rtMemcpyAsync(dst, dstMax, srcAddr, count, rtKind, stream);
    if (copyErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtMemcpyAsync failed, runtime result = %d", copyErr);
        return ACL_GET_ERRCODE_RTS(copyErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtMemcpyToSymbolImpl(const void *symbol, const void *src,
                                  size_t count, size_t offset, aclrtMemcpyKind kind)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtMemcpyToSymbol);
    ACL_LOG_DEBUG("start to execute aclrtMemcpyToSymbol, count = %zu, offset = %zu", count, offset);

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(src);
    ACL_REQUIRES_POSITIVE(count);

    rtMemcpyKind_t rtKind = RT_MEMCPY_HOST_TO_DEVICE;
    const aclError aclErr = MemcpyToSymbolKindCheck(kind, rtKind);
    if (aclErr != ACL_SUCCESS) {
        return aclErr;
    }

    void *devPtr = nullptr;
    size_t symbolSize = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, &symbolSize);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if ((offset + count) > symbolSize) {
        ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]",
            offset, count, symbolSize);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"offset+count", std::to_string(offset + count).c_str(),
            "must be <= symbolSize"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    void *dstAddr = static_cast<void *>(static_cast<uint8_t *>(devPtr) + offset);
    const rtError_t copyErr = rtMemcpy(dstAddr, symbolSize - offset, src, count, rtKind);
    if (copyErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtMemcpy failed, runtime result = %d", copyErr);
        return ACL_GET_ERRCODE_RTS(copyErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtMemcpyToSymbolAsyncImpl(const void *symbol, const void *src,
                                       size_t count, size_t offset, aclrtMemcpyKind kind,
                                       aclrtStream stream)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtMemcpyToSymbolAsync);
    ACL_LOG_DEBUG("start to execute aclrtMemcpyToSymbolAsync, count = %zu, offset = %zu", count, offset);

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(src);
    ACL_REQUIRES_POSITIVE(count);

    rtMemcpyKind_t rtKind = RT_MEMCPY_HOST_TO_DEVICE;
    const aclError aclErr = MemcpyToSymbolKindCheck(kind, rtKind);
    if (aclErr != ACL_SUCCESS) {
        return aclErr;
    }

    void *devPtr = nullptr;
    size_t symbolSize = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, &symbolSize);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if ((offset + count) > symbolSize) {
        ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]",
            offset, count, symbolSize);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"offset+count", std::to_string(offset + count).c_str(),
            "must be <= symbolSize"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    void *dstAddr = static_cast<void *>(static_cast<uint8_t *>(devPtr) + offset);
    const rtError_t copyErr = rtMemcpyAsync(dstAddr, symbolSize - offset, src, count, rtKind, stream);
    if (copyErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtMemcpyAsync failed, runtime result = %d", copyErr);
        return ACL_GET_ERRCODE_RTS(copyErr);
    }
    return ACL_SUCCESS;
}