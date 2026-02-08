/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_ARG_MANAGE_DAVID_HPP__
#define __CCE_RUNTIME_ARG_MANAGE_DAVID_HPP__
#include <mutex>
#include "task_info.hpp"
#include "arg_loader.hpp"
#include "arg_loader_ub.hpp"

namespace cce {
namespace runtime {

class Stream;
class Device;

constexpr uint8_t DAVID_ARG_STREAM_NUM_MAX = 8U;
constexpr uint32_t DAVID_ARG_POOL_SQ_SIZE = 1024U;
constexpr uint32_t UB_ARG_MAX_COPY_SIZE = 256U * 1024U * 1024U;

#ifdef __x86_64__
constexpr uint32_t STM_ARG_POOL_COPY_SIZE = 1024U;
#else
constexpr uint32_t STM_ARG_POOL_COPY_SIZE = 4096U;
#endif

class DavidArgManage {
public:
    explicit DavidArgManage(Stream * const stm) : stream_(stm) {}

    virtual ~DavidArgManage()
    {
        stream_ = nullptr;
    }

    virtual rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) = 0;
    virtual void FreeArgMem() = 0;
    virtual bool CreateArgRes();
    virtual void ReleaseArgRes();

    template<typename T>
    rtError_t LoadArgs(const T *argsInfo, const bool useArgPool, DavidArgLoaderResult * const result)
    {
        rtError_t error = RT_ERROR_NONE;
        const uint32_t devId = stream_->Device_()->Id_();
        const int32_t stmId = stream_->Id_();
        result->kerArgs = argsInfo->args;
        COND_RETURN_WITH_NOLOG((argsInfo->isNoNeedH2DCopy != 0U), RT_ERROR_NONE);

        error = AllocCopyPtr(argsInfo->argsSize, useArgPool, result);
        if (error != RT_ERROR_NONE) {
            FreeFail(result);
            RT_LOG(RT_LOG_ERROR, "Alloc args copy ptr failed, device_id=%u, stream_id=%d.", devId, stmId);
            return error;
        }
        RT_LOG(RT_LOG_DEBUG, "Alloc args copy ptr success, device_id=%u, stream_id=%d.", devId, stmId);

        error = LoadInputOutputArgs(result, argsInfo);

        const uint32_t totalLen = argsInfo->argsSize / static_cast<uint32_t>(sizeof(void *));
        const uint32_t argsTimes = (totalLen % 20 > 0) ? ((totalLen / 20) + 1U) :
                (totalLen / 20);
        for (uint32_t j = 1UL; j <= argsTimes; j++) {
            std::stringstream ss;
            uint32_t i = 0U;
            const uint32_t curLen = totalLen > (j * 20) ? (j * 20) : totalLen;
            for (i = (j - 1U) * 20; i < curLen - 1; ++i) {
                ss << RtValueToPtr<uint64_t *>(*(RtPtrToPtr<uint64_t *>(argsInfo->args) + i)) << ", ";
            }
            ss << RtValueToPtr<uint64_t *>(*(RtPtrToPtr<uint64_t *>(argsInfo->args) + i));
            RT_LOG(RT_LOG_ERROR, "xxxxxxxx1 LoadArgs args(%u to %u) before execute:%s.",
                (j - 1U) * 20, curLen - 1U, ss.str().c_str());
        }

        void *hostMem = nullptr;
        error = stream_->Device_()->Driver_()->HostMemAlloc(&hostMem, static_cast<uint64_t>(argsInfo->argsSize) + 1U,
            stream_->Device_()->Id_());
        ERROR_RETURN(error, "Malloc host memory for args failed, retCode=%#x",
                    static_cast<uint32_t>(error));
        error = stream_->Device_()->Driver_()->MemCopySync(hostMem, static_cast<uint64_t>(argsInfo->argsSize + 1U),
            result->kerArgs, static_cast<uint64_t>(argsInfo->argsSize), RT_MEMCPY_DEVICE_TO_HOST);
        COND_PROC_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, (void)stream_->Device_()->Driver_()->HostMemFree(hostMem);,
            "Memcpy failed, size=%u, type=%d(RT_MEMCPY_DEVICE_TO_HOST), retCode=%#x",
            argsInfo->argsSize, static_cast<int32_t>(RT_MEMCPY_DEVICE_TO_HOST), static_cast<uint32_t>(error));
        // args info
        const uint32_t totalLen1 = argsInfo->argsSize / static_cast<uint32_t>(sizeof(void *));
        const uint32_t argsTimes1 = (totalLen1 % 20 > 0) ? ((totalLen1 / 20) + 1U) :
                (totalLen1 / 20);
        for (uint32_t j = 1UL; j <= argsTimes1; j++) {
            std::stringstream ss1;
            uint32_t i = 0U;
            const uint32_t curLen = totalLen1 > (j * 20) ? (j * 20) : totalLen1;
            for (i = (j - 1U) * 20; i < curLen - 1; ++i) {
                ss1 << RtValueToPtr<uint64_t *>(*(RtPtrToPtr<uint64_t *>(hostMem) + i)) << ", ";
            }
            ss1 << RtValueToPtr<uint64_t *>(*(RtPtrToPtr<uint64_t *>(hostMem) + i));
            RT_LOG(RT_LOG_ERROR, "xxxxxx2 [AIC_INFO] args(%u to %u) after execute:%s.",
                (j - 1U) * 20, curLen - 1U, ss1.str().c_str());
        }
        RT_LOG(RT_LOG_ERROR, "xxxxxx3 print %u Times totalLen1=(%u*8), argsSize=%u, argsAddr=%p",
            argsTimes1, totalLen1, argsInfo->argsSize, result->kerArgs);
        (void)stream_->Device_()->Driver_()->HostMemFree(hostMem);

