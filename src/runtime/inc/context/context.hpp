/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCE_RUNTIME_CONTEXT_HPP
#define CCE_RUNTIME_CONTEXT_HPP

#include <list>
#include <memory>
#include <unordered_set>
#include "runtime/kernel.h"
#include "runtime/mem.h"
#include "runtime/rt_inner_mem.h"
#include "base.hpp"
#include "osal.hpp"
#include "reference.hpp"
#include "arg_loader.hpp"
#include "pctrace.hpp"
#include "model.hpp"
#include "capture_model.hpp"
#include "label.hpp"
#include "rw_lock.h"
#include "error_message_manage.hpp"
#ifndef CFG_DEV_PLATFORM_PC
#include "error_manager.h"
#endif
#include "profiler_struct.hpp"
#include "task_to_sqe.hpp"
#include "context_manage.hpp"
#include "context_protect.hpp"
#include "context_op_guard.hpp"
#include "rts/rts.h"
#include "mmpa_linux.h"


#define CHECK_CONTEXT_VALID_WITH_RETURN(tmpCtx, ERRCODE) \
    { \
        const bool isValidFlag = ContextManage::CheckContextIsValid((tmpCtx), true); \
        COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_GE, !isValidFlag, (ERRCODE), "ctx is NULL!"); \
    } \
    const ContextProtect tmpCtx##Cp(tmpCtx);

#define CHECK_CONTEXT_VALID_WITH_PROC_RETURN(tmpCtx, ERRCODE, PROC) \
    { \
        const bool flag = ContextManage::CheckContextIsValid((tmpCtx), true); \
        COND_PROC_RETURN_WARN(!flag, (ERRCODE), PROC, "ctx is NULL!"); \
    } \
    const ContextProtect tmpCtx##Cp(tmpCtx);

// 新增：基于 CheckContextUsable 的校验宏（Phase 1.4）
#define CHECK_CONTEXT_USABLE_WITH_RETURN(tmpCtx, ERRCODE) \
    { \
        const bool isValidFlag = ContextManage::CheckContextUsable((tmpCtx)); \
        COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_GE, !isValidFlag, (ERRCODE), "ctx is NULL!"); \
    } \
    const ContextOpGuard tmpCtx##Cp(tmpCtx);

#define RT_STARS_MODEL_RDMADB_TASK_NUM (2U)
namespace cce {
namespace runtime {
class Device;
class Stream;
class Module;
class CaptureModel;
class Program;
class Kernel;
class DavinciKernelTask;
class PCTraceTask;
class Runtime;
class Model;
class Label;
struct ArgLoaderResult;
class DvppGrp;
class SqeInfo;

enum TearDownStatus {
    TEARDOWN_NOT_EXECUTE   = 0,      // TDT threads is idle
    TEARDOWN_WORKING       = 1,      // TDT threads is working
    TEARDOWN_ERROR         = 2,      // TDT threads begin to stop
    TEARDOWN_SUCCESS       = 3,       // TDT threads stopped
};

// Context 类型区分（两维状态模型第一维）
enum class ContextKind : uint8_t {
    PRIMARY_SLOT = 0,   // Primary Context slot 常驻，payload 可重建
    USER_CTX = 1,       // User Context，可物理销毁
};

// Context 状态机枚举（八状态模型，参考 CUDA CUIctxState）
// 注意：使用 enum class 避免 namespace 污染，需用 ContextState::ACTIVE 等方式引用
enum class ContextState : uint32_t {
    UNINITIALIZED = 0,  // 对象存在，payload 未初始化
    INITIALIZING,       // 正在分配 channel/buffer/kernel
    ACTIVE,             // 正常可用（唯一允许用户操作的状态）
    FINALIZING,         // 用户操作被阻断，内部可做最后收尾
    FINALIZED,          // 收尾完成，不再接受任何 work
    DEINITIALIZING,     // 正在拆资源，不可逆
    DEAD,               // 明确标记可回收（User Context 最终状态）
    BROKEN              // Setup 失败
};

// 状态机核心结构体 — 生命周期元信息，与 Context 对象同生共死
// 设计参考：CUDA persistentState 分离模式
struct ContextCore {
    static constexpr uint64_t CONTEXT_MAGIC = 0xDEADBADULL;  // 魔法校验常量，统一引用

