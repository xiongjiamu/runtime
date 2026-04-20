/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_CONTEXT_GUARD_HPP
#define CCE_RUNTIME_CONTEXT_GUARD_HPP

#include <optional>

#include "common/inner_thread_local.hpp"
#include "context_manage.hpp"
#include "context_protect.hpp"

namespace cce {
namespace runtime {
class ContextAcquire {
public:
    ContextAcquire(Context *raw, ContextAccessMode mode)
        : err_(RT_ERROR_CONTEXT_NULL)
    {
        if (raw == nullptr) {
            return;
        }

        if (!ContextManage::CheckContextIsValid(raw, true, mode, &err_)) {
            return;
        }

        ctx_ = raw;
        guard_.emplace(ctx_, ContextProtect::RefMode::EXISTING_IN_USE_REF);
        err_ = RT_ERROR_NONE;
    }

    explicit ContextAcquire(Context *raw)
        : ContextAcquire(raw, InnerThreadLocalContainer::IsInternalContextAccess() ?
            ContextAccessMode::INTERNAL : ContextAccessMode::USER)
    {
    }

    ~ContextAcquire() = default;
    ContextAcquire(const ContextAcquire &) = delete;
    ContextAcquire &operator=(const ContextAcquire &) = delete;
    ContextAcquire(ContextAcquire &&) = delete;
    ContextAcquire &operator=(ContextAcquire &&) = delete;

    explicit operator bool() const
    {
        return ctx_ != nullptr;
    }

    Context *get() const
    {
        return ctx_;
    }

    Context *operator->() const
    {
        return ctx_;
    }

    Context &operator*() const
    {
        return *ctx_;
    }

    rtError_t error() const
    {
        return err_;
    }

private:
    Context *ctx_ = nullptr;
    rtError_t err_ = RT_ERROR_CONTEXT_NULL;
    std::optional<ContextProtect> guard_;
};
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_CONTEXT_GUARD_HPP
