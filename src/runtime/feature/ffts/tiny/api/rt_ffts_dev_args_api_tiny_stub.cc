#include "api.hpp"

using namespace cce::runtime;

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

VISIBILITY_DEFAULT
RTS_API rtError_t rtGetDevArgsAddr(rtStream_t stm, rtArgsEx_t *argsInfo, void **devArgsAddr, void **argsHandle)
{
    (void)stm;
    (void)argsInfo;
    (void)devArgsAddr;
    (void)argsHandle;
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}

#ifdef __cplusplus
}
#endif
