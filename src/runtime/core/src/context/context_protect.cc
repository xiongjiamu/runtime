/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "context_protect.hpp"
#include "context.hpp"
#include "context_guard.hpp"
#include "common/inner_thread_local.hpp"

namespace cce {
namespace runtime {

ContextAcquire::ContextAcquire(Context *raw)
    : ContextAcquire(raw, InnerThreadLocalContainer::IsInternalContextAccess() ?
        ContextAccessMode::INTERNAL : ContextAccessMode::USER)
{
}

ContextAcquire::ContextAcquire(Context *raw, uint64_t expectedEpoch, ContextAccessMode mode)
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

ContextProtect::ContextProtect(Context *const protectCtx, const RefMode refMode) : ctx_(protectCtx)
{
    if ((ctx_ != nullptr) && (refMode == RefMode::NEW_IN_USE_REF)) {
        ctx_->ContextInUse();
    }
}

ContextProtect::~ContextProtect()
{
    if (unlikely(ctx_ == nullptr)) {
        return;
    }
    (void)ctx_->ContextOutUse();
    (void)ctx_->TryDeleteIfNeeded();
    ctx_ = nullptr;
}
}  // namespace runtime
}  // namespace cce
