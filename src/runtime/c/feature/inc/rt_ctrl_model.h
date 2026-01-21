/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2023. All rights reserved.
 */
#ifndef RUNTIME_C_FEATURE_RT_CTRL_MODEL_H
#define RUNTIME_C_FEATURE_RT_CTRL_MODEL_H

#include "runtime/rt.h"
#include "hal_ts.h"
#if defined(__cplusplus)
extern "C" {
#endif

#define MODEL_TASK_DESC_SIZE 64U
#define RPT_MAX_NUM 4U
#ifndef DEVICE_ID
#define DEVICE_ID 0U
#endif

rtError_t SendNullMdl(uint32_t sqId);
rtError_t InitCtrlMdl(CTRL_MODEL_TYPE type);
void DeInitCtrlMdl(void);

#if defined(__cplusplus)
}
#endif

#endif // RUNTIME_C_FEATURE_RT_CTRL_MODEL_H
