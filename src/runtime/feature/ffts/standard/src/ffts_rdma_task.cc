#include "stream.hpp"
#include "runtime.hpp"
#include "stars_cond_isa_helper.hpp"
#include "context.hpp"
#include "rdma_task.h"
#include "thread_local_container.hpp"
#include "inner_thread_local.hpp"
#include "notify.hpp"

namespace cce {
namespace runtime {
void GetRdmaTaskInfoFromFftsPlusTask(const rtFftsPlusTaskInfo_t *const fftsPlusTaskInfo, const void *deviceDescAlignBuf,
    std::vector<uint64_t> &rdmaPiValueDeviceAddrVec)
{
    if (fftsPlusTaskInfo->descAddrType != RT_FFTS_PLUS_CTX_DESC_ADDR_TYPE_HOST) {
        RT_LOG(RT_LOG_INFO, "fftsPlusTaskInfo->descAddrType is %zu", fftsPlusTaskInfo->descAddrType);
        return;
    }

    if (fftsPlusTaskInfo->descBufLen % CONTEXT_ALIGN_LEN != 0) {
        RT_LOG(RT_LOG_ERROR,
            "descBufLen is not aligned to CONTEXT_ALIGN_LEN, descBufLen=%zu",
            fftsPlusTaskInfo->descBufLen);
        return;
    }

    const size_t contextNum = fftsPlusTaskInfo->descBufLen / CONTEXT_ALIGN_LEN;
    const uint8_t *hostTotalContextAddr = static_cast<const uint8_t *>((fftsPlusTaskInfo->descBuf));
    const uint64_t deviceTotalContextAddr = RtPtrToValue<const void *>(deviceDescAlignBuf);
    for (size_t i = 0; i < contextNum; i++) {
        const uint64_t contextOffset = i * CONTEXT_ALIGN_LEN;
        const uint16_t contextType = *(RtPtrToPtr<const uint16_t *>((hostTotalContextAddr + contextOffset)));
        if (contextType == static_cast<uint16_t>(RT_CTX_TYPE_WRITE_VALUE_RDMA)) {
            constexpr size_t offset = offsetof(rtFftsPlusWriteValueCtx_t, writeValue);
            const uint64_t piValueOffset = contextOffset + offset;
            RT_LOG(RT_LOG_DEBUG, "rdma offset=%zu, piValueOffset=%lu.", offset, piValueOffset);
            rdmaPiValueDeviceAddrVec.push_back(deviceTotalContextAddr + piValueOffset);
        }
    }
}

rtError_t SubmitRdmaPiValueModifyTask(
    Stream *const stm, const rtFftsPlusTaskInfo_t *const fftsPlusTaskInfo, const void *deviceDescAlignBuf)
{
    std::vector<uint64_t> rdmaPiValueDeviceAddrVec;
    GetRdmaTaskInfoFromFftsPlusTask(fftsPlusTaskInfo, deviceDescAlignBuf, rdmaPiValueDeviceAddrVec);

    if (rdmaPiValueDeviceAddrVec.size() > 0) {
        RT_LOG(RT_LOG_INFO, "rdma sub context size=%zu.", rdmaPiValueDeviceAddrVec.size());
        TaskInfo submitTask = {};
        rtError_t error = RT_ERROR_NONE;
        TaskInfo *tsk = stm->AllocTask(&submitTask, TS_TASK_TYPE_RDMA_PI_VALUE_MODIFY, error);
        COND_RETURN_ERROR_MSG_INNER(
            tsk == nullptr, error, "Failed to alloc task, stream_id=%d, retCode=%#x.", stm->Id_(), static_cast<uint32_t>(error));

        Device *const dev = stm->Device_();
        error = RdmaPiValueModifyTaskInit(tsk, rdmaPiValueDeviceAddrVec);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "task init failed, stream_id=%d, retCode=%#x.", stm->Id_(), error);
            (void)dev->GetTaskFactory()->Recycle(tsk);
            return error;
        }

        Stream *captureStm = stm->GetCaptureStream();
        CaptureModel *captureMdl = dynamic_cast<CaptureModel *>(captureStm->Model_());
        COND_PROC_RETURN_ERROR(
            captureMdl == nullptr, RT_ERROR_MODEL_NULL, (void)dev->GetTaskFactory()->Recycle(tsk), "captureMdl is NULL");
        captureMdl->InsertRdmaPiValueModifyInfo(captureStm->Id_(), tsk->id);
        error = dev->SubmitTask(tsk);
        if (error != RT_ERROR_NONE) {
            RT_LOG(
                RT_LOG_ERROR, "submit rdma pi value modify task failed, stream_id=%d, retCode=%#x.", stm->Id_(), static_cast<uint32_t>(error));
            (void)dev->GetTaskFactory()->Recycle(tsk);
            return error;
        }
        GET_THREAD_TASKID_AND_STREAMID(tsk, stm->AllocTaskStreamId());
    }
    return RT_ERROR_NONE;
}
}
}