    std::atomic<uint64_t> magic{0};                              // 魔法校验：Setup 成功后设为 CONTEXT_MAGIC
    std::atomic<ContextState> state_{ContextState::UNINITIALIZED}; // 当前状态（高频读取用 atomic）
    std::atomic<uint64_t> generation{0};                         // 代际计数器，防 ABA 问题（从 0 开始，Setup 时递增到 1）
    std::atomic<uint32_t> activeOps_{0};                         // 正在进行的操作数（替代旧的 count_）
    std::atomic<uint32_t> childRefs_{0};                         // 子资源引用数（Stream/Event/Model）
    std::atomic<uint32_t> threadBindRefs_{0};                    // 线程绑定引用数
    ContextKind kind{ContextKind::USER_CTX};                      // 区分 PRIMARY_SLOT / USER_CTX
    std::mutex stateMtx_;                                        // 状态转换锁（写入时 mutex 保护）
    Device *device_{nullptr};                                    // 关联的 Device 指针
};

constexpr uint64_t MEM_BLOCK_SIZE = 64ULL * 1024ULL * 1024ULL; // 64MB:64 * 1024 * 1024
constexpr uint32_t TS_NUM_ADC = 2U;
constexpr uint32_t OVERFLOW_ADDR_MAX_SIZE = 512U;
extern bool g_isAddrFlatDevice;
rtError_t LaunchAicpuKernelForCpuSo(const rtKernelLaunchNames_t * const launchNames, const rtArgsEx_t * const argsInfo, Stream * const stm);
class ContextCallBack : public ThreadRunnable {
    void Run(const void * const param) override;
public:
    std::atomic<bool> callBackThreadRunFlag_{false};
};

class Context : public NoCopy {
    // 允许 ContextOpGuard 访问 core_（用于析构时 activeOps_--）
    friend class ContextOpGuard;

public:
    static constexpr uint64_t MEM_ALIGN_SIZE = 0x40ULL;
    Context(Device * const ctxDevice, const bool primaryCtx);
    ~Context() override;

    // ========== 状态机访问方法（Phase 1.9） ==========

    // 获取魔法校验值
    uint64_t GetMagic() const { return core_.magic.load(std::memory_order_relaxed); }

    // 获取当前状态
    ContextState GetState() const { return core_.state_.load(std::memory_order_acquire); }

    // 获取代际计数器值
    uint64_t GetGeneration() const { return core_.generation.load(std::memory_order_acquire); }

    // Pin 当前活跃操作：原子递增 activeOps + 二次状态检查
    // 正确语义：允许多个并发操作同时 pin，只要状态是 ACTIVE
    bool PinActiveOp()
    {
        core_.activeOps_.fetch_add(1, std::memory_order_relaxed);
        // 二次状态检查：如果状态不是 ACTIVE，回退并返回 false
        if (core_.state_.load(std::memory_order_acquire) != ContextState::ACTIVE) {
            core_.activeOps_.fetch_sub(1, std::memory_order_relaxed);
            return false;
        }
        return true;
    }

    // Unpin 活跃操作（由 ContextOpGuard 析构时调用）
    void UnpinActiveOp()
    {
        core_.activeOps_.fetch_sub(1, std::memory_order_relaxed);
    }

    // ========== 原有 Context 接口 ==========

    // init context
    virtual rtError_t Setup();

    // destroy this context
    virtual rtError_t TearDown();

    // Wait event recorded to complete.
    rtError_t Synchronize(int32_t timeout);

    // Launch a kernel function to run on device cores.
    rtError_t LaunchKernel(const void * const stubFunc, const uint32_t coreDim, const rtArgsEx_t *argsInfo,
        Stream *stm, const uint32_t flag, const TaskCfg * const taskcfg = nullptr, const bool isLaunchVec = false);

