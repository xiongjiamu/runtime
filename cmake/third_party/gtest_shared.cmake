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
# GTest Shared Library main entry - Dispatches to version-specific cmake file
# Use environment variable GTEST_VERSION to specify version (e.g., 1.14.0, 1.12.0)

include_guard(GLOBAL)

# Get GTest version from environment or use default
if(DEFINED ENV{GTEST_VERSION})
    set(GTEST_SELECTED_VERSION $ENV{GTEST_VERSION})
    message(STATUS "[ThirdParty][gtest_shared] Using version from environment: ${GTEST_SELECTED_VERSION}")
else()
    set(GTEST_SELECTED_VERSION "1.14.0")
    message(STATUS "[ThirdParty][gtest_shared] Using default version: ${GTEST_SELECTED_VERSION}")
endif()

# Validate version
set(SUPPORTED_GTEST_VERSIONS "1.14.0;1.12.0")
if(NOT GTEST_SELECTED_VERSION IN_LIST SUPPORTED_GTEST_VERSIONS)
    message(WARNING "[ThirdParty][gtest_shared] Version ${GTEST_SELECTED_VERSION} not in supported list: ${SUPPORTED_GTEST_VERSIONS}")
    message(WARNING "[ThirdParty][gtest_shared] Falling back to default version 1.14.0")
    set(GTEST_SELECTED_VERSION "1.14.0")
endif()

# Include version-specific cmake file
set(GTEST_VERSION_CMAKE_DIR ${CMAKE_CURRENT_LIST_DIR}/../gtest/v${GTEST_SELECTED_VERSION})
if(EXISTS ${GTEST_VERSION_CMAKE_DIR}/gtest_shared.cmake)
    message(STATUS "[ThirdParty][gtest_shared] Including version-specific file: v${GTEST_SELECTED_VERSION}/gtest_shared.cmake")
    include(${GTEST_VERSION_CMAKE_DIR}/gtest_shared.cmake)
else()
    message(FATAL_ERROR "[ThirdParty][gtest_shared] Version-specific cmake file not found: ${GTEST_VERSION_CMAKE_DIR}/gtest_shared.cmake")
endif()
