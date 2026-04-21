/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_QUOTA_CTX_MANAGER_HPP
#define CCE_RUNTIME_QUOTA_CTX_MANAGER_HPP

#include <list>
#include <mutex>
#include "base.hpp"

namespace cce {
namespace runtime {

class Context;
class Stream;
class Device;

constexpr uint32_t DEFAULT_SQ_ID = 9999U;

typedef enum {
    MY_LOG_DEBUG,
    MY_LOG_INFO,
    MY_LOG_WARNING,
    MY_LOG_ERROR
} MyLogLevel;

typedef enum {
    FUNC_SET_POOL_RES,
    FUNC_SET_SQ_POOL_ID,
    FUNC_BUTT,
} func_type;

struct QuotaCtx {
    uint32_t quotaCtxId;
    uint32_t poolId;
    uint32_t deviceId;
    uint64_t aicBitmap;
    uint32_t coreNr;
    Context *context;
    std::list<Stream *> streams;
    
    QuotaCtx(uint32_t quotaCtxId, uint32_t poolId, uint32_t deviceId, uint64_t aicBitmap, uint32_t coreNr, Context *context)
        : quotaCtxId(quotaCtxId), poolId(poolId), deviceId(deviceId), aicBitmap(aicBitmap), coreNr(coreNr), context(context) {}
};

class QuotaCtxManager : public NoCopy {
public:
    static QuotaCtxManager& GetInstance() {
        std::call_once(initFlag_, []() {
            quotaCtxMgr_ = new QuotaCtxManager();
        });
        return *quotaCtxMgr_;
    }

    static void DestroyQuotaCtxManager() {
        if (quotaCtxMgr_ != nullptr) {
            delete quotaCtxMgr_;
            quotaCtxMgr_ = nullptr;
        }
    }
    rtError_t Init(Context* context);
    rtError_t QuotaCtxCreate(QuotaCtx **ctx, const rtDevResource_t *resource, uint32_t nrRes);
    rtError_t SetCurQuotaCtx(QuotaCtx *quotaCtx);
    rtError_t QuotaCtxChange(QuotaCtx *ctx, const rtDevResource_t *resource, uint32_t nrRes);
    rtError_t QuotaCtxDestroy(QuotaCtx *ctx);
    rtError_t QuotaCtxFinalClean(QuotaCtx *ctx);
    rtError_t FindAvailablePoolId(uint32_t &poolId);
    rtError_t StreamGetQuotaCtx(Stream *stm, QuotaCtx **ctx);
    rtError_t PrepareQuotaMemory();
    rtError_t ReleaseQuotaMemory();
    rtError_t AicoreKernelDrive(void *input);
    rtError_t WaitingAllStream(std::list<Stream *> &streams);

    QuotaCtx *CurQuotaCtx_() const
    {
        return curQuotaCtx_;
    }

    Stream *CurQuotaStream_() const
    {
        return quotaStream_;
    }

    rtError_t ExecuteAicoreKernelDrive(MyLogLevel log_level, uint32_t func_type, uint32_t pool_id,  uint32_t bitmap,
        uint32_t sq_id, uint32_t device_id, Stream *stream);

    std::list<QuotaCtx *> quotaCtxs_;
    //析构函数
    ~QuotaCtxManager() = default;

private:
    //构造函数
    QuotaCtxManager() = default;

    bool UpdatePoolFlag(uint32_t poolId, bool flag);
    uint64_t CountBits(uint64_t bitmap);

    Context* context_ = nullptr;
    Device* device_ = nullptr;

    void *g_str_buffer = nullptr;
    void *g_str_buffer_host = nullptr;

    Stream *quotaStream_ = nullptr;
    std::mutex quotaCtxsLock_;
    QuotaCtx* curQuotaCtx_ = nullptr;
    static QuotaCtxManager *quotaCtxMgr_;
    static std::once_flag initFlag_;
};

} // namespace runtime
} // namespace cce

#endif // CCE_RUNTIME_QUOTA_CTX_MANAGER_HPP