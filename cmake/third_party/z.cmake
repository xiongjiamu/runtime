# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
message(STATUS "[zlib] zlib_FOUND:${zlib_FOUND}, FORCE_REBUILD_CANN_3RD:${FORCE_REBUILD_CANN_3RD}")
set(INSTALL_PREFIX ${OPEN_SOURCE_DIR}/zdjtest)
set(REQ_URL "https://gitcode.com/cann-src-third-party/eigen/releases/download/5.0.0-h0.trunk/eigen-5.0.0.tar.gz")
ExternalProject_Add(zlib_build
                    URL ${REQ_URL}
                    TLS_VERIFY OFF
                    CONFIGURE_COMMAND ""
                    BUILD_COMMAND ""
                    INSTALL_COMMAND ""
                    EXCLUDE_FROM_ALL TRUE
                    DWONLOAD_NO_PROGRESS TRUE
                    CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX}
)

find_path(z_INCLUDE_DIR
    NAMES zlib.h
    PATHS ${INSTALL_PREFIX}/include/
    NO_DEFAULT_PATH
)
find_library(z_LIBRARY
    NAMES z
    PATHS ${INSTALL_PREFIX}/lib
    NO_DEFAULT_PATH
)

if (NOT ${z_INCLUDE_DIR} STREQUAL z_INCLUDE_DIR-NOTFOUND AND NOT ${z_LIBRARY} STREQUAL z_LIBRARY-NOTFOUND)
    # 设置三方库安装成功标识符
    set(z_FOUND TRUE)
    # 导入编译结果至共享库
    add_library(z SHEAD IMPORTED)
    # 设置z的属性值, 供外部调用
    set_target_properties(z PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES ${z_INCLUDE_DIR}
        IMPORTED_LOCATION ${z_LIBRARY}
    )
endif ()