    rtError_t LaunchKernelWithHandle(void * const progHandle, const uint64_t tilingKey, const uint32_t coreDim,
        const rtArgsEx_t *argsInfo, Stream *stm, const uint32_t flag, const rtTaskCfgInfo_t * const cfgInfo = nullptr,
        const bool isLaunchVec = false);

    rtError_t LaunchKernel(Kernel * const kernel, const uint32_t coreDim, const rtArgsEx_t *argsInfo, Stream *stm,
        const TaskCfg * const taskcfg = nullptr, const bool isLaunchVec = false);

    rtError_t LaunchKernelGetPrefetchCnt(const Kernel * const kernelPtr, const Program * const prog,
        uint32_t &icachePrefetchCnt1, uint32_t &icachePrefetchCnt2, uint8_t &mixType) const;

    rtError_t DatadumpInfoLoad(const void * const dumpInfo, const uint32_t length, const uint32_t flag);

    rtError_t AicpuInfoLoad(const void * const aicpuInfo, const uint32_t length);

    rtError_t DebugRegister(Model * const mdl, const uint32_t flag, const void * const addr, uint32_t * const streamId,
                            uint32_t * const taskId);

    rtError_t DebugUnRegister(Model * const mdl);

    rtError_t DebugRegisterForStream(Stream * const debugStream, const uint32_t flag, const void * const addr,
                                     uint32_t * const streamId, uint32_t * const taskId);

    rtError_t DebugUnRegisterForStream(Stream * const debugStream);

    rtError_t MemcpyAsyncPtr(rtMemcpyAddrInfo * const memcpyAddrInfo, const uint64_t destMax, const uint64_t count,
        Stream *stm, const std::shared_ptr<void> &guardMem = nullptr, const rtTaskCfgInfo_t * const cfgInfo = nullptr,
        const bool isMemcpyDesc = false) const;
    rtError_t GetDevArgsAddr(Stream * const stm, const rtArgsEx_t * const argsInfo, void ** const devArgsAddr,
        void ** const argsHandle) const;
    rtError_t LaunchSqeUpdateTask(const void * const src, const uint64_t cpySize, uint32_t sqId, uint32_t pos,
                                  Stream * const stm);
    rtError_t ReduceAsync(void * const dst, const void * const src, const uint64_t cpySize, const rtRecudeKind_t kind,
        const rtDataType_t type, Stream * const stm, const rtTaskCfgInfo_t * const cfgInfo = nullptr);

    rtError_t ReduceAsyncV2(void * const dst, const void * const src, const uint64_t cpySize, const rtRecudeKind_t kind,
        const rtDataType_t type, Stream * const stm, void * const overflowAddr);

    rtError_t MemsetAsync(void * const ptr, const uint64_t destMax, const uint32_t fillVal, const uint64_t fillCount,
                          Stream * const stm);

    rtError_t MemCopy2DAsync(void * const dst, const uint64_t dstPitch, const void * const src, const uint64_t srcPitch,
        const uint64_t width, const uint64_t height, const rtMemcpyKind_t kind, uint64_t * const realSize,
        Stream * const stm, const uint64_t fixedSize);

    virtual rtError_t StreamCreate(const uint32_t prio, const uint32_t flag, Stream ** const result, DvppGrp *grp = nullptr,
        const bool isSoftWareSqEnable = false);

    virtual rtError_t StreamDestroy(Stream * const stm, bool flag = true);

    void SetStreamsStatus(rtError_t status);

    rtError_t StreamsCleanSq(void);

    rtError_t StreamsKill(void);

    rtError_t StreamsQuery(uint32_t &status);

    rtError_t StreamsTaskClean(void);

    rtError_t StreamsRestore(void);

    rtError_t StreamsUpdate(void);

    rtError_t StreamBeginCapture(Stream * const stm, const rtStreamCaptureMode mode);

    rtError_t StreamEndCapture(Stream * const stm, Model ** const captureMdl);

