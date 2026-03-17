/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "api_error.hpp"
#include "osal.hpp"
#include "program.hpp"
#include "stream.hpp"
#include "event.hpp"
#include "elf.hpp"
#include "runtime/kernel.h"
#include "error_message_manage.hpp"
#include "runtime/mem.h"
#include "npu_driver.hpp"
#include "capture_model_utils.hpp"
#include "capture_adapt.hpp"
#include "para_convertor.hpp"
#include "global_state_manager.hpp"
#include "register_memory.hpp"
#include "starsv2_base.hpp"
#include "mem_type.hpp"

namespace cce {
namespace runtime {
rtError_t ApiErrorDecorator::ManagedMemAlloc(void ** const ptr, const uint64_t size, const uint32_t flag,
    const uint16_t moduleId)
{
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_AND_MSG_OUTER(size);
    const uint16_t moduleIdCov = (moduleId > DEFAULT_MODULEID) ? static_cast<uint16_t>(APP): moduleId;
    const rtError_t error = impl_->ManagedMemAlloc(ptr, size, flag, moduleIdCov);
    RT_LOG(RT_LOG_INFO, "managed memory alloc, size=%" PRIu64 "(bytes), flag=%u", size, flag);
    return error;
}

rtError_t ApiErrorDecorator::ManagedMemFree(const void * const ptr)
{
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    const rtError_t error = impl_->ManagedMemFree(ptr);
    ERROR_RETURN(error, "Free managed memory failed");
    return error;
}

rtError_t ApiErrorDecorator::MemManagedAdvise(const void *const ptr, uint64_t size, uint16_t advise, rtMemManagedLocation location)
{
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_AND_MSG_OUTER(size);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(advise > rtMemAdviseUnSetAccessedBy, RT_ERROR_INVALID_VALUE, advise, "[0, " + std::to_string(rtMemAdviseUnSetAccessedBy) + "]");
    if (location.type == rtMemLocationTypeDevice) {
        int32_t numDev = 0;
        rtError_t ret = impl_->GetDeviceCount(&numDev);
        ERROR_RETURN(ret, "Get device count failed.");
        COND_RETURN_AND_MSG_OUTER_WITH_PARAM((location.id > (numDev - 1)) || (location.id < 0), RT_ERROR_INVALID_VALUE, 
                                            location.id, "[0, " + std::to_string(numDev - 1) + "]");
    }

    if (location.type == rtMemLocationTypeHostNuma) {
        location.id ++;
    }
    const rtError_t error = impl_->MemManagedAdvise(ptr, size, advise, location);
    ERROR_RETURN(error, "MemManaged advise failed, size=%" PRIu64 ", advise=%u", size, advise);
    return error;
}

rtError_t ApiErrorDecorator::MemManagedGetAttr(rtMemManagedRangeAttribute attribute, const void *ptr, size_t size, void *data, size_t dataSize)
{
    NULL_PTR_RETURN_MSG_OUTER(data, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_MSG_OUTER(size);
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(
        (attribute < rtMemRangeAttributeReadMostly) || (attribute > rtMemRangeAttributeLastPrefetchLocationId), 
        RT_ERROR_INVALID_VALUE, attribute, 
        "[" + std::to_string(rtMemRangeAttributeReadMostly) + ", " +
        std::to_string(rtMemRangeAttributeLastPrefetchLocationId) + "]");

    rtError_t error = impl_->MemManagedGetAttr(attribute, ptr, size, data, dataSize);
    ERROR_RETURN(error, "Get mem attribute failed");
    return RT_ERROR_NONE;
}

rtError_t ApiErrorDecorator::MemManagedGetAttrs(rtMemManagedRangeAttribute *attributes, size_t numAttributes, const void *ptr, 
                                size_t size, void **data, size_t *dataSizes)
{
    NULL_PTR_RETURN_MSG_OUTER(data, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(dataSizes, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(attributes, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_MSG_OUTER(size);

    for (size_t i = 0U; i < numAttributes; i++) {
        COND_RETURN_AND_MSG_OUTER_WITH_PARAM((attributes[i] < rtMemRangeAttributeReadMostly) || 
                                            (attributes[i] > rtMemRangeAttributeLastPrefetchLocationId), 
                                            RT_ERROR_INVALID_VALUE, attributes[i], 
                                            "[" + std::to_string(rtMemRangeAttributeReadMostly) + ", " +
                                            std::to_string(rtMemRangeAttributeLastPrefetchLocationId) + "]");
    }

    rtError_t error = impl_->MemManagedGetAttrs(attributes, numAttributes, ptr, size, data, dataSizes);
    ERROR_RETURN(error, "Get mem attributes failed");
    return RT_ERROR_NONE;
}
}
}