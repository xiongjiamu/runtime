# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

# DQS (Data Queue Service) 模块

set(DQS_SRC_FILES
    src/dqs_api_impl.cc
)

# 创建 DQS 静态库
add_library(dqs_module STATIC
    ${DQS_SRC_FILES}
)

target_compile_definitions(dqs_module PRIVATE
    LOG_CPP
    -DSTATIC_RT_LIB=0
    -DRUNTIME_API=0
)

target_compile_options(dqs_module PRIVATE
    -O3
    -fvisibility=hidden
    -fno-common
    -fno-strict-aliasing
    -Werror
    -Wextra
    -Wfloat-equal
)

# 使用与 runtime 库相同的包含路径
target_include_directories(dqs_module PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${RUNTIME_INC_DIR_OPEN}
    ${RUNTIME_DIR}/include
    ${RUNTIME_DIR}/pkg_inc
    ${RUNTIME_DIR}/include/external/acl
    ${CMAKE_BINARY_DIR}/libc_sec/source/include
)

# 链接依赖库
target_link_libraries(dqs_module
    PRIVATE
        runtime_common
        $<BUILD_INTERFACE:intf_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        $<BUILD_INTERFACE:msprof_headers>
        $<BUILD_INTERFACE:slog_headers>
        $<BUILD_INTERFACE:npu_runtime_headers>
        $<BUILD_INTERFACE:awatchdog_headers>
        $<BUILD_INTERFACE:platform_headers>
        $<BUILD_INTERFACE:atrace_headers>
)

if(ENABLE_ASAN)
    target_compile_definitions(dqs_module PRIVATE
            __RT_ENABLE_ASAN__)
endif()

# 安装目标
install(TARGETS dqs_module DESTINATION ${INSTALL_LIBRARY_DIR} OPTIONAL)
