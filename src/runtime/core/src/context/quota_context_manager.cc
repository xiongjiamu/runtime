/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "quota_context_manager.hpp"
#include "osal.hpp"
#include "config.h"
#include "error_message_manage.hpp"
#include "context.hpp"
#include "runtime_keeper.h"

namespace cce {
namespace runtime {

std::once_flag QuotaCtxManager::initFlag_;
QuotaCtxManager* QuotaCtxManager::quotaCtxMgr_ = nullptr;

// #define LOG_SIZE_PER_CPU (1024 * 1024) // 1 MB
#define LOG_SIZE_PER_CPU (4 * 256) // 1 KB (示例值，根据实际调整)
#define CPU_NR 1
#define TOTAL_LOG_SIZE (LOG_SIZE_PER_CPU * CPU_NR)

typedef struct {
    char kernelName[32];
    char soName[32];
    uint32_t func_type;
    uint32_t pool_id;
    uint32_t bitmap;
    uint32_t sq_id;
    uint32_t device_id;
    MyLogLevel log_level;
    void *str_buffer;
    char socVersion[32];
} aicpu_param;

struct run_op_input {
    uint32_t func_type;
    uint32_t pool_id;
    uint32_t bitmap;
    uint32_t sq_id;
    uint32_t device_id;
    MyLogLevel log_level;
    Stream *stream;
};

rtError_t mega_launch_aicpu(aicpu_param *args, uint32_t aicpuBlockDim, Stream *aicpuStream) {
 	rtError_t error = RT_ERROR_NONE;

 	(void)aicpuBlockDim;  // 显式标记为未使用
 	(void)aicpuStream;    // 显式标记为未使用
 	rtAicpuArgsEx_t rtArgs;
 	const errno_t ret = memset_s(&rtArgs, sizeof(rtArgs), 0, sizeof(rtArgs));
 	COND_RETURN_ERROR_MSG_INNER(ret != EOK, RT_ERROR_SEC_HANDLE, "memset_s failed, retCode=%d.", RT_ERROR_SEC_HANDLE);

 	rtArgs.args = args;
    rtArgs.argsSize = sizeof(aicpu_param);
    rtArgs.kernelNameAddrOffset = offsetof(aicpu_param, kernelName);
    rtArgs.soNameAddrOffset = offsetof(aicpu_param, soName);
	error = rtAicpuKernelLaunchExWithArgs(rtKernelType_t::KERNEL_TYPE_AICPU_KFC, "PK_AICPU", aicpuBlockDim, &rtArgs,
 	         NULL, (rtStream_t)aicpuStream, 0);
 	return error;
}

rtError_t QuotaCtxManager::Init(Context* context)
{
    if (context == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Init failed: context is null");
        return RT_ERROR_INVALID_VALUE;
    }

    context_ = context;
    device_ = context_->Device_();

    if (device_ == nullptr) {
        RT_LOG(RT_LOG_ERROR, "Init failed: device is null");
        return RT_ERROR_INVALID_VALUE;
    }

    RT_LOG(RT_LOG_INFO, "QuotaCtxManager init success, deviceId=%u", device_->Id_());
    return RT_ERROR_NONE;
}

rtError_t QuotaCtxManager::QuotaCtxCreate(QuotaCtx **ctx, const rtDevResource_t *resource, uint32_t nrRes)
{
    static_cast<void>(nrRes); // TODO: bindwidth will be uesed in the future
    rtError_t error = RT_ERROR_NONE;

    // check resource
    if (CountBits(resource[0].aicoreRes.bitmap) != resource[0].aicoreRes.coreNr) {
        error = RT_ERROR_INVALID_VALUE;
        RT_LOG(RT_LOG_ERROR, "The bitmap and nrRes do not match");
        return error;
    }
    if (resource[0].aicoreRes.coreNr == 0) {
        error = RT_ERROR_INVALID_VALUE;
        RT_LOG(RT_LOG_ERROR, "Resource number can not be zero");
        return error;
    }

    // find available pool id
    uint32_t poolId = 0;
    error = FindAvailablePoolId(poolId);
    COND_RETURN_ERROR((poolId == 0), error, "No available poolId, retCode=%#x", error);

    // init quota context
    uint64_t bitmap = resource[0].aicoreRes.bitmap;
    uint32_t coreNr = resource[0].aicoreRes.coreNr;
    uint32_t quotaCtxId = poolId;
    uint32_t deviceId = device_->Id_();
    QuotaCtx* newQuotaCtx = new QuotaCtx(quotaCtxId, poolId, deviceId, bitmap, coreNr, context_);
    quotaCtxs_.push_back(newQuotaCtx);
    RT_LOG(RT_LOG_DEBUG, "[Quota] new quotaCtxs nums=%u.", quotaCtxs_.size());
    // create qouta stream
    if (quotaStream_ == nullptr) {
        error = context_->StreamCreate(0U, RT_STREAM_DEFAULT, &quotaStream_);
        ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Create quotaStream failed, quotaCtxId=%d, retCode=%#x",
            newQuotaCtx->quotaCtxId, error);
    }

