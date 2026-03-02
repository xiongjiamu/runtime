# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

if (BUILD_WITH_INSTALLED_DEPENDENCY_CANN_PKG)
    set(PACKAGE_NAME "package_comm")
    set(GIT_TAG "test_01")
    message("package_common start download")
    set(PACKAGE_CODE_PATH "${CMAKE_INSTALL_PREFIX}/../../")

    # 默认配置的boost不存在则下载
    if (NOT EXISTS "${PACKAGE_CODE_PATH}/cmake_framework/package_common/package.py")
        include(FetchContent)
        FetchContent_Declare(
            ${PACKAGE_NAME}
            GIT_REPOSITORY "https://gitcode.com/cann/cmake-dev.git"
            GIT_TAG "${GIT_TAG}"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            SOURCE_DIR "${PACKAGE_CODE_PATH}"
        )

        FetchContent_MakeAvailable("${PACKAGE_NAME}")
    else ()
        file(COPY "${PACKAGE_CODE_PATH}/cmake_framework/package_common"
            DESTINATION "${CMAKE_INSTALL_PREFIX}/../tmp/tmp")
    endif()
endif()