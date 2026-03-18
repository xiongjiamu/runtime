#include "context.hpp"
#include "device.hpp"
#include "stream.hpp"

namespace cce {
namespace runtime {
rtError_t Context::GetDevArgsAddr(Stream * const stm, const rtArgsEx_t * const argsInfo, void ** const devArgsAddr,
    void ** const argsHandle) const
{
    ArgLoaderResult result = {};
    const rtError_t error = stm->Device_()->ArgLoader_()->Load(0U, argsInfo, stm, &result);
    COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, "Failed to load args, stream_id=%d,"
        " retCode=%#x.", stm->Id_(), error);

    *devArgsAddr = result.kerArgs;
    *argsHandle = result.handle;
    stm->fftsMemAllocCnt++;
    RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d, argSize=%u, hasTiling=%u, isNoNeedH2DCopy=%u, hand=%p",
        device_->Id_(), stm->Id_(), argsInfo->argsSize, argsInfo->hasTiling, argsInfo->isNoNeedH2DCopy, result.handle);
    if (CheckLogLevel(static_cast<int32_t>(RUNTIME), DLOG_INFO) == 0) {
        return error;
    }
    RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d argSize=%u hand=%p", device_->Id_(), stm->Id_(),
        argsInfo->argsSize, result.handle);
    const uint32_t * const cmd = RtPtrToPtr<const uint32_t *, void *>(argsInfo->args);
    for (size_t i = 0UL; i < (argsInfo->argsSize) / sizeof(uint32_t); i++) {
        RT_LOG(RT_LOG_INFO, "args[%u]:%08x", i, cmd[i]);
    }
    return error;
}
}
}
