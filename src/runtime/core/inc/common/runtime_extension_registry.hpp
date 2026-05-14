/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_EXTENSION_REGISTRY_HPP
#define CCE_RUNTIME_EXTENSION_REGISTRY_HPP

#include "base.hpp"
#include <mutex>

namespace cce {
namespace runtime {
class Context;

using RuntimeContextDestroyHandler = void (*)(Context *ctx);
using RuntimeContextLockProvider = std::mutex *(*)(Context *ctx);

class RuntimeExtensionRegistry {
public:
    static void RegisterContextDestroyHandler(RuntimeContextDestroyHandler handler);
    static void RegisterContextLockProvider(RuntimeContextLockProvider provider);

    static void NotifyContextDestroy(Context *ctx);
    static std::mutex *GetContextCaptureLock(Context *ctx);
};
} // namespace runtime
} // namespace cce

#endif // CCE_RUNTIME_EXTENSION_REGISTRY_HPP
