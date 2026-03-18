#include "api_c.h"
#include "api.hpp"

using namespace cce::runtime;

#ifdef __cplusplus
extern "C" {
#endif

rtError_t rtFftsPlusTaskLaunch(rtFftsPlusTaskInfo_t *fftsPlusTaskInfo, rtStream_t stm)
{
    (void)fftsPlusTaskInfo;
    (void)stm;
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}

rtError_t rtFftsPlusTaskLaunchWithFlag(rtFftsPlusTaskInfo_t *fftsPlusTaskInfo, rtStream_t stm, uint32_t flag)
{
    (void)fftsPlusTaskInfo;
    (void)stm;
    (void)flag;
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}

#ifdef __cplusplus
}
#endif