    // dispatch aicpu operator
    error = ExecuteAicoreKernelDrive(MY_LOG_DEBUG, FUNC_SET_POOL_RES, poolId, bitmap, DEFAULT_SQ_ID, device_->Id_(),
        quotaStream_);
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE, "Drive aicpu to create quotaCtx failed, quotaCtxId=%d, retCode=%#x",
        newQuotaCtx->quotaCtxId, error);

    // set current quota context
    SetCurQuotaCtx(newQuotaCtx);

    *ctx = newQuotaCtx;

    RT_LOG(RT_LOG_DEBUG, "create quotaCtx success, quotaCtxId=%d.", newQuotaCtx->quotaCtxId);
    return error;
ERROR_RECYCLE:
    (void)QuotaCtxDestroy(newQuotaCtx);
    return error;
}

rtError_t QuotaCtxManager::SetCurQuotaCtx(QuotaCtx *quotaCtx) {
    std::lock_guard<std::mutex> lock(quotaCtxsLock_);
    curQuotaCtx_ = quotaCtx;
    return RT_ERROR_NONE;
}

rtError_t QuotaCtxManager::QuotaCtxChange(QuotaCtx *ctx, const rtDevResource_t *resource, uint32_t nrRes) {
    static_cast<void>(nrRes); // TODO: bindwidth will be used in the future
    rtError_t error = RT_ERROR_NONE;
    if (ctx == nullptr) {
        RT_LOG(RT_LOG_ERROR, "QuotaCtx pointer is null!");
        return RT_ERROR_INVALID_VALUE;
    }

    ctx->aicBitmap = resource[0].aicoreRes.bitmap;
    ctx->coreNr = resource[0].aicoreRes.coreNr;

    error = WaitingAllStream(ctx->streams);
    if (error != RT_ERROR_NONE) {
        return error;
    }

    error = ExecuteAicoreKernelDrive(MY_LOG_DEBUG, FUNC_SET_POOL_RES, ctx->poolId, 
                                    static_cast<uint32_t>(ctx->aicBitmap), 1, device_->Id_(), quotaStream_);
    ERROR_RETURN_MSG_INNER(error, "Drive aicpu to change quotaCtx failed, retCode=%#x", error);

    RT_LOG(RT_LOG_INFO, "Change quotaCtx success, poolId=%d, aicBitmap=%llx", ctx->poolId, ctx->aicBitmap);
    return error;
}

rtError_t QuotaCtxManager::QuotaCtxDestroy(QuotaCtx *ctx)
{
    RT_LOG(RT_LOG_DEBUG, "[Quota]Destroy quota start.");
    rtError_t error = RT_ERROR_NONE;
    if (ctx == nullptr)
    {
        RT_LOG(RT_LOG_WARNING, "QuotaCtx is nullptr");
        return error;
    }

    RT_LOG(RT_LOG_DEBUG, "[Quota]QuotaCtxDestroy AAA start.");
    // std::unique_lock<std::mutex> taskLock(context_->streamLock_);
    for (Stream * const tdStream : ctx->streams) {
        RT_LOG(RT_LOG_INFO, "Tear down stream abandon, stream_id=%d.", tdStream->Id_());
        context_->RemoveStreamList(tdStream);
        error = context_->TearDownStream(tdStream);
        ERROR_RETURN_MSG_INNER(error, "Failed to teardown stream, retCode=%#x", error);
    }
    ctx->streams.clear();
    // taskLock.unlock();

    int32_t poolId = ctx->poolId;
    if (UpdatePoolFlag(poolId, false) == false) {
        RT_LOG(RT_LOG_ERROR, "poolId out of bounds");
    }

    std::lock_guard<std::mutex> lock(quotaCtxsLock_);
    if (curQuotaCtx_ == ctx) {
        curQuotaCtx_ = nullptr;
        RT_LOG(RT_LOG_DEBUG, "current quota context is nullptr");
    }

    ctx->context = nullptr;
    quotaCtxs_.remove(ctx);
    delete ctx;
    ctx = nullptr;

    RT_LOG(RT_LOG_DEBUG, "[Quota]Destroy quota  ExecuteAicoreKernelDrive start.");
    uint32_t bitmap = 0;
    error = ExecuteAicoreKernelDrive(MY_LOG_DEBUG, FUNC_SET_POOL_RES, poolId, bitmap, DEFAULT_SQ_ID, device_->Id_(),
        quotaStream_);
    ERROR_RETURN_MSG_INNER(error, "Failed destroy quotaCtx, retCode=%#x, quotaCtxId=%d, curr quotaCtx num=%u",
        error, poolId, quotaCtxs_.size());

    RT_LOG(RT_LOG_INFO, "destroy QuotaCtx success, quotaCtxId=%d, curr quotaCtx num=%u", poolId, quotaCtxs_.size());
    return error;
}

