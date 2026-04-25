/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "operator_kernel_model_report_status.h"

#include <memory>
#include <vector>
#include "dynamic_sched.pb-c.h"
#include "aicpusd_status.h"
#include "aicpusd_drv_manager.h"
#include "aicpusd_model_execute.h"


namespace AicpuSchedule {
namespace {
const std::string KERNEL_MODEL_REPORT_STATUS = "modelReportStatus";
}  // namespace

int32_t OperatorKernelModelReportStatus::Compute(const AicpuTaskInfo &kernelTaskInfo, const RunContext &taskContext)
{
    const ReportStatusInfo * const bufInfo =
        PtrToPtr<void, ReportStatusInfo>(ValueToPtr(static_cast<uintptr_t>(kernelTaskInfo.paraBase)));
    if (bufInfo == nullptr) {
        aicpusd_err("ModelReportStatus kernelTaskInfo paramBase is null, modelId[%u], streamId[%u], taskId[%u]",
            taskContext.modelId, taskContext.streamId, kernelTaskInfo.taskID);
        return AICPU_SCHEDULE_ERROR_PARAMETER_NOT_VALID;
    }
    std::vector<QueueAttrs> inputQueues;
    // 1 means queue info memory is after ReportStatusInfo memory
    const QueueAttrs *queuePtr = reinterpret_cast<const QueueAttrs *>(bufInfo + 1);
    for (uint32_t idx = 0U; idx < bufInfo->inputNum; idx++) {
        inputQueues.emplace_back(*queuePtr);
        queuePtr++;
    }
    const auto ret = ModelReportStatus(bufInfo->modelUuid, bufInfo->statusOutputQueue, inputQueues, taskContext);
    return ret;
}

int32_t OperatorKernelModelReportStatus::ModelReportStatus(const uint32_t modelUuid, const QueueAttrs &schedOutputQueue,
                                                           const std::vector<QueueAttrs> &inputQueues,
                                                           const RunContext &taskContext) const
{
    AicpuModel *const model = AicpuModelManager::GetInstance().GetModel(taskContext.modelId);
    if (model == nullptr) {
        aicpusd_err("cannot get model by modelId:[%u]!", taskContext.modelId);
        return AICPU_SCHEDULE_ERROR_INNER_ERROR;
    }
    uint32_t &inputConsumeNum = model->GetInputConsumeNumRef();
    inputConsumeNum++;
    // construct SubmodelStatus protobuf-c object
    const auto deviceId = AicpuDrvManager::GetInstance().GetDeviceId();
    Aicpu__DynamciSched__SubmodelStatus submodelStatus;
    aicpu__dynamci_sched__submodel_status__init(&submodelStatus);
    submodelStatus.model_uuid = modelUuid;

    // Storage backing the repeated queue_statuses array; protobuf-c uses
    // `T**` for repeated sub-messages with caller-managed lifetime.
    std::vector<std::unique_ptr<Aicpu__DynamciSched__QueueStatus>> qsPool;
    std::vector<std::unique_ptr<Aicpu__DynamciSched__QueueAttrs>> qaPool;
    std::vector<Aicpu__DynamciSched__QueueStatus *> qsPtrs;
    qsPool.reserve(inputQueues.size());
    qaPool.reserve(inputQueues.size());
    qsPtrs.reserve(inputQueues.size());

    for (const auto &inputQueue : inputQueues) {
        const uint32_t inputQueueId = inputQueue.queueId;
        uint32_t queueDepth = UINT32_MAX;
        QueueInfo queueInfo;
        const auto drvRet = halQueueQueryInfo(deviceId, inputQueueId, &queueInfo);
        if (drvRet != DRV_ERROR_NONE) {
            aicpusd_info("query queue info not success, queue id[%u], device id[%u], ret[%d].",
                inputQueueId, deviceId, drvRet);
        } else {
            queueDepth = static_cast<size_t>(queueInfo.size);
        }
        auto qs = std::make_unique<Aicpu__DynamciSched__QueueStatus>();
        aicpu__dynamci_sched__queue_status__init(qs.get());
        auto qa = std::make_unique<Aicpu__DynamciSched__QueueAttrs>();
        aicpu__dynamci_sched__queue_attrs__init(qa.get());
        qs->queue_depth = queueDepth;
        qs->input_consume_num = inputConsumeNum;
        qa->queue_id = inputQueueId;
        qa->device_type = inputQueue.deviceType;
        qa->device_id = inputQueue.deviceId;
        qa->logic_id = inputQueue.logicId;
        qs->queue_attrs = qa.get();
        qsPtrs.push_back(qs.get());
        qsPool.push_back(std::move(qs));
        qaPool.push_back(std::move(qa));
    }
    submodelStatus.n_queue_statuses = qsPtrs.size();
    submodelStatus.queue_statuses = qsPtrs.data();

    // enqueue
    const size_t reqSize = aicpu__dynamci_sched__submodel_status__get_packed_size(&submodelStatus);
    const FillFunc fillFunc = [&submodelStatus](void *const buffer, const size_t size) {
        const size_t packed = aicpu__dynamci_sched__submodel_status__pack(
            &submodelStatus, static_cast<uint8_t *>(buffer));
        if (packed == size) {
            return AICPU_SCHEDULE_OK;
        }
        aicpusd_err("protobuf-c pack size mismatch, expected=%zu, actual=%zu.", size, packed);
        return AICPU_SCHEDULE_ERROR_INNER_ERROR;
    };
    const int32_t ret = EnqueueStatus(deviceId, schedOutputQueue.queueId, reqSize, fillFunc);
    if (ret == AICPU_SCHEDULE_OK) {
        inputConsumeNum = 0U;
    } else if (ret != AICPU_SCHEDULE_ERROR_QUEUE_FULL) {
        aicpusd_err("enqueue failed, deviceId[%u], queueId[%u], ret[%d].",
            deviceId, schedOutputQueue.queueId, ret);
        return ret;
    }
    aicpusd_info("Dynamic sched report status, ret[%d], model_uuid[%u], queue_statuses_count[%zu], "
                 "deviceId[%u], queueId[%u]",
        ret, submodelStatus.model_uuid, submodelStatus.n_queue_statuses, deviceId, schedOutputQueue.queueId);
    return AICPU_SCHEDULE_OK;
}

int32_t OperatorKernelModelReportStatus::EnqueueStatus(const uint32_t deviceId, const uint32_t queueId,
                                                       const size_t reqSize, const FillFunc &fillFunc) const
{
    // alloc mbuf
    Mbuf *mbuf = nullptr;
    auto drvRet = halMbufAlloc(reqSize, &mbuf);
    if (drvRet != DRV_ERROR_NONE) {
        aicpusd_err("halMbufAlloc failed, drvRet=%d, dataSize=%lu.", drvRet, reqSize);
        return AICPU_SCHEDULE_ERROR_DRV_ERR;
    }
    auto mbufDeleter = [](Mbuf *buf) { (void)halMbufFree(buf); };
    std::unique_ptr<Mbuf, decltype(mbufDeleter)> mbufGuard(mbuf, mbufDeleter);
    drvRet = halMbufSetDataLen(mbuf, reqSize);
    if (drvRet != DRV_ERROR_NONE) {
        aicpusd_err("halMbufSetDataLen failed, drvRet=%d, dataSize=%lu.", drvRet, reqSize);
        return AICPU_SCHEDULE_ERROR_DRV_ERR;
    }
    // write mbuf data
    void *buffAddr = nullptr;
    drvRet = halMbufGetBuffAddr(mbuf, &buffAddr);
    if (drvRet != DRV_ERROR_NONE || buffAddr == nullptr) {
        aicpusd_err("Failed to get buff addr, ret[%d].", drvRet);
        return AICPU_SCHEDULE_ERROR_DRV_ERR;
    }
    const auto ret = fillFunc(buffAddr, reqSize);
    if (ret != AICPU_SCHEDULE_OK) {
        aicpusd_err("Failed to fill mbuf data, ret[%d].", ret);
        return ret;
    }
    // enqueue
    drvRet = halQueueEnQueue(deviceId, queueId, mbuf);
    if (drvRet == DRV_ERROR_QUEUE_FULL) {
        aicpusd_debug("Queue[%u] is full.", queueId);
        return AICPU_SCHEDULE_ERROR_QUEUE_FULL;
    } else if (drvRet != DRV_ERROR_NONE) {
        aicpusd_err("Failed to enqueue, queueId[%u], ret[%d].", queueId, drvRet);
        return AICPU_SCHEDULE_ERROR_DRV_ERR;
    }
    (void)mbufGuard.release();
    return AICPU_SCHEDULE_OK;
}


REGISTER_OPERATOR_KERNEL(KERNEL_MODEL_REPORT_STATUS, OperatorKernelModelReportStatus);
}  // namespace AicpuSchedule