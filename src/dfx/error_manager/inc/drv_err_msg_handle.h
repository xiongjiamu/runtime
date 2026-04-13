/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef DFX_ERROR_MANAGER_DRV_ERR_MSG_HANDLE_H
#define DFX_ERROR_MANAGER_DRV_ERR_MSG_HANDLE_H

#include <cstddef>
#include <cstdint>

#include "driver/ascend_inpackage_hal.h"

// TODO(driver-alignment): 本结构体为临时占位，ABI 归属方是驱动包。等驱动头文件
// `driver/ascend_inpackage_hal.h` 提供同名定义后，请移除本地定义与 ERR_MSG_REPORT_HANDLE_DEFINED
// 宏，直接复用驱动侧。字段顺序与类型必须与驱动侧保持一致：
//   1) register_format_error_message
//   2) report_predefined_err_msg
//   3) report_inner_err_msg
#ifndef ERR_MSG_REPORT_HANDLE_DEFINED
#define ERR_MSG_REPORT_HANDLE_DEFINED
struct err_msg_report_handle {
    int32_t (*register_format_error_message)(const char *, unsigned long);
    int32_t (*report_predefined_err_msg)(const char *, const char **, const char **, unsigned long);
    int32_t (*report_inner_err_msg)(const char *, const char *, uint32_t, const char *, const char *, ...);
};
#endif

extern "C" {
DLLEXPORT int32_t __attribute__((weak)) drv_log_report_err_msg_handle_register(
    struct err_msg_report_handle *handle, size_t input_size);
DLLEXPORT int32_t __attribute__((weak)) drv_log_report_err_msg_handle_unregister(void);
}

#endif  // DFX_ERROR_MANAGER_DRV_ERR_MSG_HANDLE_H
