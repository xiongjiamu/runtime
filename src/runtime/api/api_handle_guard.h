/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef API_HANDLE_GUARD_H
#define API_HANDLE_GUARD_H

#include "runtime_handle_guard.h"

namespace cce {
namespace runtime {

template <typename HandleT, typename ObjectT>
HandleT ExportEmbeddedHandle(ObjectT *realObj)
{
    return (realObj == nullptr) ? nullptr : RtPtrToPtr<HandleT>(realObj->GetInnerHandle());
}

template <typename HandleT, typename ObjectT>
void StoreOptionalEmbeddedHandle(ObjectT *realObj, HandleT *handleOut)
{
    if (handleOut != nullptr) {
        *handleOut = ExportEmbeddedHandle<HandleT>(realObj);
    }
}

} // namespace runtime
} // namespace cce

#endif // API_HANDLE_GUARD_H
