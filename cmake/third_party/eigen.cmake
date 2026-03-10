# ----------------------------------------------------------------------------
# Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the Apache License Version 2.0.You may not use this file except in compliance with the License.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# Apache License for more details at
# http://www.apache.org/licenses/LICENSE-2.0
# ----------------------------------------------------------------------------
# Unified eigen cmake for all CANN components
# Version: 5.0.0

include_guard(GLOBAL)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(EIGEN_NAME "eigen")
set(EIGEN_VERSION "5.0.0")
set(EIGEN_FILE "eigen-${EIGEN_VERSION}.tar.gz")
set(EIGEN_URL "https://gitcode.com/cann-src-third-party/eigen/releases/download/${EIGEN_VERSION}-h0.trunk/${EIGEN_FILE}")
set(EIGEN_PKG_PATH ${CANN_3RD_LIB_PATH}/pkg/${EIGEN_FILE})
set(EIGEN_SRC_PATH ${CANN_3RD_LIB_PATH}/eigen)

if(EXISTS ${EIGEN_SRC_PATH}/CMakeLists.txt AND NOT FORCE_REBUILD_CANN_3RD)
    message(STATUS "[ThirdParty][eigen] Found in ${EIGEN_SRC_PATH}, skip rebuild")
    set(SOURCE_DIR ${EIGEN_SRC_PATH})
else()
    file(MAKE_DIRECTORY ${CANN_3RD_LIB_PATH}/pkg)

    if(EXISTS ${EIGEN_PKG_PATH})
        message(STATUS "[ThirdParty][eigen] Found local package: ${EIGEN_PKG_PATH}")
        set(EIGEN_PROJECT_URL "file://${EIGEN_PKG_PATH}")
    else()
        message(STATUS "[ThirdParty][eigen] Downloading from ${EIGEN_URL}")
        set(EIGEN_PROJECT_URL ${EIGEN_URL})
    endif()

    include(ExternalProject)
    ExternalProject_Add(third_party_eigen
        URL ${EIGEN_PROJECT_URL}
        TLS_VERIFY OFF
        DOWNLOAD_DIR ${CANN_3RD_LIB_PATH}/pkg
        SOURCE_DIR ${EIGEN_SRC_PATH}
        PREFIX third_party
        CONFIGURE_COMMAND ""
        BUILD_COMMAND ""
        INSTALL_COMMAND ""
    )
    ExternalProject_Get_Property(third_party_eigen SOURCE_DIR)
endif()

# 创建导入目标
add_library(Eigen INTERFACE IMPORTED)
target_compile_options(Eigen INTERFACE -w)
set_target_properties(Eigen PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${SOURCE_DIR}"
)
if(TARGET third_party_eigen)
    add_dependencies(Eigen third_party_eigen)
endif()

# 兼容性别名
add_library(Eigen3::Eigen ALIAS Eigen)