    rtError_t StreamGetCaptureInfo(const Stream * const stm, rtStreamCaptureStatus * const status,
        Model ** const captureMdl) const;
    
    rtError_t StreamBeginTaskUpdate(Stream * const stm, TaskGroup * handle) const;

    rtError_t StreamEndTaskUpdate(Stream * const stm) const;

    rtError_t ModelGetNodes(const Model * const mdl, uint32_t * const num);

    rtError_t ModelDebugDotPrint(const Model * const mdl);
    
    rtError_t ModelDebugJsonPrint(const Model * const mdl, const char* path, const uint32_t flags);

    rtError_t StreamAddToModel(Stream * const stm, Model * const captureMdl);

    rtError_t ThreadExchangeCaptureMode(rtStreamCaptureMode * const mode) const;

    rtError_t StreamBeginTaskGrp(Stream * const stm);

    rtError_t StreamEndTaskGrp(Stream * const stm, TaskGroup ** const handle) const;

    rtError_t StreamAddToCaptureModelProc(Stream * const stm, Model * const captureMdl, const bool isOriginal = false);

    rtError_t ModelCreate(Model ** const result, ModelType type = RT_MODEL_NORMAL);

    rtError_t AllocCascadeCaptureStream(const Stream * const stm, Model *const captureModel, Stream **newCaptureStream);

    void FreeCascadeCaptureStream(Stream * const cascadeCaptureStm);

    rtError_t CreateNotify(Notify **notify, uint32_t flag);
 
    rtError_t AddNotifyToAddedCaptureStream(Stream * const oriSingleStm, CaptureModel * const captureMdl);

    rtError_t SetNotifyForExeModel(CaptureModel* const captureMdl);

    rtError_t ModelDestroy(Model *mdl);

    rtError_t ModelBindStream(Model * const mdl, Stream * const stm, const uint32_t flag);

    rtError_t ModelUnbindStream(Model * const mdl, Stream * const stm);

    rtError_t ModelAddStream(Model * const mdl, Stream * const stm, const uint32_t flag);

    rtError_t ModelDelStream(Model * const mdl, Stream * const stm);

    rtError_t ModelLoadComplete(Model * const mdl) const;

    rtError_t ModelAddEndGraph(Model * const mdl, Stream * const stm, const uint32_t flags);

    rtError_t ModelExecutorSet(Model * const mdl, const uint8_t flags) const;

    rtError_t ModelNameSet(Model * const mdl, const char_t * const name) const;

    rtError_t ModelGetName(const Model * const mdl, const uint32_t maxLen, char_t * const mdlName) const;

    rtError_t ModelAbort(Model * const mdl) const;

    rtError_t ModelAbortById(uint32_t modelId);

    rtError_t ModelExit(Model * const mdl, Stream * const stm);

    rtError_t ModelBindQueue(Model * const mdl, const uint32_t queueId, const rtModelQueueFlag_t flag) const;

    rtError_t CallbackLaunch(const rtCallback_t callBackFunc, void * const fnData, Stream * const stm,
        const bool isBlock, const int32_t evtId);

    rtError_t RDMASend(const uint32_t sqIndex, const uint32_t wqeIndex, Stream * const stm);

    rtError_t RdmaDbSendToDev(const uint32_t dbIndex, const uint64_t dbInfo, Stream * const stm, const uint32_t taskSqe = 0U) const;

    rtError_t RdmaDbSend(const uint32_t dbIndex, const uint64_t dbInfo, Stream * const stm);

    rtError_t ProfilerTrace(const uint64_t id, const bool notifyFlag, const uint32_t flags, Stream * const stm);

    rtError_t ProfilerTraceEx(const uint64_t id, const uint64_t modelId, const uint16_t tagId, Stream *stm);

    rtError_t SetStreamSqLockUnlock(Stream * const stm, const bool isLock);

    rtError_t NopTask(Stream * const stm) const;

