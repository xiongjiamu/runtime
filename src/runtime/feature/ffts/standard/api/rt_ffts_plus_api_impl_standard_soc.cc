#include "api_error.hpp"
#include "api_impl.hpp"

namespace cce {
namespace runtime {
rtError_t ApiErrorDecorator::FftsPlusTaskLaunch(const rtFftsPlusTaskInfo_t * const fftsPlusTaskInfo,
    Stream * const stm, const uint32_t flag)
{
    NULL_PTR_RETURN_MSG_OUTER(fftsPlusTaskInfo, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(fftsPlusTaskInfo->fftsPlusSqe, RT_ERROR_INVALID_VALUE);
    ZERO_RETURN_AND_MSG_OUTER(fftsPlusTaskInfo->fftsPlusSqe->readyContextNum);
    NULL_PTR_RETURN_MSG_OUTER(fftsPlusTaskInfo->descBuf, RT_ERROR_INVALID_VALUE);
    const rtFftsPlusSqe_t * const sqe = fftsPlusTaskInfo->fftsPlusSqe;

    COND_RETURN_OUT_ERROR_MSG_CALL(
        ((CONTEXT_LEN) * (static_cast<uint32_t>(sqe->totalContextNum)) !=
        (static_cast<uint32_t>(fftsPlusTaskInfo->descBufLen))),
        RT_ERROR_INVALID_VALUE, "Invalid task information. descBufLen=%u(bytes), totalContextNum=%u.",
        static_cast<uint32_t>(fftsPlusTaskInfo->descBufLen), static_cast<uint32_t>(sqe->totalContextNum));

    const rtError_t error = impl_->FftsPlusTaskLaunch(fftsPlusTaskInfo, stm, flag);
    ERROR_RETURN(error, "FFTS plus launch failed");
    return error;
}

rtError_t ApiImpl::FftsPlusTaskLaunch(const rtFftsPlusTaskInfo_t * const fftsPlusTaskInfo, Stream * const stm,
    const uint32_t flag)
{
    RT_LOG(RT_LOG_DEBUG, "FFTS plus launch.");
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    Stream * const curStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    NULL_STREAM_PTR_RETURN_MSG(curStm);
    COND_RETURN_ERROR(curStm->Context_() != curCtx, RT_ERROR_STREAM_CONTEXT, "stream is not in current ctx");

    return curCtx->FftsPlusTaskLaunch(fftsPlusTaskInfo, curStm, flag);
}
}
}
