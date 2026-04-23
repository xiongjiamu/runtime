# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.16.0)

project(Runtime_Host_Get_Device_Pointer_Sample)

set(SOC_VERSION $ENV{SOC_VERSION})
set(RUN_MODE "npu" CACHE STRING "run mode: npu")
set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type Release/Debug (default Debug)" FORCE)
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "path for install()" FORCE)

if(NOT ASCEND_CANN_PACKAGE_PATH)
    if(DEFINED ENV{ASCEND_HOME_PATH} AND NOT "$ENV{ASCEND_HOME_PATH}" STREQUAL "")
        set(ASCEND_CANN_PACKAGE_PATH "$ENV{ASCEND_HOME_PATH}" CACHE PATH "Ascend CANN package path" FORCE)
    elseif(DEFINED ENV{ASCEND_INSTALL_PATH} AND NOT "$ENV{ASCEND_INSTALL_PATH}" STREQUAL "")
        set(ASCEND_CANN_PACKAGE_PATH "$ENV{ASCEND_INSTALL_PATH}" CACHE PATH "Ascend CANN package path" FORCE)
    endif()
endif()

set(ASCENDC_CMAKE_HINTS
    ${ASCEND_CANN_PACKAGE_PATH}
    /usr/local/Ascend/ascend-toolkit/latest
)
if(DEFINED ENV{ASCENDC_CMAKE_DIR} AND NOT "$ENV{ASCENDC_CMAKE_DIR}" STREQUAL "")
    list(PREPEND ASCENDC_CMAKE_HINTS "$ENV{ASCENDC_CMAKE_DIR}")
endif()

find_path(ASCENDC_CMAKE_DIR
    NAMES ascendc.cmake
    HINTS ${ASCENDC_CMAKE_HINTS}
    PATH_SUFFIXES
        compiler/tikcpp/ascendc_kernel_cmake
        tikcpp/ascendc_kernel_cmake
        aarch64-linux/tikcpp/ascendc_kernel_cmake
        x86_64-linux/tikcpp/ascendc_kernel_cmake
)
if(NOT ASCENDC_CMAKE_DIR)
    message(FATAL_ERROR "Cannot find ascendc.cmake. Please set ASCENDC_CMAKE_DIR to the directory containing "
                        "ascendc.cmake, for example: export ASCENDC_CMAKE_DIR=<cann_path>/compiler/tikcpp/"
                        "ascendc_kernel_cmake")
endif()

include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)
ascendc_library(kernels STATIC ../../../kernel_func/write_read_value.cpp)

include_directories(${ASCEND_CANN_PACKAGE_PATH}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../..)
link_directories(${ASCEND_CANN_PACKAGE_PATH}/lib64)

add_executable(main main.cpp)

target_compile_options(main PRIVATE
    -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall -Werror
)

target_link_libraries(main PRIVATE ascendcl kernels)