        if (error != RT_ERROR_NONE) {
            FreeFail(result);
            RT_LOG(RT_LOG_ERROR, "Load args failed, device_id=%u, stream_id=%d.", devId, stmId);
            return error;
        }
        RT_LOG(RT_LOG_INFO, "Load args success, device_id=%u, stream_id=%d.", devId, stmId);
        return RT_ERROR_NONE;
    }

    virtual bool AllocStmPool(const uint32_t size, DavidArgLoaderResult * const result) = 0;
    bool AllocStmArgPos(const uint32_t argsSize, uint32_t &startPos, uint32_t &endPos);
    bool RecycleStmArgPos(const uint32_t taskId, const uint32_t stmArgPos);
    virtual void RecycleDevLoader(void * const handle) = 0;
    virtual rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool,
                                   DavidArgLoaderResult * const result) = 0;

    uint32_t GetStmArgPos();

    void UpdateAddrField(const void * const kerArgs, void * const argsHostAddr, const uint16_t hostInputInfoNum,
                         const rtHostInputInfo * const hostInputInfoPtr);
    virtual rtError_t H2DArgCopy(const DavidArgLoaderResult * const result, void * const args, const uint32_t size) = 0;

    uint32_t argPoolSize_{0U};
    void *devArgResBaseAddr_{nullptr};
    void *hostArgResBaseAddr_{nullptr};

protected:
    Stream *stream_;

private:
    void FreeFail(DavidArgLoaderResult * const result);

    rtError_t LoadInputOutputArgs(const DavidArgLoaderResult * const result, const rtArgsEx_t * const argsInfo);
    rtError_t LoadInputOutputArgs(const DavidArgLoaderResult * const result, const rtAicpuArgsEx_t * const argsInfo);
    rtError_t LoadInputOutputArgs(const DavidArgLoaderResult * const result, const rtFusionArgsEx_t * const argsInfo);

    Atomic<uint32_t> stmArgHead_{0U}; // recycle
    Atomic<uint32_t> stmArgTail_{0U}; // alloc
    std::mutex stmArgHeadMutex_;
    std::mutex stmArgTailMutex_;
};

class UbArgManage : public DavidArgManage {
public: 
    using DavidArgManage::DavidArgManage;
    ~UbArgManage() override = default;
    rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) override;
    void FreeArgMem() override;
    bool AllocStmPool(const uint32_t size, DavidArgLoaderResult * const result) override;
    rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool, DavidArgLoaderResult * const result) override;
    rtError_t H2DArgCopy(const DavidArgLoaderResult * const result, void * const args, const uint32_t size) override;
    void RecycleDevLoader(void * const handle) override;
private:
    struct memTsegInfo memTsegInfo_;
    rtError_t ParseArgsCpyWqe(const DavidArgLoaderResult * const result, const uint32_t size) const;
};

class PcieArgManage : public DavidArgManage {
public:
    using DavidArgManage::DavidArgManage;
    ~PcieArgManage() override = default;
    rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) override;
    void FreeArgMem() override;
    bool AllocStmPool(const uint32_t size, DavidArgLoaderResult * const result) override;
    rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool, DavidArgLoaderResult * const result) override;
    rtError_t H2DArgCopy(const DavidArgLoaderResult * const result, void * const args, const uint32_t size) override;
    void RecycleDevLoader(void * const handle) override;
private:
};

}  // namespace runtime
}  // namespace cce

#endif // __CCE_RUNTIME_ARG_MANAGE_DAVID_HPP__
