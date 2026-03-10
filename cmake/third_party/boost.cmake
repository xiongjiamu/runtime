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
# Unified boost cmake for all CANN components
# Version: 1.87.0

include_guard(GLOBAL)

set(BOOST_NAME "boost")
set(BOOST_VERSION "1.87.0")
set(BOOST_FILE "boost_${BOOST_VERSION_MAJOR}_${BOOST_VERSION_MINOR}_${BOOST_VERSION_PATCH}.tar.gz")
string(REPLACE "." "_" BOOST_VERSION_STR ${BOOST_VERSION})
set(BOOST_FILE "boost_${BOOST_VERSION_STR}.tar.gz")
set(BOOST_URL "https://gitcode.com/cann-src-third-party/boost/releases/download/v${BOOST_VERSION}/${BOOST_FILE}")
set(BOOST_PKG_PATH ${CANN_3RD_LIB_PATH}/${BOOST_FILE})
set(BOOST_SRC_PATH ${CANN_3RD_LIB_PATH}/boost)

if(NOT EXISTS ${BOOST_SRC_PATH}/boost/config.hpp)
    if(EXISTS ${BOOST_PKG_PATH})
        # 离线编译场景，优先使用已下载的包
        message(STATUS "[ThirdParty][boost] Found local package: ${BOOST_PKG_PATH}")
        set(BOOST_PROJECT_URL ${BOOST_PKG_PATH})
    else()
        # 下载并解压
        message(STATUS "[ThirdParty][boost] Downloading from ${BOOST_URL}")
        set(BOOST_PROJECT_URL ${BOOST_URL})
    endif()

    include(ExternalProject)
    ExternalProject_Add(third_party_boost
        URL ${BOOST_PROJECT_URL}
        URL_HASH SHA256=f55c340aa49763b1925ccf02b2e83f35fdcf634c9d5164a2acb87540173c741d
        DOWNLOAD_NO_EXTRACT FALSE
        DOWNLOAD_NO_PROGRESS TRUE
        DOWNLOAD_DIR ${CANN_3RD_LIB_PATH}
        SOURCE_DIR ${BOOST_SRC_PATH}
        CONFIGURE_COMMAND ""    # 无需编译，只需解压
        BUILD_COMMAND ""
        INSTALL_COMMAND ""
    )
endif()

# 创建导入目标
add_library(boost INTERFACE IMPORTED)
set_target_properties(boost PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES ${BOOST_SRC_PATH}
)
