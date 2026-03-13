/**
Copyright (c) 2026 Huawei Technologies Co., Ltd.
This program is free software, you can redistribute it and/or modify it under the terms and conditions of
CANN Open Software License Agreement Version 2.0 (the "License").
Please refer to the License for details. You may not use this file except in compliance with the License.
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
See LICENSE in the root of the software repository for the full text of the License.
*/
#ifndef RUNTIME_INTERNAL_H
#define RUNTIME_INTERNAL_H

#include <atomic>
#include <cstdint>
#include <cinttypes>
#include <new>
#include <map>
#include <vector>
#include "base.hpp"

namespace cce {
namespace runtime {

// Magic Constants
constexpr uint64_t RT_MODEL_MAGIC     = 0x4D4F444Cull; // MODL
constexpr uint64_t RT_LABEL_MAGIC     = 0x4C41424Cull; // LABL
constexpr uint64_t RT_STREAM_MAGIC    = 0x5354524Dull; // STRM
constexpr uint64_t RT_EVENT_MAGIC     = 0x45564E54ull; // EVNT
constexpr uint64_t RT_NOTIFY_MAGIC    = 0x4E544659ull; // NTFY
constexpr uint64_t RT_CNTNOTIFY_MAGIC = 0x434E5446ull; // CNTF

template <typename T>
struct RtMagicTraits;

#define REGISTER_RT_MAGIC(Type, MagicValue) \
template <>                                 \
struct RtMagicTraits<Type> {                \
    static constexpr uint64_t value = MagicValue; \
};

class Model;
class Label;
class Stream;
class Event;
class Notify;
class CntNotify;

// Register all magic constants
REGISTER_RT_MAGIC(Model,     RT_MODEL_MAGIC)
REGISTER_RT_MAGIC(Label,     RT_LABEL_MAGIC)
REGISTER_RT_MAGIC(Stream,    RT_STREAM_MAGIC)
REGISTER_RT_MAGIC(Event,     RT_EVENT_MAGIC)
REGISTER_RT_MAGIC(Notify,    RT_NOTIFY_MAGIC)
REGISTER_RT_MAGIC(CntNotify, RT_CNTNOTIFY_MAGIC)

/**
 * @ingroup
 * @brief Generic inner object shared by runtime resource handles.
 */
struct rtInnerObject {
    std::atomic<uint64_t> magic;
    void *object;
};

static inline const char *GetResourceNameByMagic(const uint64_t magic)
{
    static const std::map<uint64_t, const char *> kResourceNameMap = {
        {RT_MODEL_MAGIC, "model"},
        {RT_LABEL_MAGIC, "label"},
        {RT_STREAM_MAGIC, "stream"},
        {RT_EVENT_MAGIC, "event"},
        {RT_NOTIFY_MAGIC, "notify"},
        {RT_CNTNOTIFY_MAGIC, "cntnotify"},
    };

    const auto it = kResourceNameMap.find(magic);
    return it != kResourceNameMap.end() ? it->second : "unknown";
}

// Validate inner object by magic constant
static inline rtError_t ValidateInnerObject(const void *handle, const uint64_t expectedMagic)
{
    const char * const objectName = GetResourceNameByMagic(expectedMagic);
    const auto * const innerObject = static_cast<const rtInnerObject *>(handle);
    const uint64_t actualMagic = innerObject->magic.load();

    if (actualMagic != expectedMagic) {
        RT_LOG(RT_LOG_ERROR, "Validate %s failed, magic mismatch, expected=%#" PRIx64 ", actual=%#" PRIx64 ". %s",
               objectName, expectedMagic, actualMagic, (actualMagic == 0 ? "(Already destroyed)" : ""));
        return RT_ERROR_INVALID_VALUE; 
    }
    return RT_ERROR_NONE;
}

// Init Handle
template <typename T>
rtError_t InitInnerHandle(T *realObj, void **handle)
{
    if (handle == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }
    auto *inner = new (std::nothrow) rtInnerObject();
    if (inner == nullptr) {
        return RT_ERROR_MEMORY_ALLOCATION;
    }
    inner->magic.store(RtMagicTraits<T>::value);
    inner->object = static_cast<void *>(realObj);
    
    *handle = static_cast<void *>(inner);
    return RT_ERROR_NONE;
}

// Validate object
template <typename T>
rtError_t GetValidatedObject(void *handle, T *&outRealObj, bool defaultObject = false)
{
    if (handle == nullptr) {
        if (defaultObject) {
            outRealObj = nullptr; // support default object
            return RT_ERROR_NONE;
        }
        RT_LOG(RT_LOG_ERROR, "Check param failed, handle can not be null.");
        return RT_ERROR_INVALID_VALUE;
    }
    constexpr uint64_t expectedMagic = RtMagicTraits<T>::value;
    const rtError_t ret = ValidateInnerObject(handle, expectedMagic);
    if (ret != RT_ERROR_NONE) {
        return ret;
    }
    const auto *inner = static_cast<const rtInnerObject *>(handle);
    outRealObj = static_cast<T *>(inner->object);
    return RT_ERROR_NONE;
}

template <typename T, typename HandleT>
rtError_t GetValidatedObjectArray(HandleT *handles, size_t count, std::vector<T *> &outRealObjs)
{
    outRealObjs.clear();
    if ((count == 0U) || (count > static_cast<size_t>(MAX_UINT16_NUM))) {
        return RT_ERROR_NONE;
    }
    if (handles == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Check param failed, handle array can not be null.");
        return RT_ERROR_INVALID_VALUE;
    }

    outRealObjs.reserve(count);
    for (size_t i = 0U; i < count; ++i) {
        T *realObj = nullptr;
        const rtError_t ret = GetValidatedObject<T>(handles[i], realObj);
        if (ret != RT_ERROR_NONE) {
            return ret;
        }
        outRealObjs.push_back(realObj);
    }
    return RT_ERROR_NONE;
}

// Disable handle
template <typename T>
rtError_t InvalidateInnerHandle(void *handle)
{
    if (handle == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    auto *inner = static_cast<rtInnerObject *>(handle);
    constexpr uint64_t expectedMagic = RtMagicTraits<T>::value;

    uint64_t oldMagic = expectedMagic;
    if (!inner->magic.compare_exchange_strong(oldMagic, 0U)) {
        return RT_ERROR_INVALID_VALUE;
    }
    return RT_ERROR_NONE;
}

template <typename T>
rtError_t RollbackInnerHandle(void *handle)
{
    if (handle == nullptr) {
        return RT_ERROR_INVALID_VALUE;
    }

    auto *inner = static_cast<rtInnerObject *>(handle);
    constexpr uint64_t expectedMagic = RtMagicTraits<T>::value;

    uint64_t oldMagic = 0U;
    if (!inner->magic.compare_exchange_strong(oldMagic, expectedMagic)) {
        return RT_ERROR_INVALID_VALUE;
    }
    return RT_ERROR_NONE;
}

 #define RT_GET_AND_VALIDATE_OBJECT(_handle, _Type, _outPtr, ...)          \
    _Type *_outPtr = nullptr;                                              \
    do {                                                                   \
        const rtError_t _ret =                                             \
            cce::runtime::GetValidatedObject<_Type>((_handle), (_outPtr), ##__VA_ARGS__); \
        if (_ret != RT_ERROR_NONE) {                                       \
            ERROR_RETURN_WITH_EXT_ERRCODE(_ret);                           \
        }                                                                  \
    } while (false)

#define RT_GET_AND_VALIDATE_OBJECT_ARRAY(_handles, _count, _Type, _outVec)   \
    std::vector<_Type *> _outVec;                                            \
    do {                                                                     \
        const rtError_t _ret =                                               \
            cce::runtime::GetValidatedObjectArray<_Type>((_handles), (_count), (_outVec)); \
        if (_ret != RT_ERROR_NONE) {                                         \
            ERROR_RETURN_WITH_EXT_ERRCODE(_ret);                             \
        }                                                                    \
    } while (false)

} // namespace runtime
} // namespace cce

#endif // RUNTIME_INTERNAL_H
