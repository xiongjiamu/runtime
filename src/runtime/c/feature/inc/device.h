/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */

#ifndef RUNTIME_C_FEATURE_DEVICE_H
#define RUNTIME_C_FEATURE_DEVICE_H
#include "common.h"
#if defined(__cplusplus)
extern "C" {
#endif
uint32_t GetDeviceId(const Device* device);
Context* GetDeviceDefaultContext(const Device* device);
Device* CreateDevice(const uint32_t devId);
void FreeDevice(Device* device);

#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_BASE_H