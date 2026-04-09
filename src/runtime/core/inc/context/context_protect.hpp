/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_CONTEXT_PROTECT_HPP
#define CCE_RUNTIME_CONTEXT_PROTECT_HPP

#include <cstdint>

namespace cce {
namespace runtime {
class Context;
class ContextProtect {
public:
    enum class RefMode : uint8_t {
        // Acquire a new in-use reference in the constructor.
        NEW_IN_USE_REF,
        // Reuse an in-use reference that the caller has already acquired.
        EXISTING_IN_USE_REF,
    };

    ContextProtect(Context *const protectCtx, const RefMode refMode);
    virtual ~ContextProtect();
    ContextProtect(const ContextProtect &) = delete;
    ContextProtect &operator=(const ContextProtect &) = delete;
    ContextProtect(ContextProtect &&) = delete;
    ContextProtect &operator=(ContextProtect &&) = delete;

private:
    Context *ctx_;
};
}
}
#endif  // CCE_RUNTIME_CONTEXT_PROTECT_HPP
