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

#include <cstdint>
#include <optional>

#include "context.hpp"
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

    // Epoch-aware acquire: verifies that raw is still the same Context instance
    // it was when the caller snapshotted expectedEpoch. Defeats pointer-reuse
    // spoofing where a freed Context's address was reallocated to a new Context
    // that happens to pass existence/magic/state checks.
    ContextAcquire(Context *raw, uint64_t expectedEpoch, ContextAccessMode mode)
        : err_(RT_ERROR_CONTEXT_NULL)
    {
        if (raw == nullptr) {
            return;
        }
        if (expectedEpoch == Context::INVALID_EPOCH) {
            err_ = RT_ERROR_CONTEXT_DEL;
            return;
        }

        if (!ContextManage::CheckContextIsValid(raw, true, mode, &err_)) {
            return;
        }

        // In-use ref acquired; Context cannot be deleted now.
        // Epoch is stable for the rest of this object's life (non-primary) or
        // changes only in AttachDevice (primary) which cannot fire while we
        // hold the ref. Safe to compare without the tracking lock.
        if (raw->Epoch() != expectedEpoch) {
            (void)raw->ContextOutUse();
            (void)raw->TryDeleteIfNeeded();
            err_ = RT_ERROR_CONTEXT_DEL;
            return;
        }

        ctx_ = raw;
        guard_.emplace(ctx_, ContextProtect::RefMode::EXISTING_IN_USE_REF);
        err_ = RT_ERROR_NONE;
    }

    explicit ContextAcquire(Context *raw);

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

#define ACQUIRE_CTX_OR_RETURN(GUARD, CTX, RAW_CTX, MODE, format, ...) \
    const ContextAcquire GUARD((RAW_CTX), (MODE)); \
    Context * const CTX = (GUARD).get(); \
    COND_RETURN_ERROR_MSG_INNER(!(GUARD), (GUARD).error(), format, ##__VA_ARGS__)

#define ACQUIRE_EPOCH_CTX_OR_RETURN(GUARD, CTX, RAW_CTX, EPOCH, MODE, format, ...) \
    const ContextAcquire GUARD((RAW_CTX), (EPOCH), (MODE)); \
    Context * const CTX = (GUARD).get(); \
    COND_RETURN_ERROR_MSG_INNER(!(GUARD), (GUARD).error(), format, ##__VA_ARGS__)

#define ACQUIRE_STREAM_CTX_OR_RETURN(GUARD, CTX, STM, MODE, format, ...) \
    ACQUIRE_CTX_OR_RETURN(GUARD, CTX, ((STM) == nullptr ? nullptr : (STM)->Context_()), MODE, format, ##__VA_ARGS__)

#define ACQUIRE_MODEL_CTX_OR_RETURN(GUARD, CTX, MODEL, MODE, format, ...) \
    ACQUIRE_CTX_OR_RETURN(GUARD, CTX, ((MODEL) == nullptr ? nullptr : (MODEL)->Context_()), MODE, format, ##__VA_ARGS__)
}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_CONTEXT_GUARD_HPP
