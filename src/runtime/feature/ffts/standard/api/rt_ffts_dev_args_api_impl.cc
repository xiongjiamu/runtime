#include "api_decorator.hpp"
#include "api_error.hpp"
#include "api_impl.hpp"
#include "api_profile_decorator.hpp"
#include "api_profile_log_decorator.hpp"
#include "profiler.hpp"
#include "profile_log_record.hpp"

namespace cce {
namespace runtime {
rtError_t ApiDecorator::GetDevArgsAddr(Stream *stm, rtArgsEx_t *argsInfo, void **devArgsAddr, void **argsHandle)
{
    return impl_->GetDevArgsAddr(static_cast<Stream *>(stm), argsInfo, devArgsAddr, argsHandle);
}

rtError_t ApiErrorDecorator::GetDevArgsAddr(Stream *stm, rtArgsEx_t *argsInfo, void **devArgsAddr, void **argsHandle)
{
    Stream *curStm = Runtime::Instance()->GetCurStream(stm);
    NULL_PTR_RETURN_MSG(curStm, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(argsInfo, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(devArgsAddr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG(argsHandle, RT_ERROR_INVALID_VALUE);
    const rtError_t error = impl_->GetDevArgsAddr(curStm, argsInfo, devArgsAddr, argsHandle);
    ERROR_RETURN_MSG_INNER(error, "GetDevArgsAddr failed, stream_id=%d.", curStm->Id_());
    return error;
}

rtError_t ApiImpl::GetDevArgsAddr(Stream * const stm, rtArgsEx_t * const argsInfo,
    void **devArgsAddr, void **argsHandle)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    return curCtx->GetDevArgsAddr(stm, argsInfo, devArgsAddr, argsHandle);
}

rtError_t ApiProfileDecorator::GetDevArgsAddr(Stream * const stm, rtArgsEx_t * const argsInfo,
    void ** const devArgsAddr, void ** const argsHandle)
{
    CallApiBegin(RT_PROF_API_GET_DEV_ARG_ADDR);
    const rtError_t error = impl_->GetDevArgsAddr(stm, argsInfo, devArgsAddr, argsHandle);
    CallApiEnd(error);
    return error;
}

rtError_t ApiProfileLogDecorator::GetDevArgsAddr(Stream * const stm, rtArgsEx_t * const argsInfo,
    void ** const devArgsAddr, void ** const argsHandle)
{
    ProfileLogRecord record(PROFILE_RECORD_TYPE_RT_CALL_RT, RT_PROF_API_GET_DEV_ARG_ADDR, profiler_);
    const rtError_t error = impl_->GetDevArgsAddr(stm, argsInfo, devArgsAddr, argsHandle);
    record.SaveRecord();
    return error;
}
}
}
