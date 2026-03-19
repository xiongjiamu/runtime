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

set(RUNTIME_SOMA_API_SRC_FILES
    ${RUNTIME_SOMA_DIR}/api_c_soma.cc
)

set(RUNTIME_SOMA_SRC_FILES
    ${RUNTIME_SOMA_DIR}/api_impl_soma.cc
    ${RUNTIME_SOMA_DIR}/soma.cc
    ${RUNTIME_SOMA_DIR}/stream_mem_pool.cc
)
