# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

macro(fetch_common_cmake)
    if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
        if(OPEN_SOURCE_DIR AND IS_DIRECTORY "${OPEN_SOURCE_DIR}/cmake")
            set(COMMON_CMAKE_DIR "${OPEN_SOURCE_DIR}/cmake")
        else()
            include(FetchContent)
            FetchContent_Declare(
                cmake-dev
                GIT_REPOSITORY https://gitcode.com/cann/cmake.git
                GIT_TAG        master
                SOURCE_DIR     ${CMAKE_SOURCE_DIR}/cmake-dev
            )
            # 下载并可用
            FetchContent_MakeAvailable(cmake-dev)
            set(COMMON_CMAKE_DIR "${CMAKE_SOURCE_DIR}/cmake-dev")
        endif()
        include("${COMMON_CMAKE_DIR}/prepare.cmake")
    endif()
endmacro()
