/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * Description:soma mem mng kernel.
 * Create: 2025-12-18
 */

#include "hwts_kernel_soma.h"

#include "aicpusd_hal_interface_ref.h"
#include "hwts_kernel_common.h"

namespace AicpuSchedule {
namespace {
const std::string SOMA_MEM_MNG = "SomaMemMng";  // runtime fill kernelName && opName
}

enum class SomaOpType : int32_t {
    SOMA_OP_MALLOC = 0,
    SOMA_OP_FREE = 1,
};

int32_t SomaMemMngTsKernel::Compute(const aicpu::HwtsTsKernel &tsKernelInfo)
{
    aicpusd_debug("Begin to process ts kernel stream pool event.");
    const aicpu::HwtsCceKernel &kernel = tsKernelInfo.kernelBase.cceKernel;
    const auto Mng = PtrToPtr<void, SomaMemMng>(ValueToPtr(kernel.paramBase));
    auto op = static_cast<SomaOpType>(Mng->memAsyncOpType);
    drvError_t ret = DRV_ERROR_NONE;
    switch (op) {
        case SomaOpType::SOMA_OP_MALLOC:
            aicpusd_debug("SOMA: malloc deviceId=%u,mempoolId=%llx,va=%llx,size=%llu,memAsyncSubCMD=%u.");
            ret = halMemPoolMalloc(Mng->deviceId, Mng->mempoolId, Mng->va, Mng->size, Mng->memAsyncSubCMD);
            break;
        case SomaOpType::SOMA_OP_FREE:
            aicpusd_debug("SOMA: free deviceId=%u,mempoolId=%llx,va=%llx,memAsyncSubCMD=%u.");
            ret = halMemPoolFree(Mng->deviceId, Mng->mempoolId, Mng->va, Mng->memAsyncSubCMD);
            break;
        default:
            aicpusd_err("Ts Kernel SomaMemMng Optype is invalid.");
            ret = DRV_ERROR_INVALID_VALUE;
            break;
    }
    if (ret != DRV_ERROR_NONE) {
        aicpusd_err("Ts Kernel SomaMemMng Compute failed, OpType [%d] had been processed.", static_cast<int32_t>(op));
        return AICPU_SCHEDULE_FAIL;
    }
    aicpusd_debug(
        "Finish to process ts kernel stream pool event, OpType [%d] had been processed.", static_cast<int32_t>(op));
    return AICPU_SCHEDULE_OK;
}

REGISTER_HWTS_KERNEL(SOMA_MEM_MNG, SomaMemMngTsKernel);

}  // namespace AicpuSchedule