    rtError_t CopyTilingTabToDev(Program * const programHdl, const Device * const device,
                                 void **devCopyMem, uint32_t *TilingTabLen);

    rtError_t ModelTaskUpdate(const Stream *desStm, uint32_t desTaskId, Stream *sinkStm,
                              rtMdlTaskUpdateInfo_t *para);

    rtError_t StreamClear(const Stream * const stm, rtClearStep_t step) const;
    bool IsStreamAbortSupported();
    rtError_t StreamAbort(Stream * const stm);

    rtError_t GetStackBuffer(const rtBinHandle binHandle, const uint32_t coreType, const uint32_t coreId,
                             const void **stack, uint32_t *stackSize) const;
    rtError_t DebugSetDumpMode(const uint64_t mode);
    rtError_t DebugGetStalledCore(rtDbgCoreInfo_t *const coreInfo);
    rtError_t DebugReadAICore(rtDebugMemoryParam_t *const param);
    rtError_t GetExceptionRegInfo(const rtExceptionInfo_t * const exceptionInfo,
        rtExceptionErrRegInfo_t **exceptionErrRegInfo, uint32_t *num) const;
    Stream *GetCtrlSQStream() const;

    void SetDefaultStream(Stream *stm)
    {
        defaultStream_ = stm;
    }
    Stream *DefaultStream_() const
    {
        return defaultStream_;
    }

    Stream *OnlineStream_() const
    {
        return onlineStream_;
    }

    Device *Device_() const
    {
        return device_;
    }

    bool IsPrimary() const
    {
        return isPrimary_;
    }

    rtTaskGenCallback TaskGenCallback_() const
    {
        return taskGenCallback_;
    }

    void InsertStreamList(Stream * const stm)
    {
        std::unique_lock<std::mutex> taskLock(streamLock_);
        try {
            streams_.push_back(stm);
        } catch (std::exception &e) {
            RT_LOG(RT_LOG_ERROR, "%s", e.what());
        }
    }

    Module *GetModuleWithoutCreate(const Program * const prog)
    {
        const uint32_t progId = prog->Id_();
        if (progId >= Runtime::maxProgramNum_) {
            return nullptr;
        }

        const std::unique_lock<std::mutex> taskLock(moduleLock_);
        Module ** const module = moduleAllocator_->GetDataToItemApplied(progId);
        if (module == nullptr) {
            RT_LOG(RT_LOG_ERROR, "Get module pool NULL by id:%u", progId);
            return nullptr;
        }
        return *module;
    }

    Module *GetModule(Program * const prog);
    void PutModule(Module * const delModule);
    rtError_t ReleaseModule(const uint32_t id);

    rtError_t StartOnlineProf(Stream * const stm, const uint32_t sampleNum);
    rtError_t StopOnlineProf(Stream * const stm);
    rtError_t GetOnlineProfData(const Stream * const stm, rtProfDataInfo_t * const pProfData,
                                const uint32_t profDataNum) const;

    rtError_t AdcProfiler(Stream * const stm, const uint64_t addr, const uint32_t length);
    rtError_t LabelSwitchListCreate(Label ** const labels, const size_t num, void ** const labelList) const;

    rtError_t FftsPlusTaskLaunch(const rtFftsPlusTaskInfo_t * const fftsPlusTaskInfo, Stream * const stm,
                                 const uint32_t flag);
    rtError_t CmoAddrTaskLaunch(rtCmoAddrInfo * const cmoAddrInfo, const uint64_t destMax, const rtCmoOpCode_t cmoOpCode,
        Stream * const stm, const uint32_t flag);
    rtError_t NpuGetFloatStatus(void * const outputAddrPtr, const uint64_t outputSize, const uint32_t checkMode,
        Stream * const stm, bool isDebug = false);
    rtError_t NpuClearFloatStatus(const uint32_t checkMode, Stream * const stm, bool isDebug = false);
    rtError_t SetStreamOverflowSwitch(Stream * const stm, const uint32_t flags);