rtError_t QuotaCtxManager::QuotaCtxFinalClean(QuotaCtx *ctx)
{
    RT_LOG(RT_LOG_DEBUG, "[Quota]QuotaCtxFinalClean Destroy quota start.");
    rtError_t error = RT_ERROR_NONE;
    if (ctx == nullptr) {
        RT_LOG(RT_LOG_WARNING, "QuotaCtxFinalClean QuotaCtx is nullptr");
        return error;
    }

    RT_LOG(RT_LOG_DEBUG, "[Quota]QuotaCtxFinalClean ExecuteAicoreKernelDrive start.");
    uint32_t bitmap = 0;
    int32_t curPoolId = ctx->poolId;
    error = ExecuteAicoreKernelDrive(MY_LOG_DEBUG, FUNC_SET_POOL_RES, curPoolId, bitmap, DEFAULT_SQ_ID, device_->Id_(),
        quotaStream_);
    ERROR_RETURN_MSG_INNER(error, "Failed destroy quotaCtx, retCode=%#x, quotaCtxId=%d, curr quotaCtx num=%u",
        error, curPoolId, quotaCtxs_.size());

    RT_LOG(RT_LOG_INFO, "[Quota]QuotaCtxFinalClean destroy QuotaCtx success, quotaCtxId=%d, curr quotaCtx num=%u",
        curPoolId, quotaCtxs_.size());
    return error;
}


rtError_t QuotaCtxManager::FindAvailablePoolId(uint32_t &poolId)
{
    const std::unique_lock<std::mutex> taskLock(device_->poolFlagMutex_);
    for (uint32_t i = 1; i < RES_POOL_SIZE; ++i) {
        if (device_->GetPoolFlag()[i] == false) {
            device_->GetPoolFlag()[i] = true;
            poolId = i;
            return RT_ERROR_NONE;
        }
    }
    return RT_ERROR_POOL_RESOURCE;
}

// get quotaCtx bound to stream
rtError_t QuotaCtxManager::StreamGetQuotaCtx(Stream *stm, QuotaCtx **ctx)
{
    QuotaCtx* stmQuotaCtx = stm->QuotaCtx_();

    if (stmQuotaCtx == nullptr) {
        RT_LOG(RT_LOG_INFO, "the stream is not bound to a quotaCtx");
    } else {
        RT_LOG(RT_LOG_INFO, "success to get quotaCtx, quotaCtxId=%d", stmQuotaCtx->quotaCtxId);
    }
    *ctx = stmQuotaCtx;
    return RT_ERROR_NONE;
}

rtError_t QuotaCtxManager::PrepareQuotaMemory()
{
    rtError_t error = RT_ERROR_NONE;
    if (g_str_buffer != nullptr) {
        return error;
    }

    uint8_t *host_buffer = nullptr;
    uint8_t *device_buffer = nullptr;
    size_t byte_size = TOTAL_LOG_SIZE;

    error = device_->Driver_()->HostMemAlloc((void **)(&host_buffer), byte_size, device_->Id_());
    ERROR_RETURN(error, "Malloc host memory for quotaCtx aicpu failed, retCode=%#x.", error);

    error = device_->Driver_()->DevMemAlloc((void **)(&device_buffer), byte_size, RT_MEMORY_TS, device_->Id_(),
        MODULEID_RUNTIME, true, false, false);
    ERROR_RETURN(error, "Malloc device memory for quotaCtx aicpu failed, retCode=%#x.", error);

    const errno_t ret = memset_s(host_buffer, byte_size, 0, byte_size);
    COND_PROC_RETURN_ERROR(ret != EOK, RT_ERROR_SEC_HANDLE, host_buffer = nullptr,
        "memset_s failed, retCode=%d", ret);

    error = device_->Driver_()->MemCopySync(device_buffer, byte_size, host_buffer, byte_size,
        RT_MEMCPY_HOST_TO_DEVICE);
    ERROR_RETURN(error, "copy host buffer to device buffer failed, retCode=%#x.", error);

    g_str_buffer = device_buffer;
    g_str_buffer_host = host_buffer;
    RT_LOG(RT_LOG_INFO, "g_str_buffer=%p, error=%d", g_str_buffer, error);

    return error;
}

