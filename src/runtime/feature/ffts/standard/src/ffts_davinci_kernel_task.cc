#include "davinci_kernel_task.h"
#include "stream.hpp"
#include "runtime.hpp"
#include "thread_local_container.hpp"
#include "fwk_adpt_struct.h"
#include "stars_cond_isa_helper.hpp"
#include "rt_stars_define.h"
#include "context.hpp"
#include "event.hpp"
#include "notify.hpp"
#include "task_fail_callback_manager.hpp"
#include "device/device_error_proc.hpp"
#include "aicpu_sched/common/aicpu_task_struct.h"
#include "context.hpp"
#include "tsch_defines.h"
#include "profiler.hpp"
#include "stars.hpp"
#include "stub_task.hpp"
#include "hwts.hpp"
#include "device.hpp"
#include "raw_device.hpp"
#include "atrace_log.hpp"
#include "task_info.h"
#include "task_manager.h"
#include "error_code.h"
#include "task_execute_time.h"
#include "ffts_task.h"
#include "printf.hpp"

namespace cce {
namespace runtime {
static void CheckCoreLimit(TaskInfo* const taskInfo, const rtDevResLimitType_t resType, const uint16_t blockDim)
{
    const uint32_t coreNum = taskInfo->stream->Device_()->GetResInitValue(resType);
    COND_RETURN_VOID_WARN(blockDim > coreNum,
        "blockDim exceeds coreNum, drv devId=%u, resType=%d, blockDim=%hu, coreNum=%u",
        taskInfo->stream->Device_()->Id_(),
        resType,
        blockDim,
        coreNum);
}

static rtDevResLimitType_t GetCoreType(const TaskInfo* const taskInfo, const RtFftsPlusKernelSqe* const sqe,
    const rtFftsPlusMixAicAivCtx_t* const fftsCtx)
{
    if (fftsCtx != nullptr) {
        switch (fftsCtx->contextType) {
            case RT_CTX_TYPE_MIX_AIC:
                return RT_DEV_RES_CUBE_CORE;
            case RT_CTX_TYPE_MIX_AIV:
                return RT_DEV_RES_VECTOR_CORE;
            default:
                break;
        }
        return RT_DEV_RES_TYPE_MAX;
    }

    if (sqe != nullptr) {
        switch (sqe->fftsType) {
            case TS_FFTS_TYPE_AIC_ONLY:
                return RT_DEV_RES_CUBE_CORE;
            case TS_FFTS_TYPE_AIV_ONLY:
                return RT_DEV_RES_VECTOR_CORE;
            default:
                break;
        }
        return RT_DEV_RES_TYPE_MAX;
    }

    switch (taskInfo->type) {
        case TS_TASK_TYPE_KERNEL_AICORE:
            return RT_DEV_RES_CUBE_CORE;
        case TS_TASK_TYPE_KERNEL_AIVEC:
            return RT_DEV_RES_VECTOR_CORE;
        default:
            break;
    }

    return RT_DEV_RES_TYPE_MAX;
}

static void CheckBlockDim(TaskInfo* const taskInfo, const RtFftsPlusKernelSqe* const sqe,
    const rtFftsPlusMixAicAivCtx_t* const fftsCtx)
{
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    if (GetSchemMode(aicTaskInfo) != static_cast<uint32_t>(RT_SCHEM_MODE_BATCH)) {
        return;
    }

    const uint16_t blockDim = aicTaskInfo->comm.dim;
    rtDevResLimitType_t coreType = GetCoreType(taskInfo, sqe, fftsCtx);
    if (coreType == RT_DEV_RES_TYPE_MAX) {
        return;
    }

    if (IS_SUPPORT_CHIP_FEATURE(Runtime::Instance()->GetChipType(),
        RtOptionalFeatureType::RT_FEATURE_DEVICE_EXTRA_VECTOR_CORE) &&
        coreType == RT_DEV_RES_VECTOR_CORE) {
        const uint32_t cubeCoreNum = taskInfo->stream->Device_()->GetResInitValue(RT_DEV_RES_CUBE_CORE);
        const uint32_t vectorCoreNum = taskInfo->stream->Device_()->GetResInitValue(RT_DEV_RES_VECTOR_CORE);
        const uint32_t totalCoreNum = cubeCoreNum + vectorCoreNum;

        COND_RETURN_VOID_WARN(blockDim > totalCoreNum,
            "blockDim exceeds total coreNum, drv devId=%u, blockDim=%hu, cubeCoreNum=%u, vectorCoreNum=%u, totalCoreNum=%u",
            taskInfo->stream->Device_()->Id_(),
            blockDim,
            cubeCoreNum,
            vectorCoreNum,
            totalCoreNum);
    } else {
        CheckCoreLimit(taskInfo, coreType, blockDim);
    }
}

void ShowDavinciTaskMixDebug(const rtFftsPlusMixAicAivCtx_t * const fftsCtx)
{
    if (CheckLogLevel(static_cast<int32_t>(RUNTIME), DLOG_INFO) == 0) {
        return;
    }

    const uint32_t * const buf = RtPtrToPtr<const uint32_t *>(fftsCtx);
    RT_LOG(RT_LOG_INFO, "The DavinciTask Mix context-buf:"
        "%#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, "
        "%#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, "
        "%#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, "
        "%#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, %#010x, ",
        buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7],
        buf[8], buf[9], buf[10], buf[11], buf[12], buf[13], buf[14], buf[15],
        buf[16], buf[17], buf[18], buf[19], buf[20], buf[21], buf[22], buf[23],
        buf[24], buf[25], buf[26], buf[27], buf[28], buf[29], buf[30], buf[31]);