    rtError_t DvppGroupCreate(DvppGrp **grp, const uint32_t flags);
    rtError_t DvppGroupDestory(DvppGrp *grp);
    rtError_t DvppWaitGroupReport(DvppGrp * const grp, const rtDvppGrpCallback callBackFunc, const int32_t timeout);
    rtError_t SetStreamTag(Stream * const stm, const uint32_t geOpTag) const;

    rtError_t CtxSetSysParamOpt(const rtSysParamOpt configOpt, const int64_t configVal);
    rtError_t CtxGetSysParamOpt(const rtSysParamOpt configOpt, int64_t * const configVal);
    rtError_t GetSatStatusForStars(const uint64_t outputSize, Stream * const curStm);
    rtError_t SetUpdateAddrTask(uint64_t devAddr, uint64_t len, Stream *stm);

    rtError_t LaunchRandomNumTask(const rtRandomNumTaskInfo_t *taskInfo, Stream * const stm, const void *reserve) const;

    // 已迁移到 core_.activeOps_（Phase 1.8）
    void ContextInUse()
    {
        core_.activeOps_.fetch_add(1, std::memory_order_relaxed);
    }

    uint64_t ContextOutUse()
    {
        return core_.activeOps_.fetch_sub(1, std::memory_order_relaxed);
    }

    uint64_t GetCount()
    {
        return core_.activeOps_.load(std::memory_order_relaxed);
    }

    void SetContextDeleteStatus()
    {
        isNeedDelete_.Set(true);
    }

    bool GetContextIsNeedDelStatus() const
    {
        return isNeedDelete_.Value();
    }

    void SetCallBackThreadExistFlag()
    {
        callBackThreadExist_.Set(true);
    }

    bool GetCallBackThreadExistFlag() const
    {
        return callBackThreadExist_.Value();
    }

    bool TearDownIsCanExecute();
    void SetTearDownExecuteResult(TearDownStatus status)
    {
        tearDownStatus_ = status;
    }

    void SetINFMode(bool mode)
    {
        infMode_ = mode;
    }

    rtError_t GetNotifyAddress(Notify * const notify, uint64_t &addr, Stream * const stm);

    void *CtxGetOverflowAddr() const
    {
        return overflowAddr_;
    }

    void SetFailureError(const rtError_t error)
    {
        failureError_.Set(error);
    }

    rtError_t GetFailureError() const
    {
        return failureError_.Value();
    }

    bool GetAicpuExecuteModel() const
    {
        return containAicpuExecuteModel_;
    }
    void SetAicpuExecuteModel()
    {
        containAicpuExecuteModel_ = true;
    }

    const std::list<Stream *> StreamList_() const
    {
        return streams_;
    }

    rtError_t LaunchKernelPrepare(Kernel *&registeredKernel,
        Program *&prog, uint32_t &kernelType, Module *&mdl, const void * const stubFunc,
        uint64_t &addr1, uint64_t &addr2, void * const progHandle, const uint64_t tilingKey,
        uint32_t &prefetchCnt1, uint32_t &prefetchCnt2);
    rtError_t LaunchKernelSubmit(TaskInfo *&submitTask, Stream *&stm, const rtArgsEx_t *&argsInfo,
                                 ArgLoaderResult &result, const Program * const programPtr);
    rtError_t SyncStreamsWithTimeout(const std::list<Stream *> &streams, int32_t timeout, const mmTimespec start) const;
    void LaunchKernelRecycle(ArgLoaderResult &result, TaskInfo *&recycleTask, const Program * const prog) const;
    void GetStreamlist(rtStreamlistType_t type, rtStreamlist_t *stmList);
    void GetModelList(rtModelList_t *mdlList);
	rtError_t CheckMemAlign(const void * const addr, const rtDataType_t type) const;
    bool IsStreamInContext(Stream * const stm);
    rtError_t ResourceReset(void);
 
    rtError_t GetContextLastErr()
    {
        const rtError_t error = lastErr_.Value();
        lastErr_.Set(ACL_RT_SUCCESS);
        return error;
    }

