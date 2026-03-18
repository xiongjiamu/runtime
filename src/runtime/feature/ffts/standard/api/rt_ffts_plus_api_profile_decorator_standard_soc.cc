#include "api_c.h"
#include "profiler.hpp"
#include "api_profile_decorator.hpp"

namespace cce {
namespace runtime {
rtError_t ApiProfileDecorator::FftsPlusTaskLaunch(const rtFftsPlusTaskInfo_t * const fftsPlusTaskInfo,
    Stream * const stm, const uint32_t flag)
{
    CallApiBegin(RT_PROF_API_FFTS_PLUS_TASK_LAUNCH);
    const rtError_t error = impl_->FftsPlusTaskLaunch(fftsPlusTaskInfo, stm, flag);
    CallApiEnd(error);
    return error;
}
}
}
