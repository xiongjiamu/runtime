/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STREAM_CAPTURE_TYPES_HPP__
#define __CCE_RUNTIME_STREAM_CAPTURE_TYPES_HPP__

#include <cstdint>
#include <utility>
#include <vector>

namespace cce {
namespace runtime {

enum class StreamTaskGroupStatus : uint8_t { NONE, SAMPLE, UPDATE, BUTT };

struct TaskGroup {
    std::vector<std::pair<uint16_t, uint16_t>> taskIds; // streamId + taskId
    bool isUpdate{false};
    uint32_t updateTaskIndex{0};
};

}  // namespace runtime
}  // namespace cce

#endif // __CCE_RUNTIME_STREAM_CAPTURE_TYPES_HPP__