    rtError_t PeekContextLastErr() const
    {
        return lastErr_.Value();
    }

    void SetContextLastErr(rtError_t errcode)
    {
        lastErr_.Set(errcode);
    }

    bool ModelIsExistInContext(const Model *mdl);
    bool CheckCanFreeModulePool(uint32_t poolIdx);
    bool CheckCanFreePorgPool(uint32_t poolIdx) const;
    void TryToRecycleModulePool();
    void TryToRecycleProgPool(uint32_t latestPoolIdx);
    void TryToRecycleCtxPool(uint32_t latestPoolIdx);
    void TryToRecycleDevPool(uint32_t latestPoolIdx) const;
    rtError_t TaskReclaimforSyncDevice(const mmTimespec startTime, int32_t timeout);

    std::mutex &GetCaptureLock()
    {
        return captureLock_;
    }

    rtStreamCaptureMode GetContextCaptureMode(void) const
    {
        return captureMode_;
    }

    void SetContextCaptureMode(rtStreamCaptureMode mode)
    {
        captureMode_ = mode;
    }

    uint32_t GetCaptureModeRefNum(rtStreamCaptureMode mode)
    {
        return captureModeRefNum_[mode];
    }

    void CaptureModeEnter(Stream * const stm, rtStreamCaptureMode mode);
    void CaptureModeExit(Stream * const stm);
    bool IsCaptureModeSupport(void) const;

    const std::list<Model *> &GetModelList() const
    {
        return models_;
    }

    SpinLock &GetModelLock()
    {
        return modelLock_;
    }
    rtError_t SetMemcpyDesc(rtMemcpyDesc_t desc, const void * const srcAddr, const void * const dstAddr, const size_t count);

    void SetContextForceReset(const bool isForceReset)
    {
        isForceReset_ = isForceReset;
    }

    rtError_t LaunchUpdateKernelSubmit(TaskInfo * const updateTask, Stream * const stm, const rtArgsEx_t * const argsInfo,
                                       ArgLoaderResult &result);
    rtError_t UpdateTaskPrepare(TaskInfo * const updateTask, const Kernel * const kernel, const uint32_t kernelType,
                                const Stream * const stm) const;
    rtError_t UpdateMixKernelTask(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateNormalKernelTask(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateNormalKernelTaskH2DSubmit(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateNormalKernelTaskD2HSubmit(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateNormalKernelTaskByTS(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateNormalKernelTaskH2DSubmitComm(TaskInfo * const updateTask, Stream * const stm, void * const targetAddrOfUpdatedSqe) const;
    rtError_t UpdateNormalKernelTaskForSoftwareSq(TaskInfo * const updateTask, Stream * const stm) const;
    rtError_t UpdateEndGraphTask(Stream * const origCaptureStream, Stream * const exeStream, Notify *ntf) const;
    rtError_t MemWriteValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm) const;
    rtError_t MemWaitValue(const void * const devAddr, const uint64_t value, const uint32_t flag, Stream * const stm) const;
    rtError_t SendAndRecvDebugTask(RtDebugSendInfo * const sendInfo, rtDebugReportInfo_t * const reportInfo) const;
    uint64_t GetCallBackThreadId() const
    {
        return callBackThreadId_;
    }
    rtError_t CreateContextCallBackThread();
    void DestroyContextCallBackThread();
    std::mutex callbackTheadMutex_;
    Atomic<bool> callBackThreadExist_;
    ContextCallBack threadCallBack_;
    std::unique_ptr<Thread> hostFuncCallBackThread_;
    uint64_t callBackThreadId_;
    TsStreamFailureMode ctxMode_ = CONTINUE_ON_FAILURE;
    std::mutex errMsgLock_;
    ContextCore core_;  // 状态机核心结构体（Phase 1.5）
#ifndef CFG_DEV_PLATFORM_PC
    std::vector<error_message::ErrorItem> errMsg_;
#endif
public:
    std::mutex streamLock_;
};
}
}

#endif  // CCE_RUNTIME_CONTEXT_HPP
