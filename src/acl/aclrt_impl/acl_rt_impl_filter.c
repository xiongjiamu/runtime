/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * This file provides dummy symbol definitions for the Filter Library.
 * These symbols are required for:
 * 1. DT_FILTER mechanism to work correctly
 * 2. Tool-side LD_PRELOAD + dlsym interception compatibility
 *
 * The actual implementations reside in libruntime.so, which the DT_FILTER
 * mechanism redirects to at runtime.
 */

#ifdef FUNC_VISIBILITY
#undef FUNC_VISIBILITY
#endif
#define FUNC_VISIBILITY __attribute__((visibility("default")))

/* Device Management */
FUNC_VISIBILITY void aclrtSetDeviceImpl() {}
FUNC_VISIBILITY void aclrtResetDeviceImpl() {}
FUNC_VISIBILITY void aclrtGetDeviceImpl() {}
FUNC_VISIBILITY void aclrtCreateContextImpl() {}
FUNC_VISIBILITY void aclrtQueryDeviceStatusImpl() {}
FUNC_VISIBILITY void aclrtGetDeviceCountImpl() {}
FUNC_VISIBILITY void aclrtGetDeviceInfoImpl() {}
FUNC_VISIBILITY void aclrtGetSocNameImpl() {}

/* Memory Management */
FUNC_VISIBILITY void aclrtMallocImpl() {}
FUNC_VISIBILITY void aclrtFreeImpl() {}
FUNC_VISIBILITY void aclrtMapMemImpl() {}
FUNC_VISIBILITY void aclrtUnmapMemImpl() {}
FUNC_VISIBILITY void aclrtMallocWithCfgImpl() {}
FUNC_VISIBILITY void aclrtMemsetImpl() {}
FUNC_VISIBILITY void aclrtMemcpyImpl() {}

/* IPC Memory */
FUNC_VISIBILITY void aclrtIpcMemGetExportKeyImpl() {}
FUNC_VISIBILITY void aclrtIpcMemImportByKeyImpl() {}
FUNC_VISIBILITY void aclrtIpcMemCloseImpl() {}

/* Binary & Kernel */
FUNC_VISIBILITY void aclrtBinaryLoadFromFileImpl() {}
FUNC_VISIBILITY void aclrtBinaryGetFunctionImpl() {}
FUNC_VISIBILITY void aclrtBinaryGetFunctionByEntryImpl() {}
FUNC_VISIBILITY void aclrtBinaryLoadFromDataImpl() {}
FUNC_VISIBILITY void aclrtCreateBinaryImpl() {}
FUNC_VISIBILITY void aclrtBinaryLoadImpl() {}
FUNC_VISIBILITY void aclrtLaunchKernelWithConfigImpl() {}
FUNC_VISIBILITY void aclrtLaunchKernelImpl() {}
FUNC_VISIBILITY void aclrtLaunchKernelWithHostArgsImpl() {}
FUNC_VISIBILITY void aclrtGetFunctionAttributeImpl() {}

/* Kernel Args */
FUNC_VISIBILITY void aclrtKernelArgsAppendImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsAppendPlaceHolderImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsGetPlaceHolderBufferImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsFinalizeImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsInitImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsInitByUserMemImpl() {}
FUNC_VISIBILITY void aclrtKernelArgsParaUpdateImpl() {}

/* Model RI (Runtime Instance) */
FUNC_VISIBILITY void aclmdlRICaptureBeginImpl() {}
FUNC_VISIBILITY void aclmdlRICaptureEndImpl() {}
FUNC_VISIBILITY void aclmdlRIBindStreamImpl() {}
FUNC_VISIBILITY void aclmdlRIUnbindStreamImpl() {}