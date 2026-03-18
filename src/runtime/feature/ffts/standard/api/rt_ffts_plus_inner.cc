#include "rt_ffts_plus_inner.h"
#include "runtime/rt_ffts_plus.h"
#include "api_c.h"

using namespace cce::runtime;

namespace cce {
namespace runtime {
constexpr uint32_t GNL_CTRL_PARAM_0_FFTS = 0U;
constexpr uint32_t GNL_CTRL_PARAM_1_FFTS = 1U;
constexpr uint32_t GNL_CTRL_PARAM_2_FFTS = 2U;

rtError_t rtFftsPlusTaskLaunchWithFlagCtrl(uintptr_t * const ctl, const uint32_t num)
{
    UNUSED(num);
    return rtFftsPlusTaskLaunchWithFlag(RtPtrToPtr<rtFftsPlusTaskInfo_t *>(ctl[GNL_CTRL_PARAM_0_FFTS]),
                                        RtPtrToPtr<rtStream_t>(ctl[GNL_CTRL_PARAM_1_FFTS]),
                                        static_cast<uint32_t>(ctl[GNL_CTRL_PARAM_2_FFTS]));
}

rtError_t rtFftsPlusTaskLaunchCtrl(uintptr_t * const ctl, const uint32_t num)
{
    UNUSED(num);
    return rtFftsPlusTaskLaunch(RtPtrToPtr<rtFftsPlusTaskInfo_t *>(ctl[GNL_CTRL_PARAM_0_FFTS]),
                                RtPtrToPtr<rtStream_t>(ctl[GNL_CTRL_PARAM_1_FFTS]));
}
}
}
