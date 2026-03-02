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
 
rtError_t ApiImpl::MemPoolMallocAsync(void ** const devPtr, const uint64_t size, const rtMemPool_t memPoolId,
                                       Stream * const stm)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    COND_RETURN_ERROR_MSG_INNER(stm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "Memory allocated failed, stream is not in current ctx, stream_id=%d.", stm->Id_());
    const rtError_t error = curCtx->MemPoolMallocAsync(devPtr, size, memPoolId, stm);
    RT_LOG(RT_LOG_INFO, "Memory allocated from pool, size=%" PRIu64 ", memPoolId=%" PRIx64,
           size, RtPtrToValue<void *> (memPoolId));
    return error;
}
 
rtError_t ApiImpl::MemPoolFreeAsync(void * const ptr, Stream * const stm)
{
    RT_LOG(RT_LOG_DEBUG, "Free memory ptr=%" PRIx64 ".", RtPtrToValue(ptr));
 
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
 
    Stream *curStm = stm;
    if(curStm == nullptr) {
        curStm = curCtx->DefaultStream_();
        NULL_STREAM_PTR_RETURN_MSG(curStm);
    }
    COND_RETURN_ERROR_MSG_INNER(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT,
        "MemPoolFree async failed, stream is not in current ctx, stream_id=%d.", curStm->Id_());
    
    return curCtx->MemPoolFreeAsync(ptr, curStm);
}
 
}
}