/*
* Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
* Description: api_impl_soma.cc
*/

#include "api_impl.hpp"
#include "osal.hpp"
#include "base.hpp"
#include "context.hpp"
#include "inner_thread_local.hpp"
#include "error_message_manage.hpp"
#include "device.hpp"
#include "soma.hpp"

namespace cce {
namespace runtime {

rtError_t ApiImpl::StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool create.");
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    return SomaApi::StreamMemPoolCreate(memPool, poolProps);
}

rtError_t ApiImpl::StreamMemPoolDestroy(const rtMemPool_t memPool)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool destroy, poolId=%#" PRIx64 ".", RtPtrToValue(memPool));
    TIMESTAMP_NAME(__func__);
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    return SomaApi::StreamMemPoolDestroy(memPool);
}

rtError_t ApiImpl::StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool set attribute, poolId=%#" PRIx64 ", attr=%u.", RtPtrToValue(memPool), static_cast<uint32_t>(attr));
    TIMESTAMP_NAME(__func__);
    Context *const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    return SomaApi::StreamMemPoolSetAttr(memPool, attr, value);
}

rtError_t ApiImpl::StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    RT_LOG(RT_LOG_DEBUG, "Stream memory pool get attribute, poolId=%#" PRIx64 ", attr=%u.", RtPtrToValue(memPool), static_cast<uint32_t>(attr));
    TIMESTAMP_NAME(__func__);
    Context *const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Device* device = curCtx->Device_();
    NULL_PTR_RETURN_MSG_OUTER(device, RT_ERROR_INVALID_VALUE);
    return SomaApi::StreamMemPoolGetAttr(memPool, attr, value);
}

rtError_t ApiImpl::MemPoolTrimTo(rtMemPool_t memPool, uint64_t minBytesToKeep)
{
    NULL_PTR_RETURN_MSG_OUTER(memPool, RT_ERROR_INVALID_VALUE);
    return SomaApi::MemPoolTrimTo(memPool, minBytesToKeep);
}

}
}