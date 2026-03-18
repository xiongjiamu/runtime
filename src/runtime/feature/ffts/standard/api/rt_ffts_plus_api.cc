#include "api_c.h"
#include "api.hpp"
#include "base.hpp"
#include "runtime.hpp"

using namespace cce::runtime;

#ifdef __cplusplus
extern "C" {
#endif

VISIBILITY_DEFAULT
rtError_t rtGetAddrAndPrefCntWithHandle(void *hdl, const void *kernelInfoExt, void **addr, uint32_t *prefetchCnt)
{
    const Runtime * const rtInstance = Runtime::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(rtInstance);
    const rtChipType_t chipType = rtInstance->GetChipType();
    if (!IS_SUPPORT_CHIP_FEATURE(chipType, RtOptionalFeatureType::RT_FEATURE_KERNEL_ADDR_PREFETCH_CNT)) {
        RT_LOG(RT_LOG_INFO, "chip type(%d) does not support, return.", static_cast<int32_t>(rtInstance->GetChipType()));
        return ACL_RT_SUCCESS;
    }
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    const rtError_t ret = apiInstance->GetAddrAndPrefCntWithHandle(hdl, kernelInfoExt, addr, prefetchCnt);
    ERROR_RETURN_WITH_EXT_ERRCODE(ret);
    return ACL_RT_SUCCESS;
}

#ifdef __cplusplus
}
#endif