rtError_t QuotaCtxManager::ReleaseQuotaMemory()
{
    rtError_t freeError = RT_ERROR_NONE;
    RT_LOG(RT_LOG_DEBUG, "[Quota]ReleaseQuotaMemory start");
    if (g_str_buffer) {
        freeError = device_->Driver_()->DevMemFree(g_str_buffer, device_->Id_());
        COND_LOG(freeError != RT_ERROR_NONE, "free quota device buffer failed, retCode=%#x.", freeError); 
        g_str_buffer = nullptr;
    }

    if (g_str_buffer_host) {
        freeError = device_->Driver_()->HostMemFree(g_str_buffer_host);
        COND_LOG(freeError != RT_ERROR_NONE, "free quota host buffer failed, retCode=%#x.", freeError); 
        g_str_buffer_host = nullptr;
    }
    RT_LOG(RT_LOG_DEBUG, "[Quota]ReleaseQuotaMemory success");
    return freeError;
}

rtError_t QuotaCtxManager::AicoreKernelDrive(void *raw_input)
{
    const std::unique_lock<std::mutex> taskLock(device_->poolFlagMutex_);
    run_op_input *input = (run_op_input *)raw_input;
    rtError_t error = RT_ERROR_NONE;
    Stream *stream = input->stream;
    aicpu_param aicpu_arg = {};

    error = PrepareQuotaMemory();
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "prepare quotaCtx buffer failed, retCode=%#x", error);

    strcpy(aicpu_arg.kernelName, "aicpu_func");
    strcpy(aicpu_arg.soName, "libaicpu_func.so");
    aicpu_arg.str_buffer = g_str_buffer;
    aicpu_arg.log_level = input->log_level;
    aicpu_arg.func_type = input->func_type;
    aicpu_arg.pool_id = input->pool_id;
    aicpu_arg.bitmap = input->bitmap;
    aicpu_arg.sq_id = input->sq_id;
    aicpu_arg.device_id = input->device_id;
    (void) rtGetSocVersion(aicpu_arg.socVersion, sizeof(aicpu_arg.socVersion));

    error = mega_launch_aicpu(&aicpu_arg, 1, stream);
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "launch quotaCtx aicpu kernel failed, retCode=%#x", error);

    error = stream->Synchronize();
    ERROR_GOTO_MSG_INNER(error, ERROR_FREE, "quotaCtx stream synchonize failed, retCode=%#x", error);

ERROR_FREE:
    ReleaseQuotaMemory();
    return error;
}

rtError_t QuotaCtxManager::WaitingAllStream(std::list<Stream *> &streams)
{
    rtError_t error = RT_ERROR_NONE;
    for (Stream *stm : streams) {
        error = stm->Synchronize();
        ERROR_RETURN_MSG_INNER(error, "Failed to synchronize streams in quotaCtx, retCode=%#x", error);
    }
    return error;
}

rtError_t QuotaCtxManager::ExecuteAicoreKernelDrive(MyLogLevel log_level, uint32_t func_type, uint32_t pool_id, 
                                                   uint32_t bitmap, uint32_t sq_id, uint32_t device_id, Stream *stream)
{
    RT_LOG(RT_LOG_INFO, "execute aicore kernel drive, func_type=%d", func_type);
    rtError_t error = RT_ERROR_NONE;
    run_op_input input = {};
    input.log_level = log_level;
    input.func_type = func_type;
    input.pool_id = pool_id;
    input.bitmap = bitmap;
    input.sq_id = sq_id;
    input.device_id = device_id;
    input.stream = stream;
    error = AicoreKernelDrive(&input);
    ERROR_RETURN_MSG_INNER(error, "drive aicore kernel failed, retCode=%#x.", error);
    return error;
}

uint64_t QuotaCtxManager::CountBits(uint64_t bitmap)
{
    uint64_t count = 0;
    while (bitmap) {
        bitmap &= (bitmap - 1);
        count++;
    }
    return count;
}

bool QuotaCtxManager::UpdatePoolFlag(uint32_t poolId, bool flag)
{
    const std::unique_lock<std::mutex> taskLock(device_->poolFlagMutex_);
    if (poolId >= RES_POOL_SIZE || poolId <= 0) {
        return false;
    }
    device_->GetPoolFlag()[poolId] = flag;
    return true;
}


} // namespace runtime
} // namespace cce