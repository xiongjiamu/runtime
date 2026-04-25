# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
#
# protobuf-c integration. Uses system-installed libprotobuf-c / protoc-c
# (installed by install_deps.sh -- apt: libprotobuf-c-dev protobuf-c-compiler,
# yum/dnf: protobuf-c-devel protobuf-c-compiler, brew: protobuf-c).
#
# Exposes:
#   - target  : protobuf_c_static       (STATIC IMPORTED, or UNKNOWN IMPORTED)
#   - var     : PROTOBUF_C_INCLUDE_DIRS
#   - var     : PROTOC_C_PROGRAM        (used by protobuf_c_generate)
# -----------------------------------------------------------------------------------------------------------

if(TARGET protobuf_c_static)
    return()
endif()

# Locate protoc-c (the C code generator)
find_program(PROTOC_C_PROGRAM
    NAMES protoc-c protoc-gen-c
    DOC   "protobuf-c code generator"
)

# Locate libprotobuf-c. Prefer static; fall back to shared.
find_library(PROTOBUF_C_LIB
    NAMES protobuf-c libprotobuf-c.a libprotobuf-c
    DOC   "libprotobuf-c runtime library"
)

# Locate headers
find_path(PROTOBUF_C_INCLUDE_DIRS
    NAMES protobuf-c/protobuf-c.h
    DOC   "Directory containing protobuf-c/protobuf-c.h"
)

if(NOT PROTOC_C_PROGRAM OR NOT PROTOBUF_C_LIB OR NOT PROTOBUF_C_INCLUDE_DIRS)
    message(FATAL_ERROR
        "protobuf-c not found. Please install it first:\n"
        "  Debian/Ubuntu: sudo apt install libprotobuf-c-dev protobuf-c-compiler\n"
        "  RHEL/CentOS:   sudo yum install protobuf-c-devel protobuf-c-compiler\n"
        "  macOS:         brew install protobuf-c\n"
        "Or re-run: bash install_deps.sh")
endif()

message(STATUS "Found protoc-c        : ${PROTOC_C_PROGRAM}")
message(STATUS "Found libprotobuf-c   : ${PROTOBUF_C_LIB}")
message(STATUS "Found protobuf-c headers: ${PROTOBUF_C_INCLUDE_DIRS}")

get_filename_component(_PROTOBUF_C_LIB_EXT "${PROTOBUF_C_LIB}" EXT)
if("${_PROTOBUF_C_LIB_EXT}" STREQUAL ".a")
    add_library(protobuf_c_static STATIC IMPORTED GLOBAL)
else()
    add_library(protobuf_c_static UNKNOWN IMPORTED GLOBAL)
endif()

set_target_properties(protobuf_c_static PROPERTIES
    IMPORTED_LOCATION              ${PROTOBUF_C_LIB}
    INTERFACE_INCLUDE_DIRECTORIES  ${PROTOBUF_C_INCLUDE_DIRS}
)

set(PROTOC_C_PROGRAM       ${PROTOC_C_PROGRAM}       CACHE FILEPATH "Path to protoc-c"          FORCE)
set(PROTOBUF_C_INCLUDE_DIRS ${PROTOBUF_C_INCLUDE_DIRS} CACHE PATH     "protobuf-c include dir"  FORCE)
