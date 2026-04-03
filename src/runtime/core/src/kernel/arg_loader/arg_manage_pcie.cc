/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "task_info.hpp"
#include "device.hpp"
#include "stream.hpp"
#include "task_res.hpp"
#include "error_message_manage.hpp"
#include "stars_arg_manager.hpp"

namespace cce {
namespace runtime {

rtError_t PcieArgManage::MallocArgMem(void *&devAddr, void *&hostAddr)
{
    UNUSED(hostAddr);
    Device * const dev = stream_->Device_();
    devAddr = stream_->taskResMang_->MallocPcieBarBuffer(argPoolSize_, dev, false);
    if (devAddr == nullptr) {
        RT_LOG(RT_LOG_WARNING, "Alloc stream args pool pcie bar mem failed, size=%u, device_id=%u.",
            argPoolSize_, dev->Id_());
        return RT_ERROR_MEMORY_ALLOCATION;
    }
    return RT_ERROR_NONE;
}

void PcieArgManage::FreeArgMem()
{
    Device * const dev = stream_->Device_();
    const uint32_t devId = dev->Id_();
    (void)dev->Driver_()->PcieHostUnRegister(devArgResBaseAddr_, devId);
    (void)dev->Driver_()->DevMemFree(devArgResBaseAddr_, devId);
}

bool PcieArgManage::AllocStmPool(const uint32_t size, StarsArgLoaderResult * const result)
{
    uint32_t startPos = UINT32_MAX;
    uint32_t endPos = UINT32_MAX;
    if (!AllocStmArgPos(size, startPos, endPos)) {
        return false;
    }
    result->kerArgs = static_cast<void *>((RtPtrToPtr<uint8_t *, void *>(devArgResBaseAddr_) + startPos));
    result->stmArgPos = endPos;
    return true;
}

rtError_t PcieArgManage::AllocCopyPtr(const uint32_t size, const bool useArgPool, AllocPolicy allocPolicy,
    bool needCopy, StarsArgLoaderResult* const result)
{
    // stars argPool 专用路径：pool 失败不回退
    if (allocPolicy == AllocPolicy::AP_ARG_POOL_NO_FALLBACK) {
        if (needCopy && useArgPool && AllocStmPool(size, result)) {
            result->allocatedEntrySize = 0U;
            return RT_ERROR_NONE;
        }
        return RT_ERROR_INVALID_VALUE;
    }

    // starsv2 FAST_LAUNCH pool 路径
    if (needCopy && useArgPool && AllocStmPool(size, result)) {
        result->allocatedEntrySize = 0U;
        return RT_ERROR_NONE;
    }

    ArgLoaderResult res = {};
    rtError_t error;

    if (allocPolicy == AllocPolicy::AP_DEFAULT) {
        // starsv2 路径：现有逻辑不变
        if (!needCopy) {
            return RT_ERROR_NONE; // starsv2 no-copy实际应在LoadArgs返回，此处为兜底
        }
        error = stream_->Device_()->ArgLoader_()->AllocCopyPtr(size, &res);
        result->allocatedEntrySize = 0U;
    } else if (!needCopy && allocPolicy == AllocPolicy::AP_MIX_KRN) {
        // stars LoadForMix no-copy：分配 Handle + 设备内存（原始 LoadForMix 语义）
        // freeArgs=true 保持不变（设备内存已分配，回收时释放）
        error = stream_->Device_()->ArgLoader_()->AllocCopyPtrWithPolicy(size, allocPolicy, &res);
    } else if (!needCopy) {
        // stars 其他路径 no-copy：分配 Handle（freeArgs=false），按历史行为填充字段
        error = stream_->Device_()->ArgLoader_()->AllocNoCopyHandle(result->kerArgs, &res);
        result->allocatedEntrySize = 0U;
    } else {
        // stars need-copy 路径
        error = stream_->Device_()->ArgLoader_()->AllocCopyPtrWithPolicy(size, allocPolicy, &res);
    }

    if (error == RT_ERROR_NONE) {
        result->kerArgs = res.kerArgs;
        result->handle = res.handle;
        result->allocatedEntrySize = res.allocatedEntrySize;
    }
    return error;
}

rtError_t PcieArgManage::H2DArgCopy(const StarsArgLoaderResult * const result, void * const args, const uint32_t size)
{
    rtError_t error = RT_ERROR_NONE;
    Handle *handle = static_cast<Handle *>(result->handle);
    if (handle != nullptr) {
        error = handle->argsAlloc->H2DMemCopy(result->kerArgs, args, static_cast<uint64_t>(size));
        ERROR_RETURN_MSG_INNER(error, "H2DMemCopy failed, kind=%d, retCode=%#x.",
            static_cast<int32_t>(RT_MEMCPY_HOST_TO_DEVICE), static_cast<uint32_t>(error));
    } else {
        const errno_t ret = memcpy_s(result->kerArgs, static_cast<uint64_t>(size), args, static_cast<uint64_t>(size));
        COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, ret != EOK, RT_ERROR_DRV_MEMORY,
            "Pcie bar memcpy failed, kind=%d, ret=%d.", RT_MEMCPY_HOST_TO_DEVICE, ret);
    }
    return error;
}

void PcieArgManage::RecycleDevLoader(void * const handle)
{
    (void)stream_->Device_()->ArgLoader_()->Release(handle);
}

}
}