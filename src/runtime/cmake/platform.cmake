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
include(${RUNTIME_DIR}/pkg_inc/runtime/runtime/runtime_headers.cmake)


set(RUNTIME_INC_DIR_COMMON_PLATFORM
    ${RUNTIME_CORE_DIR}/inc
    ${RUNTIME_CORE_DIR}/inc/args
    ${RUNTIME_CORE_DIR}/inc/arg_loader
    ${RUNTIME_CORE_DIR}/inc/common
    ${RUNTIME_CORE_DIR}/inc/context
    ${RUNTIME_CORE_DIR}/inc/device
    ${RUNTIME_CORE_DIR}/inc/dfx
    ${RUNTIME_CORE_DIR}/inc/drv
    ${RUNTIME_CORE_DIR}/inc/engine
    ${RUNTIME_CORE_DIR}/inc/engine/hwts
    ${RUNTIME_CORE_DIR}/inc/event
    ${RUNTIME_CORE_DIR}/inc/kernel
    ${RUNTIME_CORE_DIR}/inc/launch
    ${RUNTIME_CORE_DIR}/inc/model
    ${RUNTIME_CORE_DIR}/inc/notify
    ${RUNTIME_DIR}/src/runtime/feature/cntnotify
    ${RUNTIME_CORE_DIR}/inc/profiler
    ${RUNTIME_CORE_DIR}/inc/soc
    ${RUNTIME_CORE_DIR}/inc/spec
    ${RUNTIME_CORE_DIR}/inc/sqe
    ${RUNTIME_CORE_DIR}/inc/stars
    ${RUNTIME_CORE_DIR}/inc/stream
    ${RUNTIME_CORE_DIR}/inc/task
    ${RUNTIME_CORE_DIR}/inc/utils
    ${RUNTIME_API_DIR}
    ${RUNTIME_API_IMPL_DIR}
    ${RUNTIME_CORE_DIR}/src/engine
    ${RUNTIME_CORE_DIR}/src/engine/hwts
    ${RUNTIME_CORE_DIR}/src/engine/stars
    ${RUNTIME_CORE_DIR}/src/stream
    ${RUNTIME_CORE_DIR}/src/task/inc
    ${RUNTIME_DIR}/src/runtime/feature/ffts/inc
    ${RUNTIME_CORE_DIR}/src/profiler
    ${RUNTIME_CORE_DIR}/src/pool
    ${RUNTIME_CORE_DIR}/src/ttlv
    ${RUNTIME_CORE_DIR}/src/device
    ${RUNTIME_CORE_DIR}/src/drv
    ${RUNTIME_CORE_DIR}/src/common
    ${RUNTIME_CORE_DIR}/src/plugin_manage
    ${RUNTIME_CORE_DIR}/src/kernel
    ${RUNTIME_CORE_DIR}/src/kernel/arg_loader
    ${RUNTIME_CORE_DIR}/src/kernel/args
    ${RUNTIME_CORE_DIR}/src/memory
    ${RUNTIME_CORE_DIR}/inc/cond_isa/v100
    ## not open
    ${RUNTIME_CORE_DIR}/inc/dqs
    ${RUNTIME_CORE_DIR}/inc/sqe/v200
    ${RUNTIME_CORE_DIR}/inc/sqe/v200_base
    ${RUNTIME_DIR}/src/inc
    ${RUNTIME_DIR}/pkg_inc/tsd/
    ${RUNTIME_DIR}/pkg_inc/aicpu_sched/
    ${RUNTIME_DIR}/pkg_inc/aicpu_sched/common
    ${RUNTIME_DIR}/src/queue_schedule/dgwclient/inc/
    ${RUNTIME_DIR}/src/dfx/error_manager
    ${LIBC_SEC_HEADER}
    ${RUNTIME_DIR}/src/runtime/dfx/include/trace/awatchdog/
    ${RUNTIME_DIR}/include/driver
    ${RUNTIME_DIR}/include/trace/utrace
    ${RUNTIME_DIR}/pkg_inc
    ${RUNTIME_DIR}/include/external/acl
    ${RUNTIME_DIR}/include/trace/awatchdog
    ${RUNTIME_DIR}/include
    ${RUNTIME_DIR}/src/dfx/adump/inc/metadef
    ${RUNTIME_DIR}/src/platform
    ${RUNTIME_DIR}/include/external/acl/error_codes
)

