/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ACL_UTILS_DATA_TYPE_UTILS_H
#define ACL_UTILS_DATA_TYPE_UTILS_H

#include <unordered_map>
#include "acl/acl_base.h"
#include "acl/acl_rt.h"
#include "runtime/base.h"

namespace acl {

inline const char* GetDataTypeDesc(aclDataType type) {
    static const std::unordered_map<aclDataType, const char*> dataTypeDescMap = {
        {ACL_DT_UNDEFINED,  "ACL_DT_UNDEFINED"},
        {ACL_FLOAT,         "ACL_FLOAT"},
        {ACL_FLOAT16,       "ACL_FLOAT16"},
        {ACL_INT8,          "ACL_INT8"},
        {ACL_INT32,         "ACL_INT32"},
        {ACL_UINT8,         "ACL_UINT8"},
        {ACL_INT16,         "ACL_INT16"},
        {ACL_UINT16,        "ACL_UINT16"},
        {ACL_UINT32,        "ACL_UINT32"},
        {ACL_INT64,         "ACL_INT64"},
        {ACL_UINT64,        "ACL_UINT64"},
        {ACL_DOUBLE,        "ACL_DOUBLE"},
        {ACL_BOOL,          "ACL_BOOL"},
        {ACL_STRING,        "ACL_STRING"},
        {ACL_COMPLEX64,     "ACL_COMPLEX64"},
        {ACL_COMPLEX128,    "ACL_COMPLEX128"},
        {ACL_BF16,          "ACL_BF16"},
        {ACL_INT4,          "ACL_INT4"},
        {ACL_UINT1,         "ACL_UINT1"},
        {ACL_COMPLEX32,     "ACL_COMPLEX32"},
        {ACL_HIFLOAT8,      "ACL_HIFLOAT8"},
        {ACL_FLOAT8_E5M2,   "ACL_FLOAT8_E5M2"},
        {ACL_FLOAT8_E4M3FN, "ACL_FLOAT8_E4M3FN"},
        {ACL_FLOAT8_E8M0,   "ACL_FLOAT8_E8M0"},
        {ACL_FLOAT6_E3M2,   "ACL_FLOAT6_E3M2"},
        {ACL_FLOAT6_E2M3,   "ACL_FLOAT6_E2M3"},
        {ACL_FLOAT4_E2M1,   "ACL_FLOAT4_E2M1"},
        {ACL_FLOAT4_E1M2,   "ACL_FLOAT4_E1M2"},
    };

    auto it = dataTypeDescMap.find(type);
    return (it != dataTypeDescMap.end()) ? it->second : "UNKNOWN";
}

inline const char* GetMemcpyKindDesc(aclrtMemcpyKind kind) {
    static const std::unordered_map<aclrtMemcpyKind, const char*> memcpyKindDescMap = {
        {ACL_MEMCPY_HOST_TO_HOST,         "ACL_MEMCPY_HOST_TO_HOST"},
        {ACL_MEMCPY_HOST_TO_DEVICE,       "ACL_MEMCPY_HOST_TO_DEVICE"},
        {ACL_MEMCPY_DEVICE_TO_HOST,       "ACL_MEMCPY_DEVICE_TO_HOST"},
        {ACL_MEMCPY_DEVICE_TO_DEVICE,     "ACL_MEMCPY_DEVICE_TO_DEVICE"},
        {ACL_MEMCPY_DEFAULT,              "ACL_MEMCPY_DEFAULT"},
        {ACL_MEMCPY_HOST_TO_BUF_TO_DEVICE, "ACL_MEMCPY_HOST_TO_BUF_TO_DEVICE"},
    };

    auto it = memcpyKindDescMap.find(kind);
    return (it != memcpyKindDescMap.end()) ? it->second : "UNKNOWN";
}

inline const char* GetExceptionExpandTypeDesc(rtExceptionExpandType_t type) {
    static const std::unordered_map<rtExceptionExpandType_t, const char*> exceptionExpandTypeDescMap = {
        {RT_EXCEPTION_INVALID,   "RT_EXCEPTION_INVALID"},
        {RT_EXCEPTION_FFTS_PLUS, "RT_EXCEPTION_FFTS_PLUS"},
        {RT_EXCEPTION_AICORE,    "RT_EXCEPTION_AICORE"},
        {RT_EXCEPTION_UB,        "RT_EXCEPTION_UB"},
        {RT_EXCEPTION_CCU,       "RT_EXCEPTION_CCU"},
        {RT_EXCEPTION_FUSION,    "RT_EXCEPTION_FUSION"},
    };

    auto it = exceptionExpandTypeDescMap.find(type);
    return (it != exceptionExpandTypeDescMap.end()) ? it->second : "UNKNOWN";
}

inline const char* GetGroupAttrDesc(aclrtGroupAttr attr) {
    static const std::unordered_map<aclrtGroupAttr, const char*> groupAttrDescMap = {
        {ACL_GROUP_AICORE_INT,  "ACL_GROUP_AICORE_INT"},
        {ACL_GROUP_AIV_INT,     "ACL_GROUP_AIV_INT"},
        {ACL_GROUP_AIC_INT,     "ACL_GROUP_AIC_INT"},
        {ACL_GROUP_SDMANUM_INT, "ACL_GROUP_SDMANUM_INT"},
        {ACL_GROUP_ASQNUM_INT,  "ACL_GROUP_ASQNUM_INT"},
        {ACL_GROUP_GROUPID_INT, "ACL_GROUP_GROUPID_INT"},
    };

    auto it = groupAttrDescMap.find(attr);
    return (it != groupAttrDescMap.end()) ? it->second : "UNKNOWN";
}

inline const char* GetTsIdDesc(aclrtTsId tsId) {
    static const std::unordered_map<aclrtTsId, const char*> tsIdDescMap = {
        {ACL_TS_ID_AICORE,   "ACL_TS_ID_AICORE"},
        {ACL_TS_ID_AIVECTOR, "ACL_TS_ID_AIVECTOR"},
        {ACL_TS_ID_RESERVED, "ACL_TS_ID_RESERVED"},
    };

    auto it = tsIdDescMap.find(tsId);
    return (it != tsIdDescMap.end()) ? it->second : "UNKNOWN";
}

} // namespace acl

#endif // ACL_UTILS_DATA_TYPE_UTILS_H