    return;
}

static void SetFftsTypeByFuncType(const uint32_t funcType, RtFftsPlusKernelSqe * const sqe)
{
    switch (funcType) {
        case KERNEL_FUNCTION_TYPE_AIC:
        case KERNEL_FUNCTION_TYPE_AIC_ROLLBACK:
            sqe->fftsType = TS_FFTS_TYPE_AIC_ONLY;
            break;
        case KERNEL_FUNCTION_TYPE_AIV:
        case KERNEL_FUNCTION_TYPE_AIV_ROLLBACK:
            sqe->fftsType = TS_FFTS_TYPE_AIV_ONLY;
            break;
        default:
            sqe->fftsType = TS_FFTS_TYPE_AIC_ONLY;
            break;
    }
}

static void ConstructFFTSPlusFFTSType(const uint32_t machine, const uint32_t type, RtFftsPlusKernelSqe * const sqe)
{
    switch (machine) {
        case Program::MACH_AI_VECTOR:
            sqe->fftsType = TS_FFTS_TYPE_AIV_ONLY;
            break;
        case Program::MACH_AI_CVMIX:
            sqe->fftsType = TS_FFTS_TYPE_AIC_AIV_MIX;
            break;
        case Program::MACH_AI_MIX_KERNEL:
            SetFftsTypeByFuncType(type, sqe);
            break;
        default:
            sqe->fftsType = TS_FFTS_TYPE_AIC_ONLY;
            break;
    }
}

void FillFftsPlusMixSqeSubtask(const AicTaskInfo *taskInfo, uint8_t *const subtype)
{
    *subtype = 0U;
    switch (taskInfo->kernel->GetMixType()) {
        case MIX_AIC:
            *subtype = RT_CTX_TYPE_MIX_AIC;
            break;
        case MIX_AIV:
            *subtype = RT_CTX_TYPE_MIX_AIV;
            break;
        case MIX_AIC_AIV_MAIN_AIC:
            *subtype = RT_CTX_TYPE_MIX_AIC;
            break;
        case MIX_AIC_AIV_MAIN_AIV:
            *subtype = RT_CTX_TYPE_MIX_AIV;
            break;
        default:
            break;
    }
    return;
}

void FillFftsMixSqeForDavinciTask(TaskInfo* taskInfo, rtStarsSqe_t *const command, uint32_t minStackSize, rtError_t copyRet)
{
    rtFftsPlusSqe_t *sqe = &(command->fftsPlusSqe);
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    Stream * const stm = taskInfo->stream;
    Device *dev = stm->Device_();
    uint64_t stackSize = KERNEL_STACK_SIZE_32K;
    uint64_t stackPhyBase = RtPtrToValue(dev->GetStackPhyBase32k());
    Program *programPtr = nullptr;
    const Kernel *kernelPtr = aicTaskInfo->kernel;
    if (kernelPtr != nullptr) {
        programPtr = kernelPtr->Program_();
        if (programPtr != nullptr) {
            stackSize = programPtr->GetStackSize();
            RT_LOG(
                RT_LOG_INFO, "kernelNames_=%s, stackSize=%lu.", programPtr->GetKernelNamesBuffer().c_str(), stackSize);
        }
    }

    if (likely(minStackSize == 0)) {
        if (stackSize == KERNEL_STACK_SIZE_16K) {
            stackPhyBase = RtPtrToValue(dev->GetStackPhyBase16k());
        }
        RT_LOG(RT_LOG_INFO, "stackSize=%uByte, stackPhyBase=%#llx", stackSize, stackPhyBase);
    } else {
        if (minStackSize <= KERNEL_STACK_SIZE_32K) {
            stackPhyBase = RtPtrToValue(dev->GetStackPhyBase32k());
            stackSize = KERNEL_STACK_SIZE_32K;
        } else {
            stackPhyBase = RtPtrToValue(dev->GetCustomerStackPhyBase());
            stackSize = Runtime::Instance()->GetDeviceCustomerStackSize();
        }
        RT_LOG(RT_LOG_INFO,
            "minStackSize=%uByte, stackSize=%uByte, stackPhyBase=%#llx",
            minStackSize,
            stackSize,
            stackPhyBase);
    }

    for (size_t i = 0LU; i < (sizeof(sqe->reserved16) / sizeof(sqe->reserved16[0])); i++) {
        sqe->reserved16[i] = 0U;
    }
    rtStarsFftsPlusHeader_t *sqeHeader = RtPtrToPtr<rtStarsFftsPlusHeader_t *>(&(sqe->sqeHeader));
    sqeHeader->type = 0U;
    if (copyRet != RT_ERROR_NONE) {
        sqeHeader->type = 63U;
    }
    sqeHeader->ie = 0U;
    sqeHeader->preP = 0U;
    sqeHeader->postP = 0U;
    if ((aicTaskInfo->comm.kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) {
        if (stm->IsOverflowEnable()) {
            sqeHeader->preP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        }
        sqeHeader->postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        sqe->reserved16[1U] = sqe->reserved16[1U] | SQE_BIZ_FLAG_DATADUMP;
    }
    if ((stm->IsDebugRegister() && (!stm->GetBindFlag()))) {
        sqeHeader->postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
    }
    sqeHeader->wrCqe = stm->GetStarsWrCqeFlag();

    sqeHeader->rtStreamId = static_cast<uint16_t>(stm->Id_());
    sqeHeader->taskId = taskInfo->id;
    sqeHeader->overflowEn = stm->IsOverflowEnable();
    sqeHeader->blockDim = aicTaskInfo->comm.dim;
    sqe->fftsType = RT_FFTS_PLUS_TYPE;
    sqe->kernelCredit = static_cast<uint8_t>(GetAicoreKernelCredit(aicTaskInfo->timeout));
    FillFftsPlusMixSqeSubtask(aicTaskInfo, &sqe->subType);
    const Stream *dsaStm = stm->Device_()->TsFFtsDsaStream_();

    uint16_t dsaSqId = 0U;
    if (dsaStm != nullptr) {
        dsaSqId = static_cast<uint16_t>(dsaStm->GetSqId());
    }

    sqe->dsaSqId = dsaSqId;
    sqe->totalContextNum = 1U;
    sqe->readyContextNum = 1U;
    sqe->preloadContextNum = 1U;
    sqe->stackPhyBaseL = static_cast<uint32_t>(stackPhyBase);
    sqe->stackPhyBaseH = static_cast<uint32_t>(stackPhyBase >> UINT32_BIT_NUM);
    const uint64_t devMemAddr = RtPtrToValue(aicTaskInfo->descAlignBuf);
    sqe->contextAddressBaseL = static_cast<uint32_t>(devMemAddr);
    sqe->contextAddressBaseH =
        (static_cast<uint32_t>(devMemAddr >> UINT32_BIT_NUM)) & MASK_17_BIT;

    if (Runtime::Instance()->GetL2CacheProfFlag()) {
        sqeHeader->postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        sqe->reserved16[1U] = sqe->reserved16[1U] | SQE_BIZ_FLAG_L2CACHE;
    }

    if ((!stm->GetBindFlag()) && (Runtime::Instance()->GetBiuperfProfFlag())) {
        if (sqeHeader->postP == RT_STARS_SQE_INT_DIR_TO_TSCPU) {
            RT_LOG(RT_LOG_WARNING, "post-p has already be set, service scenarios conflict.");
        } else {
            sqeHeader->preP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
            sqeHeader->postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
            sqe->reserved16[1U] = sqe->reserved16[1U] | SQE_BIZ_FLAG_BIUPERF;
        }
    }

    if (programPtr != nullptr && programPtr->IsDcacheLockOp()) {
        sqeHeader->postP = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        sqe->subType = RT_STARS_DCACHE_LOCK_OP;
    }

    RT_LOG(RT_LOG_INFO, "kernelFlag=%d, l2CacheProfFlag=%d, bindFlag=%d, biuperfProfFlag=%d, postP=%u, subType=0x%x, "
        "kernelCredit=%u",
        aicTaskInfo->comm.kernelFlag, Runtime::Instance()->GetL2CacheProfFlag(), stm->GetBindFlag(),
        Runtime::Instance()->GetBiuperfProfFlag(), sqeHeader->postP, sqe->subType, sqe->kernelCredit);

    PrintSqe(command, "MixTask");
    return;
}

static QosMasterType GetQosMasterTypeForCtx(const rtFftsPlusMixAicAivCtx_t *fftsCtx)
{
    QosMasterType masterType = QosMasterType::MASTER_INVALID;
    switch (fftsCtx->contextType) {
        case RT_CTX_TYPE_MIX_AIC:
            masterType = QosMasterType::MASTER_AIC_INS;
            break;
        case RT_CTX_TYPE_MIX_AIV:
            masterType = QosMasterType::MASTER_AIV_INS;
            break;
        default:
            RT_LOG(RT_LOG_INFO, "fftsCtx->contextType is %u, there is no matching masterType.", fftsCtx->contextType);
            break;
    }
    return masterType;
}

static void UpdateQosCfgInFftsCtx(rtFftsPlusMixAicAivCtx_t *fftsCtx, TaskInfo* const taskInfo)
{
    RawDevice * const dev = RtPtrToPtr<RawDevice*>(taskInfo->stream->Device_());
    if (!dev->GetQosCfg().isAicoreQosConfiged) {
        return;
    }
    QosMasterType masterType = GetQosMasterTypeForCtx(fftsCtx);
    RT_LOG(RT_LOG_INFO, "Begin to update fftsCtx qos info, masterType is %u.", static_cast<uint32_t>(masterType));
    if (masterType >= QosMasterType::MASTER_AIC_DAT && masterType <= QosMasterType::MASTER_AIV_INS) {
        const std::array<qos_master_config_type, MAX_ACC_QOS_CFG_NUM> &aicoreQosCfg = dev->GetQosCfg().aicoreQosCfg;
        const auto index = static_cast<uint32_t>(masterType) - static_cast<uint32_t>(QosMasterType::MASTER_AIC_DAT);
        if (aicoreQosCfg[index].mode == 0) {
            fftsCtx->pmg = aicoreQosCfg[index].pmg;
            fftsCtx->partId = aicoreQosCfg[index].mpamId;
            fftsCtx->qos = aicoreQosCfg[index].qos;
        } else {
            RT_LOG(RT_LOG_INFO, "mode is not 0, no need to update ctx, mode=%u, index=%u.",
                aicoreQosCfg[index].mode, index);
        }
    } else {
        RT_LOG(RT_LOG_ERROR, "masterType (%u) is invalid, the QoS will not be updated.", static_cast<uint32_t>(masterType));
    }
    return;
}

void FillFftsAicAivCtxForDavinciTask(TaskInfo* const taskInfo, rtFftsPlusMixAicAivCtx_t *fftsCtx, uint32_t& minStackSize)
{
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    const uint64_t argsAddr = RtPtrToValue(aicTaskInfo->comm.args);
    const uint64_t funcAddr = aicTaskInfo->funcAddr;
    const uint64_t funcAddr2 = aicTaskInfo->funcAddr1;
    uint8_t mixType = static_cast<uint8_t>(NO_MIX);
    uint32_t taskRation = 0U;
    uint32_t prefetchCnt1 = 0U;
    uint32_t prefetchCnt2 = 0U;
    const Kernel *kernelPtr = aicTaskInfo->kernel;
    if (kernelPtr != nullptr) {
        mixType = kernelPtr->GetMixType();
        taskRation = kernelPtr->GetTaskRation();
        prefetchCnt1 = kernelPtr->PrefetchCnt1_();
        prefetchCnt2 = kernelPtr->PrefetchCnt2_();
        minStackSize = kernelPtr->GetMinStackSize1() > kernelPtr->GetMinStackSize2() ? kernelPtr->GetMinStackSize1()
                                                                                     : kernelPtr->GetMinStackSize2();
    }
    fftsCtx->nonTailAicTaskStartPcL = 0U;
    fftsCtx->nonTailAicTaskStartPcH = 0U;
    fftsCtx->tailAicTaskStartPcL = 0U;
    fftsCtx->tailAicTaskStartPcH = 0U;
    fftsCtx->nonTailAivTaskStartPcL = 0U;
    fftsCtx->nonTailAivTaskStartPcH = 0U;
    fftsCtx->tailAivTaskStartPcL = 0U;
    fftsCtx->tailAivTaskStartPcH = 0U;
    fftsCtx->aicIcachePrefetchCnt = 0U;
    fftsCtx->aivIcachePrefetchCnt = 0U;

    switch (mixType) {
        case MIX_AIC:
            fftsCtx->contextType = RT_CTX_TYPE_MIX_AIC;
            fftsCtx->nonTailBlockRatioN = 0U;
            fftsCtx->tailBlockRatioN = 0U;
            fftsCtx->nonTailAicTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->nonTailAicTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->tailAicTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->tailAicTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->aicIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
            break;
        case MIX_AIV:
            fftsCtx->contextType = RT_CTX_TYPE_MIX_AIV;
            fftsCtx->nonTailBlockRatioN = 0U;
            fftsCtx->tailBlockRatioN = 0U;
            fftsCtx->nonTailAivTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->nonTailAivTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->tailAivTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->tailAivTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->aivIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt2);
            break;
        case MIX_AIC_AIV_MAIN_AIC:
        case MIX_AIC_AIV_MAIN_AIV:
            if (mixType == MIX_AIC_AIV_MAIN_AIC) {
                fftsCtx->contextType = RT_CTX_TYPE_MIX_AIC;
            } else {
                fftsCtx->contextType = RT_CTX_TYPE_MIX_AIV;
            }
            fftsCtx->nonTailBlockRatioN = static_cast<uint8_t>(taskRation);
            fftsCtx->tailBlockRatioN = static_cast<uint8_t>(taskRation);
            fftsCtx->nonTailAicTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->nonTailAicTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->tailAicTaskStartPcL = static_cast<uint32_t>(funcAddr & MASK_32_BIT);
            fftsCtx->tailAicTaskStartPcH =
                static_cast<uint16_t>((funcAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->nonTailAivTaskStartPcL = static_cast<uint32_t>(funcAddr2 & MASK_32_BIT);
            fftsCtx->nonTailAivTaskStartPcH =
                static_cast<uint16_t>((funcAddr2 >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->tailAivTaskStartPcL = static_cast<uint32_t>(funcAddr2 & MASK_32_BIT);
            fftsCtx->tailAivTaskStartPcH =
                static_cast<uint16_t>((funcAddr2 >> UINT32_BIT_NUM) & MASK_32_BIT);
            fftsCtx->aicIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt1);
            fftsCtx->aivIcachePrefetchCnt = static_cast<uint16_t>(prefetchCnt2);
            break;
        default:
            RT_LOG(RT_LOG_ERROR, "DavinciKernelTask mix error. ");
            return;
    }

    fftsCtx->successorNum = 0U;
    fftsCtx->successorList[0] = 0U;
    fftsCtx->dumpSwitch = 0U;
    fftsCtx->aten = 0U;
    fftsCtx->predCnt = 0U;
    fftsCtx->predCntInit = 0U;
    fftsCtx->schem = 0U;
    if (IS_SUPPORT_CHIP_FEATURE(Runtime::Instance()->GetChipType(), RtOptionalFeatureType::RT_FEATURE_TASK_FFTS_PLUS)) {
        CheckBlockDim(taskInfo, nullptr, fftsCtx);
        fftsCtx->schem = static_cast<uint16_t>(GetSchemMode(aicTaskInfo));
        RT_LOG(RT_LOG_INFO, "set schemMode=%u, cfgInfo schemMode=%u, taskType=%u", fftsCtx->schem, aicTaskInfo->schemMode, taskInfo->type);
    }
    fftsCtx->atm = 0U;
    fftsCtx->prefetchEnableBitmap = 0U;
    fftsCtx->prefetchOnceBitmap = 0U;
    fftsCtx->threadId = 0U;
    if (unlikely(minStackSize > KERNEL_STACK_SIZE_32K)) {
        const uint32_t stackSize = Runtime::Instance()->GetDeviceCustomerStackSize();
        const uint32_t stackLevel = stackSize / KERNEL_STACK_SIZE_16K - 2U;
        fftsCtx->threadId = static_cast<uint16_t>(stackLevel);
        RT_LOG(
            RT_LOG_DEBUG, "minStackSize=%uByte, stackSize=%uByte, stackLevel=%u", minStackSize, stackSize, stackLevel);
    }
    fftsCtx->threadDim = 1U;
    fftsCtx->nonTailBlockdim = aicTaskInfo->comm.dim;
    fftsCtx->tailBlockdim = aicTaskInfo->comm.dim;
    fftsCtx->aicTaskParamPtrL = static_cast<uint32_t>(argsAddr & MASK_32_BIT);
    fftsCtx->aicTaskParamPtrH = static_cast<uint16_t>((argsAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
    fftsCtx->aicTaskParamPtrOffset = static_cast<uint16_t>(aicTaskInfo->comm.argsSize);
    fftsCtx->aivTaskParamPtrL = static_cast<uint32_t>(argsAddr & MASK_32_BIT);
    fftsCtx->aivTaskParamPtrH = static_cast<uint16_t>((argsAddr >> UINT32_BIT_NUM) & MASK_32_BIT);
    fftsCtx->aivTaskParamPtrOffset = static_cast<uint16_t>(aicTaskInfo->comm.argsSize);
    fftsCtx->pmg = 0U;
    fftsCtx->ns = 1U;
    fftsCtx->partId = 0U;
    fftsCtx->qos = 0U;
    fftsCtx->srcSlot[0] = 0U;
    fftsCtx->srcSlot[1] = 0U;

    UpdateQosCfgInFftsCtx(fftsCtx, taskInfo);
    return;
}

static rtError_t RuntimeDevMemAlloc(void ** const dptr, const uint64_t size, const rtMemType_t type, Device *dev)
{
    rtError_t ret = (dev->Driver_())->DevMemAlloc(dptr, size, type, dev->Id_(), MODULEID_RUNTIME, false);
    if (ret == RT_ERROR_DRV_OUT_MEMORY) {
        RT_LOG(RT_LOG_WARNING, "device_id=%u alloc small page mem OOM, alloc huge page size=%u.", dev->Id_(), size);
        ret = (dev->Driver_())->DevMemAlloc(dptr, size, RT_MEMORY_POLICY_HUGE_PAGE_ONLY, dev->Id_());
    }
    return ret;
}

static rtError_t AllocFftsMixDescMemForDavinciTask(TaskInfo *taskInfo)
{
    constexpr uint32_t descBufLen = CONTEXT_ALIGN_LEN;
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    const rtError_t ret = RuntimeDevMemAlloc(&(aicTaskInfo->descBuf),
        static_cast<uint64_t>(descBufLen + CONTEXT_ALIGN_LEN),
        RT_MEMORY_HBM, taskInfo->stream->Device_());
    COND_RETURN_ERROR((ret != RT_ERROR_NONE) || (aicTaskInfo->descBuf == nullptr), ret,
                      "alloc fftsPlusDescDev failed, retCode=%#x, descBufLen=%u(bytes), device_id=%u.",
                      ret, descBufLen, taskInfo->stream->Device_()->Id_());
    const uint64_t descAlign = (RtPtrToValue(aicTaskInfo->descBuf) & 0x7FU) == 0U ?
        RtPtrToValue(aicTaskInfo->descBuf) :
        (((RtPtrToValue(aicTaskInfo->descBuf) >> CONTEXT_ALIGN_BIT) + 1U) << CONTEXT_ALIGN_BIT);
    aicTaskInfo->descAlignBuf = RtValueToPtr<void *>(descAlign);
    return RT_ERROR_NONE;
}

static rtError_t DavinciFftsPlusTaskPoolH2D(TaskInfo* taskInfo, const void * const src)
{
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    Handle *handle = static_cast<Handle *>(aicTaskInfo->comm.argHandle);
    void *devAddr = handle->argsAlloc->GetDevAddr(handle->kerArgs);
    COND_RETURN_ERROR((devAddr == nullptr), RT_ERROR_INVALID_VALUE,
        "devAddr is null, device_id=%u, stream_id=%d, task_id=%u.",
        taskInfo->stream->Device_()->Id_(), taskInfo->stream->Id_(), taskInfo->id);

    const rtError_t error = handle->argsAlloc->H2DMemCopy(devAddr, src, CONTEXT_ALIGN_LEN);
    aicTaskInfo->descBuf = devAddr;
    aicTaskInfo->descAlignBuf = devAddr;
    return error;
}

static rtError_t DavinciFftsPlusTaskNormalH2D(TaskInfo* taskInfo, const void *src)
{
    constexpr uint32_t descBufLen = static_cast<uint32_t>(CONTEXT_ALIGN_LEN);
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    const auto dev = taskInfo->stream->Device_();
    rtError_t ret = AllocFftsMixDescMemForDavinciTask(taskInfo);
    COND_RETURN_ERROR((ret != RT_ERROR_NONE) || (aicTaskInfo->descBuf == nullptr), ret,
                      "stream_id=%d, task_id=%u, device_id=%u, alloc fftsPlusDescDev failed, "
                      "descBufLen=%u(bytes), retCode=%#x.", taskInfo->stream->Id_(),
                      taskInfo->id, dev->Id_(), descBufLen, ret);
    ret = dev->Driver_()->MemCopySync(aicTaskInfo->descAlignBuf, descBufLen, src,
                                      descBufLen, RT_MEMCPY_HOST_TO_DEVICE);
    if (ret != RT_ERROR_NONE) {
        RT_LOG_INNER_MSG(RT_LOG_ERROR, "stream_id=%d, task_id=%u, device_id=%u, MemCopySync args failed, retCode=%#x.",
                         taskInfo->stream->Id_(), taskInfo->id, dev->Id_(), ret);
    }
    return ret;
}

void ConstructFftsMixSqeForDavinciTask(TaskInfo* taskInfo, rtStarsSqe_t *const command)
{
    rtFftsPlusMixAicAivCtx_t fftsCtx = {};
    uint32_t minStackSize = 0U;
    FillFftsAicAivCtxForDavinciTask(taskInfo, &fftsCtx, minStackSize);
    rtError_t ret = RT_ERROR_NONE;
    const auto dev = taskInfo->stream->Device_();
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    if (aicTaskInfo->mixOpt == 1) {
        ret = DavinciFftsPlusTaskPoolH2D(taskInfo, static_cast<void *>(&fftsCtx));
    } else {
        ret = DavinciFftsPlusTaskNormalH2D(taskInfo, static_cast<void *>(&fftsCtx));
    }

    RT_LOG(RT_LOG_INFO, "device_id=%u, stream_id=%d, task_id=%u, taskType=%u, mixOpt:%hhu, handle:%p, "
        "descBuf=%" PRIu64 ", descAlignBuf=%" PRIu64 ".",
        dev->Id_(), taskInfo->stream->Id_(), taskInfo->id, taskInfo->type, aicTaskInfo->mixOpt,
        aicTaskInfo->comm.argHandle, aicTaskInfo->descBuf, aicTaskInfo->descAlignBuf);

    COND_LOG_ERROR(ret != RT_ERROR_NONE, "stream_id=%d, task_id=%u, mix h2d failed, retCode=%#x.",
                   taskInfo->stream->Id_(), taskInfo->id, ret);
    FillFftsMixSqeForDavinciTask(taskInfo, command, minStackSize, ret);
    SqeTaskUpdateForFftsPlus(taskInfo, command);
    ShowDavinciTaskMixDebug(&fftsCtx);
    return;
}

static QosMasterType GetQosMasterTypeForSqe(const RtFftsPlusKernelSqe *sqe)
{
    QosMasterType masterType = QosMasterType::MASTER_INVALID;
    switch (sqe->fftsType) {
        case TS_FFTS_TYPE_AIC_ONLY:
            masterType = QosMasterType::MASTER_AIC_INS;
            break;
        case TS_FFTS_TYPE_AIV_ONLY:
            masterType = QosMasterType::MASTER_AIV_INS;
            break;
        default:
            RT_LOG(RT_LOG_INFO, "sqe->fftsType is %u, there is no matching masterType.", sqe->fftsType);
            break;
    }
    return masterType;
}

static void UpdateQosCfgInAicoreSqe(RtFftsPlusKernelSqe *sqe, TaskInfo* const taskInfo)
{
    RawDevice * const dev = RtPtrToPtr<RawDevice*>(taskInfo->stream->Device_());
    if (!dev->GetQosCfg().isAicoreQosConfiged) {
        return;
    }
    QosMasterType masterType = GetQosMasterTypeForSqe(sqe);
    RT_LOG(RT_LOG_INFO, "Begin to update sqe qos info, masterType is %u.", static_cast<uint32_t>(masterType));
    if (masterType >= QosMasterType::MASTER_AIC_DAT && masterType <= QosMasterType::MASTER_AIV_INS) {
        const std::array<qos_master_config_type, MAX_ACC_QOS_CFG_NUM> &aicoreQosCfg = dev->GetQosCfg().aicoreQosCfg;
        const auto index = static_cast<uint32_t>(masterType) - static_cast<uint32_t>(QosMasterType::MASTER_AIC_DAT);
        if (aicoreQosCfg[index].mode == 0) {
            sqe->pmg = aicoreQosCfg[index].pmg;
            sqe->part_id = aicoreQosCfg[index].mpamId;
            sqe->qos = aicoreQosCfg[index].qos;
        } else {
            RT_LOG(RT_LOG_INFO, "mode is not 0, no need to update sqe, mode=%u, index=%u.",
                aicoreQosCfg[index].mode, index);
        }
    } else {
        RT_LOG(RT_LOG_ERROR, "masterType (%u) is invalid, the QoS will not be updated.", static_cast<uint32_t>(masterType));
    }
    return;
}

void ConstructAICoreSqeForDavinciTask(TaskInfo* const taskInfo, rtStarsSqe_t *const command)
{
    RtFftsPlusKernelSqe *sqe = &(command->fftsPlusKernelSqe);
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    Stream * const stm = taskInfo->stream;
    Device *dev = stm->Device_();
    uint64_t stackSize = KERNEL_STACK_SIZE_32K;
    const uint64_t funcAddr = aicTaskInfo->funcAddr;
    uint8_t funcType = 0U;
    uint32_t prefetchCnt1 = 0U;
    uint32_t minStackSize = 0U;
    if (aicTaskInfo->kernel != nullptr) {
        funcType = aicTaskInfo->kernel->GetFuncType();
        prefetchCnt1 = aicTaskInfo->kernel->PrefetchCnt1_();
        minStackSize = aicTaskInfo->kernel->GetMinStackSize1();
    }

    uint64_t stackPhyBase = 0UL;
    if (likely(minStackSize == 0)) {
        stackPhyBase = RtPtrToValue(dev->GetStackPhyBase32k());
        if (stackSize == KERNEL_STACK_SIZE_16K) {
            stackPhyBase = RtPtrToValue(dev->GetStackPhyBase16k());
        }
    } else {
        if (minStackSize <= KERNEL_STACK_SIZE_32K) {
            stackPhyBase = RtPtrToValue(dev->GetStackPhyBase32k());
            stackSize = KERNEL_STACK_SIZE_32K;
        } else {
            stackPhyBase = RtPtrToValue(dev->GetCustomerStackPhyBase());
            stackSize = Runtime::Instance()->GetDeviceCustomerStackSize();
        }
    }

    for (size_t i = 0LU; i < (sizeof(sqe->res8) / sizeof(sqe->res8[0])); i++) {
        sqe->res8[i] = 0U;
    }
    sqe->header.ie = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.type = RT_STARS_SQE_TYPE_FFTS;
    sqe->header.pre_p = RT_STARS_SQE_INT_DIR_NO;
    sqe->header.post_p = RT_STARS_SQE_INT_DIR_NO;
    if (((aicTaskInfo->comm.kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) ||
        (stm->IsDebugRegister() && (!stm->GetBindFlag()))) {
        sqe->header.post_p = RT_STARS_SQE_INT_DIR_TO_TSCPU;
    }

    if ((!stm->GetBindFlag()) && (Runtime::Instance()->GetBiuperfProfFlag())) {
        if (sqe->header.post_p == RT_STARS_SQE_INT_DIR_TO_TSCPU) {
            RT_LOG(RT_LOG_WARNING, "post-p has already be set, service scenarios conflict.");
        } else {
            sqe->header.pre_p = RT_STARS_SQE_INT_DIR_TO_TSCPU;
            sqe->header.post_p = RT_STARS_SQE_INT_DIR_TO_TSCPU;
            sqe->res8[1U] = sqe->res8[1U] | SQE_BIZ_FLAG_BIUPERF;
        }
    }
    sqe->header.task_id = taskInfo->id;
    ConstructFFTSPlusFFTSType(aicTaskInfo->machine, funcType, sqe);
    sqe->header.wr_cqe = stm->GetStarsWrCqeFlag();
    sqe->header.block_dim = aicTaskInfo->comm.dim;
    sqe->header.rt_stream_id = static_cast<uint16_t>(stm->Id_());
    sqe->wrr_ratio = 1U;
    sqe->res1 = 0U;
    sqe->res2 = 0U;
    sqe->schem = 0U;
    sqe->sqe_index = 0U;
    sqe->kernel_credit = GetAicoreKernelCredit(aicTaskInfo->timeout);

    RT_LOG(RT_LOG_INFO, "bindFlag=%d, biuperfProfFla=%d, fftsType=%u, funcType=%u, prefetchCnt1=%u, chipType=%u, "
        "cfgInfo schemMode=%u, taskType=%u, kernelFlag=%u, l2CacheProfFlag=%u, kernelCredit=%u, machine=%u, "
        "minStackSize=%u(bytes), stackSize=%u(bytes), stackPhyBase=%#llx.",
        stm->GetBindFlag(), Runtime::Instance()->GetBiuperfProfFlag(), sqe->fftsType, funcType, prefetchCnt1,
        Runtime::Instance()->GetChipType(), aicTaskInfo->schemMode, taskInfo->type, aicTaskInfo->comm.kernelFlag,
        Runtime::Instance()->GetL2CacheProfFlag(), sqe->kernel_credit, aicTaskInfo->machine,
        minStackSize, stackSize, stackPhyBase);
    if (IS_SUPPORT_CHIP_FEATURE(Runtime::Instance()->GetChipType(), RtOptionalFeatureType::RT_FEATURE_TASK_FFTS_PLUS)) {
        if ((taskInfo->type == TS_TASK_TYPE_KERNEL_AICORE) || (taskInfo->type == TS_TASK_TYPE_KERNEL_AIVEC)) {
            CheckBlockDim(taskInfo, sqe, nullptr);
            sqe->schem = static_cast<uint16_t>(GetSchemMode(aicTaskInfo));
            RT_LOG(RT_LOG_INFO, "set schemMode=%u, cfgInfo schemMode=%u, taskType=%u", sqe->schem, aicTaskInfo->schemMode, taskInfo->type);
        }
    }
    sqe->res3 = 0U;
    sqe->icache_prefetch_cnt = 0U;
    sqe->stackPhyBaseLow = static_cast<uint32_t>(stackPhyBase);
    sqe->stackPhyBaseHigh = static_cast<uint32_t>(stackPhyBase >> UINT32_BIT_NUM);
    sqe->res4 = 0U;
    sqe->pmg = 0U;
    sqe->ns = 1U;
    sqe->part_id = aicTaskInfo->partId;
    sqe->res5 = 0U;
    sqe->qos = aicTaskInfo->qos;
    sqe->res6 = 0U;
    sqe->pc_addr_low = static_cast<uint32_t>(funcAddr);
    sqe->pcAddrHigh = static_cast<uint16_t>(funcAddr >> UINT32_BIT_NUM);
    sqe->res7 = 0U;

    UpdateQosCfgInAicoreSqe(sqe, taskInfo);

    const uint64_t addr = RtPtrToValue(aicTaskInfo->comm.args);
    sqe->paramAddrLow = static_cast<uint32_t>(addr);
    sqe->param_addr_high = static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
    if (unlikely(minStackSize > 0)) {
        sqe->param_addr_high &= 0x000FFFFFU;
        const uint32_t stackLevel = static_cast<uint32_t>(stackSize / KERNEL_STACK_SIZE_16K - 2U);
        sqe->param_addr_high |= stackLevel << 20U;
    }
    if (IS_SUPPORT_CHIP_FEATURE(Runtime::Instance()->GetChipType(), RtOptionalFeatureType::RT_FEATURE_TASK_DAVINCI_WITH_SCHEM_MODE)) {
        sqe->res8[0U] = aicTaskInfo->comm.argsSize;
    }

    if ((aicTaskInfo->comm.kernelFlag & RT_KERNEL_DUMPFLAG) != 0U) {
        if (stm->IsOverflowEnable()) {
            sqe->header.pre_p = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        }
        sqe->res8[1U] = sqe->res8[1U] | SQE_BIZ_FLAG_DATADUMP;
    }

    if (Runtime::Instance()->GetL2CacheProfFlag()) {
        sqe->header.post_p = RT_STARS_SQE_INT_DIR_TO_TSCPU;
        sqe->res8[1U] = sqe->res8[1U] | SQE_BIZ_FLAG_L2CACHE;
    }

    PrintSqe(command, "FFTSPlusAICore");

    return;
}

void ConstructAicAivSqeForDavinciTask(TaskInfo* taskInfo, rtStarsSqe_t *const command)
{
    AicTaskInfo *aicTaskInfo = &(taskInfo->u.aicTaskInfo);
    const uint8_t mixType = (aicTaskInfo->kernel != nullptr) ? aicTaskInfo->kernel->GetMixType() : 0U;
    if (mixType != NO_MIX) {
        ConstructFftsMixSqeForDavinciTask(taskInfo, command);
    } else {
        ConstructAICoreSqeForDavinciTask(taskInfo, command);
    }

    return;
}
}
}
