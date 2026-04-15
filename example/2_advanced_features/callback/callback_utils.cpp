/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <functional>
#include <string>
#include <thread>
#include <sstream>
#ifndef WIN32
#include <pthread.h>
#endif
#include "callback_utils.h"

namespace CallbackUtils {
    bool IsLoopFlag(void *arg)
    {
        if (*(static_cast<bool *>(arg))) {
            return true;
        } else {
            return false;
        }
    }

    uint64_t GetCurrentUserThreadId()
    {
#ifndef WIN32
        return static_cast<uint64_t>(pthread_self());
#else
        return static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
#endif
    }

    std::string GetThreadId(std::thread::id tid)
    {
        std::ostringstream oss;
        oss << tid;
        std::string tidStr = oss.str();
        return tidStr;
    }
}
