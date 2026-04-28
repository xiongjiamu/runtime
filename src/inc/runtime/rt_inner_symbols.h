/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RT_RT_INNER_SYMBOLS_H__
#define CCE_RT_RT_INNER_SYMBOLS_H__

#include "runtime/base.h"

#ifdef __cplusplus
extern "C" {
#endif

// Symbol flags definition
#define RT_VAR_FLAG_EXT    0x01U  // external symbol
#define RT_VAR_FLAG_GLOBAL 0x02U  // global symbol

/**
 * @ingroup runtime_symbols
 * @brief Register variable symbol mapping relationship
 * @param binHandle [IN] binary handle (Program pointer)
 * @param hostVar [IN] host symbol pointer
 * @param deviceVarName [IN] device symbol name
 * @param size [IN] symbol size
 * @param flags [IN] symbol attribute flags (bit0: ext; bit1: global)
 * @param reserve [IN] reserved parameter
 * @note This API is pkg_inc interface, not exposed to ACL users
 */
RTS_API void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
                                size_t size, uint32_t flags, void *reserve);

/**
 * @ingroup runtime_symbols
 * @brief Lookup symbol information by host variable pointer
 * @param hostVar [IN] host symbol pointer
 * @param devPtr [OUT] device symbol address
 * @param size [OUT] symbol size
 * @retval ACL_RT_SUCCESS success
 * @retval ACL_ERROR_RT_INVALID_SYMBOL symbol not found
 * @retval ACL_ERROR_RT_PARAM_INVALID invalid parameter
 * @note Returns ACL external error code after conversion through GetRtExtErrCodeAndSetGlobalErr
 */
RTS_API rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size);

#ifdef __cplusplus
}
#endif

#endif // CCE_RT_RT_INNER_SYMBOLS_H__