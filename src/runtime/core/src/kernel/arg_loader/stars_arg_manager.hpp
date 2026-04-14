/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_STARS_ARG_MANAGER_HPP__
#define __CCE_RUNTIME_STARS_ARG_MANAGER_HPP__
#include <mutex>
#include "task_info.hpp"
#include "arg_loader.hpp"
#include "arg_loader_ub.hpp"

namespace cce {
namespace runtime {

class Stream;
class Device;

constexpr uint8_t STARS_ARG_STREAM_NUM_MAX = 8U;
constexpr uint32_t STARS_ARG_POOL_SQ_SIZE = 1024U;
constexpr uint32_t UB_ARG_MAX_COPY_SIZE = 256U * 1024U * 1024U;

#ifdef __x86_64__
constexpr uint32_t STM_ARG_POOL_COPY_SIZE = 1024U;
#else
constexpr uint32_t STM_ARG_POOL_COPY_SIZE = 4096U;
#endif

// copy 判定策略
enum class CopyPolicy : uint8_t {
    CP_DEFAULT = 0, // isNoNeedH2DCopy==0 才拷贝
    CP_CPU_KRN,     // NonSupportModelCompile || isNoNeedH2DCopy==0
    CP_FORCE_COPY   // 始终拷贝（PureLoad）
};

// UmaArgLoader接口语义映射策略
enum class LoadPolicy : uint8_t {
    LP_DEFAULT = 0, // {CP_DEFAULT, AP_DEFAULT}
    LP_NO_MIX,      // Load
    LP_MIX,         // LoadForMix
    LP_CPU_KRN,     // LoadCpuKernelArgs
    LP_CPU_KRN_EX,  // LoadCpuKernelArgsEx
    LP_FFTS         // PureLoad
};

// 参数加载配置
struct ArgsLoadConfig {
    CopyPolicy copyPolicy = CopyPolicy::CP_DEFAULT;
    AllocPolicy allocPolicy = AllocPolicy::AP_DEFAULT;

    static constexpr ArgsLoadConfig FromPolicy(const LoadPolicy policy)
    {
        switch (policy) {
            case LoadPolicy::LP_DEFAULT: {
                return {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_DEFAULT};
            }
            case LoadPolicy::LP_NO_MIX: {
                return {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_NO_MIX_KRN};
            };
            case LoadPolicy::LP_MIX: {
                return {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_MIX_KRN};
            };
            case LoadPolicy::LP_CPU_KRN: {
                return {CopyPolicy::CP_CPU_KRN, AllocPolicy::AP_CPU_KRN};
            }
            case LoadPolicy::LP_CPU_KRN_EX: {
                return {CopyPolicy::CP_CPU_KRN, AllocPolicy::AP_CPU_KRN_EX};
            }
            case LoadPolicy::LP_FFTS: {
                return {CopyPolicy::CP_FORCE_COPY, AllocPolicy::AP_FFTS};
            }
            default: {
                return {CopyPolicy::CP_DEFAULT, AllocPolicy::AP_DEFAULT};
            }
        }
    }
};

class StarsArgManager {
public:
    explicit StarsArgManager(Stream* const stm) : stream_(stm) {}

    virtual ~StarsArgManager()
    {
        stream_ = nullptr;
    }

    virtual rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) = 0;
    virtual void FreeArgMem() = 0;
    virtual bool CreateArgRes();
    virtual void ReleaseArgRes();

    // Non-inline helpers to avoid circular dependency with stream.hpp
    uint32_t GetDevId() const;
    int32_t GetStmId() const;

    // copy 判定：按 policy 分派
    bool ShouldSkipCopy(uint8_t isNoNeedH2DCopy, CopyPolicy policy) const;

