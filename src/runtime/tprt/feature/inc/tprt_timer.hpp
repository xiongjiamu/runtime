/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_TPRT_TIMER_HPP__
#define __CCE_TPRT_TIMER_HPP__
#include <thread>
#include <chrono>
#include "tprt_error_code.h"

namespace cce {
namespace tprt {

class TprtTimer {
public:
    TprtTimer();
    ~TprtTimer();

    uint32_t Start(uint32_t interval, std::function<void()> task); 
    void Stop();

private:
    bool is_running_;
    uint32_t interval_;
    std::thread workerThread_;

    void RunPeriodicTask(std::function<void()> task);
};
}
}
#endif