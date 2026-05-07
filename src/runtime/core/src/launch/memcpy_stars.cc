/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "memcpy_c.hpp"
#include "inner_thread_local.hpp"
#include "context.hpp"
#include "stream.hpp"
#include "task.hpp"
#include "device.hpp"
#include "task_to_sqe.hpp"

namespace cce {
namespace runtime {

rtError_t MemcopyAsync(
    void* const dst, const uint64_t destMax, const void* const src, const uint64_t cpySize, const rtMemcpyKind_t kind,
    Stream* const stm, uint64_t* const realSize, const std::shared_ptr<void>& guardMem,
    const rtTaskCfgInfo_t* const cfgInfo, const rtD2DAddrCfgInfo_t* const addrCfg)
{
    UNUSED(destMax);
    TaskInfo submitTask = {};
    rtError_t errorReason;

    NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL);

    TaskInfo* rtMemcpyAsyncTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_MEMCPY, errorReason);
    NULL_PTR_RETURN_MSG(rtMemcpyAsyncTask, errorReason);

    rtError_t error = MemcpyAsyncTaskInitV3(rtMemcpyAsyncTask, kind, src, dst, cpySize, cfgInfo, addrCfg);
    if (error != RT_ERROR_NONE) {
        goto ERROR_RECYCLE;
    }
    *realSize = rtMemcpyAsyncTask->u.memcpyAsyncTaskInfo.size;
    if (guardMem != nullptr) {
        rtMemcpyAsyncTask->u.memcpyAsyncTaskInfo.guardMemVec->emplace_back(guardMem);
    }

    error = stm->Device_()->SubmitTask(rtMemcpyAsyncTask);
    if (error != RT_ERROR_NONE) {
        goto ERROR_RECYCLE;
    }

    GET_THREAD_TASKID_AND_STREAMID(rtMemcpyAsyncTask, stm->AllocTaskStreamId());
    return RT_ERROR_NONE;

ERROR_RECYCLE:
    (void)stm->Device_()->GetTaskFactory()->Recycle(rtMemcpyAsyncTask);
    return error;
}

rtError_t MemcpyAsyncPtr(void *memcpyAddrInfo, const uint64_t count, Stream *stm,
    const rtTaskCfgInfo_t *cfgInfo, const std::shared_ptr<void> &guardMem, const bool isMemcpyDesc)
{
    TaskInfo submitTask = {};
    rtError_t errorReason;
    TaskInfo *cpyAsyncTask = stm->AllocTask(&submitTask, TS_TASK_TYPE_MEMCPY, errorReason);
    NULL_PTR_RETURN_MSG(cpyAsyncTask, errorReason);

    rtStarsSdmaSqe_t sdmaSqe = {};
    uint64_t dstMax = 16U;
    uint64_t copySize = sizeof(rtStarsSdmaSqe_t);
    if (isMemcpyDesc) {
        dstMax = MEMCPY_DESC_LENGTH_OFFSET;
        copySize = MEMCPY_DESC_LENGTH_OFFSET;
        InitStarsSdmaSqe(&sdmaSqe, 0ULL, stm, cfgInfo);
    } else {
        InitStarsSdmaSqe(&sdmaSqe, count, stm, cfgInfo);
    }
    RT_LOG(RT_LOG_INFO, "memcpyAddrInfo=0x%lx , qos=%u",
        RtPtrToValue<void *>(memcpyAddrInfo), sdmaSqe.qos);

    Device *dev = stm->Device_();
    rtError_t error = RT_ERROR_NONE;
    if (dev->Driver_()->GetRunMode() == RT_RUN_MODE_ONLINE) {
        error = dev->Driver_()->MemCopySync(memcpyAddrInfo, dstMax, &sdmaSqe, copySize, RT_MEMCPY_HOST_TO_DEVICE);
        if (error != RT_ERROR_NONE) {
            ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
                "Failed to memory copy stream info, device_id=%u, size=%zu, retCode=%#x.",
                dev->Id_(), copySize, error);
        }
        error = dev->Driver_()->DevMemFlushCache(RtPtrToValue<void *>(memcpyAddrInfo), dstMax);
        if (error != RT_ERROR_NONE) {
            ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to flush stream info, device_id=%u, "
                "retCode=%#x", dev->Id_(), error);
        }
    } else {
        error = dev->Driver_()->MemCopySync(memcpyAddrInfo, dstMax, &sdmaSqe, copySize, RT_MEMCPY_HOST_TO_DEVICE);
        if (error != RT_ERROR_NONE) {
            ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Failed to memory copy stream info, device_id=%u, "
                "retCode=%#x", dev->Id_(), error);
        }
    }

    if (isMemcpyDesc) {
        error = MemcpyAsyncTaskInitV1(cpyAsyncTask, memcpyAddrInfo, 0ULL);
    } else {
        error = MemcpyAsyncTaskInitV1(cpyAsyncTask, memcpyAddrInfo, count);
    }
    if (error != RT_ERROR_NONE) {
        goto ERROR_RECYCLE;
    }

    if (guardMem != nullptr) {
        cpyAsyncTask->u.memcpyAsyncTaskInfo.guardMemVec->emplace_back(guardMem);
    }

    error = dev->SubmitTask(cpyAsyncTask);
    if (error != RT_ERROR_NONE) {
        goto ERROR_RECYCLE;
    }

    GET_THREAD_TASKID_AND_STREAMID(cpyAsyncTask, stm->AllocTaskStreamId());
    return RT_ERROR_NONE;

ERROR_RECYCLE:
    (void)dev->GetTaskFactory()->Recycle(cpyAsyncTask);
    return error;
}

rtError_t Memcpy2DAsync(void * const dst, const uint64_t dstPitch, const void * const src,
    const uint64_t srcPitch, const uint64_t width, const uint64_t height, const rtMemcpyKind_t kind,
    uint64_t * const realSize, Stream * const stm, const uint64_t fixedSize)
{
    UNUSED(fixedSize);
    TaskInfo submitTask = {};
    rtError_t errorReason;

    NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL);

    TaskInfo *taskAsync2d = stm->AllocTask(&submitTask, TS_TASK_TYPE_MEMCPY, errorReason);
    NULL_PTR_RETURN_MSG(taskAsync2d, errorReason);

    rtError_t error = MemcpyAsyncTaskInitV2(taskAsync2d, dst, dstPitch, src, srcPitch, width, height, kind, fixedSize);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "invoke taskAsync2d Init error code:%#x", error);
        goto ERROR_RECYCLE;
    }
    *realSize = taskAsync2d->u.memcpyAsyncTaskInfo.size;

    error = stm->Device_()->SubmitTask(taskAsync2d);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "invoke device SubmitTask error code:%#x", error);
        goto ERROR_RECYCLE;
    }

    GET_THREAD_TASKID_AND_STREAMID(taskAsync2d, stm->AllocTaskStreamId());
    return RT_ERROR_NONE;

ERROR_RECYCLE:
    (void)stm->Device_()->GetTaskFactory()->Recycle(taskAsync2d);
    return error;
}

} // namespace runtime
} // namespace cce
