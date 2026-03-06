# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

include_guard(GLOBAL)
if (TARGET intf_pub)
    return()
endif()

############ intf_pub_base ############
add_library(intf_pub_base INTERFACE)

target_compile_options(intf_pub_base INTERFACE
    -Wall
    -fPIC
    -fstack-protector-strong
    $<$<CONFIG:Debug>:-g>
    $<$<BOOL:${ENABLE_GCOV}>:-fprofile-arcs -ftest-coverage>
    $<$<BOOL:${ENABLE_ASAN}>:-fsanitize=address -fsanitize=leak -fsanitize-recover=address,all -fno-stack-protector -fno-omit-frame-pointer -g>
)



target_compile_options(intf_pub_base INTERFACE

# Delete the component after clearing the warning

-Wno-error

# Delete the component after clearing the warning

-Wno-error=format

-Wextra

-Wundef

-Wunused

-Wcast-qual

-Wpointer-arith

-Wdate-time

-Wfloat-equal

-Wformat=2

-Wshadow

-Wsign-compare

-Wvla

-Wdisabled-optimization

-Wempty-body

-Wignored-qualifiers

-Wimplicit-fallthrough=3

-Wtype-limits

-Wshift-negative-value

-Wswitch-default

-Wframe-larger-than=32768

-Wshift-overflow=2

-Wwrite-strings

-Wmissing-format-attribute

-Wformat-nonliteral

-Wduplicated-cond

-Wtrampolines

-Wlogical-op

-Wsuggest-attribute=format

-Wduplicated-branches

-Wmissing-include-dirs

-Wformat-signedness

-Wmissing-declarations

-Wreturn-local-addr

-Wredundant-decls

-Wfloat-conversion

$<$<COMPILE_LANGUAGE:C>:-Wmissing-prototypes>

$<$<COMPILE_LANGUAGE:CXX>:-Woverloaded-virtual>

$<$<COMPILE_LANGUAGE:CXX>:-Wnon-virtual-dtor>

$<$<COMPILE_LANGUAGE:CXX>:-Wdelete-non-virtual-dtor>

$<$<COMPILE_LANGUAGE:CXX>:-Wsized-deallocation>

$<$<COMPILE_LANGUAGE:CXX>:-Wno-conversion-null>

)


target_compile_definitions(intf_pub_base INTERFACE
    # _GLIBCXX_USE_CXX11_ABI=0
    $<$<STREQUAL:${PRODUCT_SIDE},device>:_GLIBCXX_USE_CXX11_ABI=1>
    $<$<NOT:$<STREQUAL:${PRODUCT_SIDE},device>>:_GLIBCXX_USE_CXX11_ABI=0>
    $<$<CONFIG:Release>:CFG_BUILD_NDEBUG>
    $<$<CONFIG:Debug>:CFG_BUILD_DEBUG>
    LINUX=0
    $<$<BOOL:${ENABLE_TEST}>:SUPPORT_LARGE_MODEL_ENABLE=1>
)

target_link_options(intf_pub_base INTERFACE
    -Wl,-z,relro
    -Wl,-z,now
    -Wl,-z,noexecstack
    $<$<CONFIG:Release>:-Wl,--build-id=none>
    $<$<CONFIG:Release>:-s>
    $<$<BOOL:${ENABLE_GCOV}>:-fprofile-arcs -ftest-coverage>
    $<$<BOOL:${ENABLE_ASAN}>:-fsanitize=address -fsanitize=leak -fsanitize-recover=address>
)

target_link_libraries(intf_pub_base INTERFACE
    $<$<BOOL:${ENABLE_GCOV}>:-lgcov>
    -lpthread
)

############ intf_pub c++11 ############
add_library(intf_pub INTERFACE)

target_compile_options(intf_pub INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:-std=c++17>
)

target_link_libraries(intf_pub INTERFACE
    $<BUILD_INTERFACE:intf_pub_base>
)

############ intf_pub c++17 ############
add_library(intf_pub_cxx17 INTERFACE)

target_compile_options(intf_pub_cxx17 INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:-std=c++17>
)

target_link_libraries(intf_pub_cxx17 INTERFACE
    $<BUILD_INTERFACE:intf_pub_base>
)

############ ccache ############
find_program(CCACHE_FOUND ccache)
set(CMAKE_C_COMPILER_LAUNCHER ${CCACHE_FOUND} CACHE PATH "cache Compiler")
set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_FOUND} CACHE PATH "cache Compiler")
message(STATUS "CMAKE_C_COMPILER_LAUNCHER:${CMAKE_C_COMPILER_LAUNCHER}")
message(STATUS "CMAKE_CXX_COMPILER_LAUNCHER:${CMAKE_CXX_COMPILER_LAUNCHER}")
