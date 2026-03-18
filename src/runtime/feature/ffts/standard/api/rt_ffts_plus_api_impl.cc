#include "api_decorator.hpp"
#include "api_error.hpp"
#include "api_impl.hpp"

namespace cce {
namespace runtime {
rtError_t ApiDecorator::GetAddrAndPrefCntWithHandle(void * const hdl, const void * const kernelInfoExt,
    void ** const addr, uint32_t * const prefetchCnt)
{
    return impl_->GetAddrAndPrefCntWithHandle(hdl, kernelInfoExt, addr, prefetchCnt);
}

rtError_t ApiErrorDecorator::GetAddrAndPrefCntWithHandle(void * const hdl, const void * const kernelInfoExt,
                                                         void ** const addr, uint32_t * const prefetchCnt)
{
    NULL_PTR_RETURN_MSG_OUTER(hdl, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(kernelInfoExt, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(addr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(prefetchCnt, RT_ERROR_INVALID_VALUE);

    const auto name = reinterpret_cast<const char_t *>(kernelInfoExt);
    const auto len = strnlen(name, static_cast<size_t>(NAME_MAX_LENGTH));
    COND_RETURN_AND_MSG_OUTER_WITH_PARAM(len >= NAME_MAX_LENGTH, RT_ERROR_INVALID_VALUE, len,
        "less than " + std::to_string(NAME_MAX_LENGTH));

    const rtError_t error = impl_->GetAddrAndPrefCntWithHandle(hdl, kernelInfoExt, addr, prefetchCnt);
    ERROR_RETURN(error, "get addr and prefCnt failed");
    return error;
}

rtError_t ApiImpl::GetAddrAndPrefCntWithHandle(void * const hdl, const void * const kernelInfoExt,
                                               void ** const addr, uint32_t * const prefetchCnt)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    return Runtime::Instance()->LookupAddrAndPrefCntWithHandle(hdl, kernelInfoExt, curCtx,
        addr, prefetchCnt);
}

rtError_t ApiDecorator::FftsPlusTaskLaunch(const rtFftsPlusTaskInfo_t * const fftsPlusTaskInfo, Stream * const stm,
    const uint32_t flag)
{
    return impl_->FftsPlusTaskLaunch(fftsPlusTaskInfo, stm, flag);
}
}
}
