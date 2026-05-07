/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "memory_c.hpp"

#include "base.hpp"
#include "cond_c.hpp"
#include "stream_c.hpp"

namespace cce {
namespace runtime {

rtError_t MemWriteValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    UNUSED(flag);

    rtWriteValueInfo_t info;
    info.addr = RtPtrToValue(devAddr);
    uint64_t writeValue = value;
    info.value = RtPtrToPtr<uint8_t*>(&writeValue);
    info.size = WRITE_VALUE_SIZE_TYPE_64BIT;
    return StreamWriteValue(&info, stm);
}

rtError_t MemWaitValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm)
{
    return CondMemWaitValue(devAddr, value, flag, stm);
}

} // namespace runtime
} // namespace cce
