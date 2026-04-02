/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_CONTEXT_OP_GUARD_HPP
#define CCE_RUNTIME_CONTEXT_OP_GUARD_HPP

namespace cce {
namespace runtime {

class ContextOpGuard {
public:
    explicit ContextOpGuard(Context *const ctx) : ctx_(ctx)
    {}
    ~ContextOpGuard()
    {
        if (ctx_ != nullptr) {
            ctx_->UnpinActiveOp();
        }
    }

    ContextOpGuard(const ContextOpGuard &) = delete;
    ContextOpGuard &operator=(const ContextOpGuard &) = delete;

private:
    Context *ctx_;
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_CONTEXT_OP_GUARD_HPP