#------------------------- runtime platform -------------------------
macro(runtime_platform_910B_obj target_name)
    add_library(runtime_platform_910B OBJECT
        ${RUNTIME_CONFIG_DIR}/910_B_93/dev_info_reg.cc
    )

    target_include_directories(runtime_platform_910B PRIVATE
        ${RUNTIME_INC_DIR_COMMON_PLATFORM}
    )

    target_compile_options(runtime_platform_910B PRIVATE
            $<$<CONFIG:Debug>:-O0>
            $<$<NOT:$<CONFIG:Debug>>:-O3>
            -fvisibility=hidden
            -fno-common
            -fno-strict-aliasing
            -Werror
            -Wextra
            $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wfloat-equal>
    )

    target_link_libraries(runtime_platform_910B PRIVATE
        $<BUILD_INTERFACE:intf_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        $<BUILD_INTERFACE:msprof_headers>
        $<BUILD_INTERFACE:slog_headers>
        $<BUILD_INTERFACE:npu_runtime_headers>
        $<BUILD_INTERFACE:npu_runtime_inner_headers>
        $<BUILD_INTERFACE:atrace_headers>
    )
endmacro()

macro(runtime_platform_kirin_obj target_name)
    add_library(runtime_platform_kirin OBJECT
        ${RUNTIME_CONFIG_DIR}/kirinx90/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/kirin9030/dev_info_reg.cc
    )

    target_include_directories(runtime_platform_kirin PRIVATE
        ${RUNTIME_INC_DIR_COMMON_PLATFORM}
    )

    target_compile_options(runtime_platform_kirin PRIVATE
            $<$<CONFIG:Debug>:-O0>
            $<$<NOT:$<CONFIG:Debug>>:-O3>
            -fvisibility=hidden
            -fno-common
            -fno-strict-aliasing
            -Werror
            -Wextra
            $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wfloat-equal>
    )

    target_link_libraries(runtime_platform_kirin PRIVATE
        $<BUILD_INTERFACE:intf_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        $<BUILD_INTERFACE:msprof_headers>
        $<BUILD_INTERFACE:slog_headers>
        $<BUILD_INTERFACE:npu_runtime_headers>
        $<BUILD_INTERFACE:npu_runtime_inner_headers>
        $<BUILD_INTERFACE:atrace_headers>
    )
endmacro()

macro(runtime_platform_others_obj target_name)
    add_library(runtime_platform_others OBJECT
        ${RUNTIME_CONFIG_DIR}/610_lite/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/950/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/as31xm1/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/bs9sx1a/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/cloud/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/dc/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/mc62cm12a/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/adc/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/mini/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/mini_v3/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/nano/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/tiny/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/910_96/dev_info_reg.cc
        ${RUNTIME_CONFIG_DIR}/xpu/dev_info_reg.cc
    )

    target_include_directories(runtime_platform_others PRIVATE
        ${RUNTIME_INC_DIR_COMMON_PLATFORM}
    )

    target_compile_options(runtime_platform_others PRIVATE
            $<$<CONFIG:Debug>:-O0>
            $<$<NOT:$<CONFIG:Debug>>:-O3>
            -fvisibility=hidden
            -fno-common
            -fno-strict-aliasing
            -Werror
            -Wextra
            $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wfloat-equal>
    )

    target_link_libraries(runtime_platform_others PRIVATE
        $<BUILD_INTERFACE:intf_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        $<BUILD_INTERFACE:msprof_headers>
        $<BUILD_INTERFACE:slog_headers>
        $<BUILD_INTERFACE:npu_runtime_headers>
        $<BUILD_INTERFACE:npu_runtime_inner_headers>
        $<BUILD_INTERFACE:atrace_headers>
    )
endmacro()

macro(runtime_platform_tiny_obj target_name)
add_library(runtime_platform_tiny OBJECT
    ${RUNTIME_CONFIG_DIR}/tiny/dev_info_reg.cc
)

target_include_directories(runtime_platform_tiny PRIVATE
    ${RUNTIME_INC_DIR_COMMON_PLATFORM}
)

target_compile_options(runtime_platform_tiny PRIVATE
        $<$<CONFIG:Debug>:-O0>
        $<$<NOT:$<CONFIG:Debug>>:-O3>
        -fvisibility=hidden
        -fno-common
        -fno-strict-aliasing
        -Werror
        -Wextra
        $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:-Wfloat-equal>
)

target_link_libraries(runtime_platform_tiny PRIVATE
    $<BUILD_INTERFACE:intf_pub>
    $<BUILD_INTERFACE:mmpa_headers>
    $<BUILD_INTERFACE:msprof_headers>
    $<BUILD_INTERFACE:slog_headers>
    $<BUILD_INTERFACE:npu_runtime_headers>
    $<BUILD_INTERFACE:npu_runtime_inner_headers>
    $<BUILD_INTERFACE:atrace_headers>
)
endmacro()