    template <typename T>
    rtError_t LoadArgs(const T* argsInfo, const bool useArgPool, StarsArgLoaderResult* const result,
        const ArgsLoadConfig& config = {})
    {
        rtError_t error = RT_ERROR_NONE;
        result->kerArgs = argsInfo->args;

        const bool needCopy = !ShouldSkipCopy(argsInfo->isNoNeedH2DCopy, config.copyPolicy);

        // ── no-copy 路径 ──
        if (!needCopy) {
            if (config.allocPolicy == AllocPolicy::AP_DEFAULT) {
                // Starsv2默认路径：不分配 handle
                return RT_ERROR_NONE;
            }
            // stars 非 DEFAULT 路径：no-copy 仍需按策略分配
            error = AllocCopyPtr(argsInfo->argsSize, useArgPool, config.allocPolicy, false, result);
            if (error != RT_ERROR_NONE) {
                FreeFail(result);
                return error;
            }
            // no-copy 时 kerArgs 保持 host 指针
            result->kerArgs = argsInfo->args;
            return RT_ERROR_NONE;
        }

        // ── need-copy 路径 ──
        const uint32_t devId = GetDevId();
        const int32_t stmId = GetStmId();

        error = AllocCopyPtr(argsInfo->argsSize, useArgPool, config.allocPolicy, true, result);
        if (error != RT_ERROR_NONE) {
            FreeFail(result);
            RT_LOG(RT_LOG_ERROR, "Alloc args copy ptr failed, device_id=%u, stream_id=%d.", devId, stmId);
            return error;
        }
        RT_LOG(RT_LOG_DEBUG, "Alloc args copy ptr success, device_id=%u, stream_id=%d.", devId, stmId);

        error = LoadInputOutputArgs(result, argsInfo);
        if (error != RT_ERROR_NONE) {
            FreeFail(result);
            RT_LOG(RT_LOG_ERROR, "Load args failed, device_id=%u, stream_id=%d.", devId, stmId);
            return error;
        }
        RT_LOG(RT_LOG_INFO, "Load args success, device_id=%u, stream_id=%d.", devId, stmId);
        return RT_ERROR_NONE;
    }

    virtual bool AllocStmPool(const uint32_t size, StarsArgLoaderResult* const result) = 0;
    bool AllocStmArgPos(const uint32_t argsSize, uint32_t &startPos, uint32_t &endPos);
    bool RecycleStmArgPos(const uint32_t taskId, const uint32_t stmArgPos);
    virtual void RecycleDevLoader(void * const handle) = 0;
    virtual rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool, AllocPolicy allocPolicy, bool needCopy,
        StarsArgLoaderResult* const result) = 0;

    uint32_t GetStmArgPos();

    void UpdateAddrField(const void * const kerArgs, void * const argsHostAddr, const uint16_t hostInputInfoNum,
                         const rtHostInputInfo * const hostInputInfoPtr);
    virtual rtError_t H2DArgCopy(const StarsArgLoaderResult* const result, void* const args, const uint32_t size) = 0;

    uint32_t argPoolSize_{0U};
    void *devArgResBaseAddr_{nullptr};
    void *hostArgResBaseAddr_{nullptr};

protected:
    Stream *stream_;

private:
    void FreeFail(StarsArgLoaderResult* const result);

    rtError_t LoadInputOutputArgs(const StarsArgLoaderResult* const result, const rtArgsEx_t* const argsInfo);
    rtError_t LoadInputOutputArgs(const StarsArgLoaderResult* const result, const rtAicpuArgsEx_t* const argsInfo);
    rtError_t LoadInputOutputArgs(const StarsArgLoaderResult* const result, const rtFusionArgsEx_t* const argsInfo);

    Atomic<uint32_t> stmArgHead_{0U}; // recycle
    Atomic<uint32_t> stmArgTail_{0U}; // alloc
    std::mutex stmArgHeadMutex_;
    std::mutex stmArgTailMutex_;
};

class UbArgManage : public StarsArgManager {
public:
    using StarsArgManager::StarsArgManager;
    ~UbArgManage() override = default;
    rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) override;
    void FreeArgMem() override;
    bool AllocStmPool(const uint32_t size, StarsArgLoaderResult* const result) override;
    rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool, AllocPolicy allocPolicy, bool needCopy,
        StarsArgLoaderResult* const result) override;
    rtError_t H2DArgCopy(const StarsArgLoaderResult* const result, void* const args, const uint32_t size) override;
    void RecycleDevLoader(void * const handle) override;
private:
    struct memTsegInfo memTsegInfo_;
    rtError_t ParseArgsCpyWqe(const StarsArgLoaderResult* const result, const uint32_t size) const;
};

class PcieArgManage : public StarsArgManager {
public:
    using StarsArgManager::StarsArgManager;
    ~PcieArgManage() override = default;
    rtError_t MallocArgMem(void *&devAddr, void *&hostAddr) override;
    void FreeArgMem() override;
    bool AllocStmPool(const uint32_t size, StarsArgLoaderResult* const result) override;
    rtError_t AllocCopyPtr(const uint32_t size, const bool useArgPool, AllocPolicy allocPolicy, bool needCopy,
        StarsArgLoaderResult* const result) override;
    rtError_t H2DArgCopy(const StarsArgLoaderResult* const result, void* const args, const uint32_t size) override;
    void RecycleDevLoader(void * const handle) override;
};

}  // namespace runtime
}  // namespace cce

#endif // __CCE_RUNTIME_STARS_ARG_MANAGER_HPP__
