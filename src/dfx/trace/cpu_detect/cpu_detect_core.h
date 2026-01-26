/**
 * @file cpu_detect_core.h
 *
 * Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */
#ifndef CPU_DETECT_CORE_H
#define CPU_DETECT_CORE_H
#include "cpu_detect_types.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus


CpudStatus CpuDetectProcess(uint32_t timeout);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif