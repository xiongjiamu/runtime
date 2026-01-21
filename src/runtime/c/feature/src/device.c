/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */
#include "securec.h"
#include "common.h"
#include "context.h"
#include "mmpa_api.h"
#include "device.h"
#if defined(__cplusplus)
extern "C" {
#endif

typedef struct TagDevice {
    uint32_t deviceId;
} Device;

// device
uint32_t GetDeviceId(const Device* device)
{
    return device->deviceId;
}

Device* CreateDevice(const uint32_t devId)
{
    Device* dev = (Device*)mmMalloc(sizeof(Device));
    if (dev == NULL) {
        return NULL;
    }
    dev->deviceId = devId;
    return dev;
}

void FreeDevice(Device* device)
{
    mmFree(device);
    return;
}

#if defined(__cplusplus)
}
#endif
