# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
include(${RUNTIME_DIR}/pkg_inc/runtime/runtime/runtime_headers.cmake)
include(${RUNTIME_DIR}/src/inc/runtime/runtime_inner_headers.cmake)

set(RUNTIME_CORE_DIR ${RUNTIME_DIR}/src/runtime/core)
set(RUNTIME_API_DIR ${RUNTIME_DIR}/src/runtime/api/api)
set(RUNTIME_API_IMPL_DIR ${RUNTIME_DIR}/src/runtime/api/api_impl)
set(RUNTIME_FEATURE_DIR ${RUNTIME_DIR}/src/runtime/feature)
set(RUNTIME_XPU_DIR ${RUNTIME_FEATURE_DIR}/xpu)
set(RUNTIME_SOMA_DIR ${RUNTIME_FEATURE_DIR}/soma)
set(RUNTIME_SNAPSHOT_DIR ${RUNTIME_FEATURE_DIR}/snapshot)
set(RUNTIME_CONFIG_DIR ${RUNTIME_DIR}/src/runtime/config)
set(RUNTIME_CMODEL_DRIVER_DIR ${RUNTIME_DIR}/src/cmodel_driver)

include_directories(
    ${RUNTIME_SNAPSHOT_DIR}
    ${RUNTIME_FEATURE_DIR}/soma
)

include(${RUNTIME_DIR}/src/runtime/cmake/platform.cmake)
if ("${PRODUCT}" STREQUAL "ascend031")
    runtime_platform_tiny_obj(runtime_platform_tiny)
    include(${RUNTIME_DIR}/src/runtime/cmake/tiny.cmake)
else()
    runtime_platform_others_obj(runtime_platform_others)
    runtime_platform_tiny_obj(runtime_platform_tiny)
    runtime_platform_910B_obj(runtime_platform_910B)
    runtime_platform_kirin_obj(runtime_platform_kirin)
    include(${RUNTIME_DIR}/src/runtime/cmake/v200.cmake)
    include(${RUNTIME_DIR}/src/runtime/cmake/runtime.cmake)
    include(${RUNTIME_DIR}/src/runtime/cmake/cmodel.cmake)
endif()
