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

#ifndef HWTS_KERNEL_SOMA_H
#define HWTS_KERNEL_SOMA_H

#include "hwts_kernel.h"

namespace AicpuSchedule {

class SomaMemMngTsKernel : public HwTsKernelHandler {
public:
    SomaMemMngTsKernel() = default;
    ~SomaMemMngTsKernel() override = default;
    int32_t Compute(const aicpu::HwtsTsKernel &tsKernelInfo) override;
};

}  // namespace AicpuSchedule
#endif  // HWTS_KERNEL_SOMA_H
