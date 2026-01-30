# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

############ libacl_rt_impl.so ############
# This library is now a "filter library" (DT_FILTER) that exclusively redirects
# symbol resolution to libruntime.so. It contains no code itself.

add_library(acl_rt_impl SHARED
    acl_rt_impl_filter.c
)

set(ACL_INC_EXTERNAL_DIR ${CMAKE_CURRENT_LIST_DIR}/../../../include/external)

target_include_directories(acl_rt_impl PRIVATE
    ${ACL_INC_EXTERNAL_DIR}
    ${CMAKE_CURRENT_LIST_DIR}
)

target_compile_options(acl_rt_impl PRIVATE
    -fvisibility=hidden -O2 -Werror -fno-common
    -ftrapv
)

target_compile_definitions(acl_rt_impl PRIVATE
    OS_TYPE=0
    FUNC_VISIBILITY
)

# Use --filter to redirect all symbol lookups to libruntime.so
target_link_options(acl_rt_impl PRIVATE
    -Wl,--filter=libruntime.so
    -Wl,-Bsymbolic
    -Wl,--exclude-libs,ALL
    -Wl,--no-undefined
)

target_link_libraries(acl_rt_impl PRIVATE
    $<BUILD_INTERFACE:intf_pub>
    -Wl,--as-needed
    -ldl
    -lpthread
)
