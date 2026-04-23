/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ACL_RT_CXX_H
#define ACL_RT_CXX_H

#include "acl_rt.h"

#if defined(__cplusplus)

namespace acl {

template <aclrtMemcpyKind kind>
static __inline__ aclError aclrtMemcpy(void *dst, size_t destMax, const void *src, size_t count)
{
    return ::aclrtMemcpy(dst, destMax, src, count, kind);
}

template <aclrtMemcpyKind kind>
static __inline__ aclError aclrtMemcpyAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(dst, destMax, src, count, kind, stream);
}

static __inline__ aclError aclrtMemcpyH2D(void *dst, size_t destMax, const void *src, size_t count)
{
    return ::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_DEVICE);
}

static __inline__ aclError aclrtMemcpyD2H(void *dst, size_t destMax, const void *src, size_t count)
{
    return ::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_DEVICE_TO_HOST);
}

static __inline__ aclError aclrtMemcpyH2H(void *dst, size_t destMax, const void *src, size_t count)
{
    return ::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_HOST);
}

static __inline__ aclError aclrtMemcpyD2D(void *dst, size_t destMax, const void *src, size_t count)
{
    return ::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_DEVICE_TO_DEVICE);
}

static __inline__ aclError aclrtMemcpyH2DAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_DEVICE, stream);
}

static __inline__ aclError aclrtMemcpyD2HAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(dst, destMax, src, count, ACL_MEMCPY_DEVICE_TO_HOST, stream);
}

static __inline__ aclError aclrtMemcpyH2HAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_HOST, stream);
}

static __inline__ aclError aclrtMemcpyD2DAsync(void *dst, size_t destMax, const void *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(dst, destMax, src, count, ACL_MEMCPY_DEVICE_TO_DEVICE, stream);
}

template <typename T>
static __inline__ aclError aclrtMemcpy(T *dst, size_t destMax, const T *src, size_t count, aclrtMemcpyKind kind)
{
    return ::aclrtMemcpy(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), kind);
}

template <typename T>
static __inline__ aclError aclrtMemcpyAsync(T *dst, size_t destMax, const T *src, size_t count, aclrtMemcpyKind kind, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), kind, stream);
}

template <typename T>
static __inline__ aclError aclrtMemcpyH2D(T *dst, size_t destMax, const T *src, size_t count)
{
    return ::aclrtMemcpy(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_HOST_TO_DEVICE);
}

template <typename T>
static __inline__ aclError aclrtMemcpyD2H(T *dst, size_t destMax, const T *src, size_t count)
{
    return ::aclrtMemcpy(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_DEVICE_TO_HOST);
}

template <typename T>
static __inline__ aclError aclrtMemcpyH2H(T *dst, size_t destMax, const T *src, size_t count)
{
    return ::aclrtMemcpy(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_HOST_TO_HOST);
}

template <typename T>
static __inline__ aclError aclrtMemcpyD2D(T *dst, size_t destMax, const T *src, size_t count)
{
    return ::aclrtMemcpy(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_DEVICE_TO_DEVICE);
}

template <typename T>
static __inline__ aclError aclrtMemcpyH2DAsync(T *dst, size_t destMax, const T *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_HOST_TO_DEVICE, stream);
}

template <typename T>
static __inline__ aclError aclrtMemcpyD2HAsync(T *dst, size_t destMax, const T *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_DEVICE_TO_HOST, stream);
}

template <typename T>
static __inline__ aclError aclrtMemcpyH2HAsync(T *dst, size_t destMax, const T *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_HOST_TO_HOST, stream);
}

template <typename T>
static __inline__ aclError aclrtMemcpyD2DAsync(T *dst, size_t destMax, const T *src, size_t count, aclrtStream stream)
{
    return ::aclrtMemcpyAsync(static_cast<void *>(dst), destMax, static_cast<const void *>(src), count * sizeof(T), ACL_MEMCPY_DEVICE_TO_DEVICE, stream);
}

}

#endif

#endif