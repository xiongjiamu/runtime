# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
 
# Create export set for runtime targets
# This will generate runtime-config.cmake and runtime-targets.cmake
 
# Define runtime package name and version
include(CMakePackageConfigHelpers)
set(RUNTIME_PACKAGE_NAME "runtime")
set(RUNTIME_PACKAGE_VERSION "9.0.0")
if(PRODUCT_SIDE STREQUAL "host")
    set(INSTALL_CONFIG_DIR ${CMAKE_HOST_SYSTEM_PROCESSOR}-linux/lib64/cmake/${RUNTIME_PACKAGE_NAME})
else()
    set(INSTALL_CONFIG_DIR ${CMAKE_HOST_SYSTEM_PROCESSOR}-linux/lib64/cmake/device/${RUNTIME_PACKAGE_NAME})
endif()
 
# Install the CMake configuration files
configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/runtimeConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/runtime-config.cmake"
    INSTALL_DESTINATION ${INSTALL_CONFIG_DIR}
    PATH_VARS
        CMAKE_INSTALL_PREFIX
        CMAKE_CURRENT_LIST_DIR
)
 
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/runtime-config-version.cmake"
    VERSION ${RUNTIME_PACKAGE_VERSION}
    COMPATIBILITY AnyNewerVersion
)
 
# Install the CMake config files
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/runtime-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/runtime-config-version.cmake"
    DESTINATION ${INSTALL_CONFIG_DIR} COMPONENT npu-runtime
)
 
# Export runtime targets that should be usable by other projects
# This creates alias namespaced targets like runtime::runtime, runtime::acl_rt, etc.
install(EXPORT runtime-targets
    FILE runtime-targets.cmake
    DESTINATION ${INSTALL_CONFIG_DIR} COMPONENT npu-runtime
)
 
unset(INSTALL_CONFIG_DIR)