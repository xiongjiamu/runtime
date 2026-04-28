/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "runtime_operation_guard.hpp"

#include <atomic>

namespace cce {
namespace runtime {
namespace {
std::atomic<RuntimeOperationChecker> &GetOperationChecker()
{
    static std::atomic<RuntimeOperationChecker> checker(nullptr);
    return checker;
}

std::atomic<RuntimeContextDestroyHandler> &GetContextDestroyHandler()
{
    static std::atomic<RuntimeContextDestroyHandler> handler(nullptr);
    return handler;
}

std::atomic<RuntimeContextLockProvider> &GetContextLockProvider()
{
    static std::atomic<RuntimeContextLockProvider> provider(nullptr);
    return provider;
}
} // namespace

void RuntimeOperationGuard::RegisterOperationChecker(RuntimeOperationChecker checker)
{
    GetOperationChecker().store(checker, std::memory_order_release);
}

void RuntimeOperationGuard::RegisterContextDestroyHandler(RuntimeContextDestroyHandler handler)
{
    GetContextDestroyHandler().store(handler, std::memory_order_release);
}

void RuntimeOperationGuard::RegisterContextLockProvider(RuntimeContextLockProvider provider)
{
    GetContextLockProvider().store(provider, std::memory_order_release);
}

rtError_t RuntimeOperationGuard::Check(Context * const ctx, const char * const funcName)
{
    RuntimeOperationChecker const checker = GetOperationChecker().load(std::memory_order_acquire);
    if (checker == nullptr) {
        return RT_ERROR_NONE;
    }

    return checker(ctx, funcName);
}

void RuntimeOperationGuard::NotifyContextDestroy(Context * const ctx)
{
    RuntimeContextDestroyHandler const handler = GetContextDestroyHandler().load(std::memory_order_acquire);
    if (handler != nullptr) {
        handler(ctx);
    }
}

std::mutex *RuntimeOperationGuard::GetContextCaptureLock(Context * const ctx)
{
    RuntimeContextLockProvider const provider = GetContextLockProvider().load(std::memory_order_acquire);
    if (provider == nullptr) {
        return nullptr;
    }

    return provider(ctx);
}
} // namespace runtime
} // namespace cce
