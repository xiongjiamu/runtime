# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
include_guard(GLOBAL)

set(RUNTIME_XPU_COMMON_SRC_FILES
    ${RUNTIME_XPU_DIR}/xpu_task_fail_callback_data_manager.cc
)

set(RUNTIME_XPU_API_C_SRC_FILES
    ${RUNTIME_XPU_DIR}/api_c_xpu.cc
)

set(RUNTIME_XPU_API_V100_SRC_FILES
    ${RUNTIME_XPU_DIR}/api_error_xpu.cc
    ${RUNTIME_XPU_DIR}/api_impl_xpu_v100.cc
    ${RUNTIME_XPU_DIR}/api_decorator_xpu.cc
    ${RUNTIME_XPU_DIR}/task_fail_callback_manager_xpu.cc
)

set(RUNTIME_XPU_V200_SRC_FILES
    ${RUNTIME_XPU_DIR}/task_xpu.cc
    ${RUNTIME_XPU_DIR}/task_manager_xpu.cc
    ${RUNTIME_XPU_DIR}/xpu_kernel_task.cc
    ${RUNTIME_XPU_DIR}/task_xpu_recycle.cc
    ${RUNTIME_XPU_DIR}/xpu_context.cc
    ${RUNTIME_XPU_DIR}/stream_sqcq_manage_xpu.cc
    ${RUNTIME_XPU_DIR}/stream_xpu.cc
    ${RUNTIME_XPU_DIR}/stream_xpu_c.cc
    ${RUNTIME_XPU_DIR}/xpu_device.cc
    ${RUNTIME_XPU_DIR}/xpu_driver.cc
    ${RUNTIME_XPU_DIR}/arg_loader_xpu.cc
    ${RUNTIME_XPU_DIR}/arg_manage_xpu.cc
    ${RUNTIME_XPU_DIR}/xpu_aicpu_c.cc
    ${RUNTIME_XPU_DIR}/api_impl_xpu_v200.cc
)

set(RUNTIME_XPU_V201_SRC_FILES
    ${RUNTIME_XPU_DIR}/api_impl_xpu_v201.cc
)
