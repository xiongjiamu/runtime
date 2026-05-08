/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "shm_cq.hpp"
#include "task.hpp"
#include "runtime.hpp"

namespace cce {
namespace runtime {
ShmCq::ShmCq() : dev_{nullptr}, driver_{nullptr}, vSqReadonly_{false}, vSqId_{MAX_UINT32_NUM}, vCqId_{MAX_UINT32_NUM}, vSqBase_{nullptr},
    deviceId_{MAX_UINT32_NUM},  tsId_{MAX_UINT32_NUM}
{
    streamShmTaskId_ = new (std::nothrow) uint32_t[RT_MAX_STREAM_ID];
    if (streamShmTaskId_ != nullptr) {
        (void)memset_s(streamShmTaskId_, sizeof(uint32_t) * RT_MAX_STREAM_ID, 0xFF, sizeof(uint32_t) * RT_MAX_STREAM_ID);
    }
}

ShmCq::~ShmCq() noexcept
{
    if (vSqBase_ != nullptr) {
        (void)driver_->VirtualCqFree(dev_->Id_(), tsId_, vSqId_, vCqId_);
        vSqBase_ = nullptr;
    }
    DELETE_A(streamShmTaskId_);
}

rtError_t ShmCq::Init(Device * dev)
{
    if (dev_ != nullptr) {
        RT_LOG(RT_LOG_INFO, "ShmCq is read only, no need init");
        return RT_ERROR_NONE;
    }

    // [ENGINE_ERROR_RECTIFICATION] 用户错误：dev为nullptr（空指针检查）
    // 原代码使用：NULL_PTR_RETURN_MSG_OUTER (需要确认是否上报结构化错误)
    // 应改为：使用REPORT_INPUT_ERROR上报用户错误（空指针）
    // 错误码：ErrorCode::EE1004 (空指针+函数失败)
    // Arglist匹配：func, param
    // 语法检查：
    // - 整改示例："%s failed because %s cannot be a NULL pointer."
    // 整改示例：
    // REPORT_INPUT_ERROR("EE1004", "%s failed because %s cannot be a NULL pointer.", __func__, "dev");
    // return RT_ERROR_INVALID_VALUE;
    // zxx NULL_PTR_RETURN_MSG_OUTER是专门上报空指针的msg

    NULL_PTR_RETURN_MSG_OUTER(dev, RT_ERROR_INVALID_VALUE);
    // [ENGINE_ERROR_RECTIFICATION] 用户错误：dev->Driver_()为nullptr（空指针检查）
    // 原代码使用：NULL_PTR_RETURN_MSG_OUTER (需要确认是否上报结构化错误)
    // 应改为：使用REPORT_INPUT_ERROR上报用户错误（空指针）
    // 错误码：ErrorCode::EE1004 (空指针+函数失败)
    // Arglist匹配：func, param
    // 语法检查：
    // - 整改示例："%s failed because %s cannot be a NULL pointer."
    // 整改示例：
    // REPORT_INPUT_ERROR("EE1004", "%s failed because %s cannot be a NULL pointer.", __func__, "driver");
    // return RT_ERROR_INVALID_VALUE;
    // zxx 属于防御性编程
    NULL_PTR_RETURN_MSG_OUTER(dev->Driver_(), RT_ERROR_INVALID_VALUE);
    driver_ = dev->Driver_();
    deviceId_ = dev->Id_();
    tsId_ = dev->DevGetTsId();

    const rtError_t error = driver_->VirtualCqAllocate(deviceId_, tsId_, vSqId_, vCqId_, vSqBase_, vSqReadonly_);
    if (error == RT_ERROR_DRV_INPUT) {
        RT_LOG(RT_LOG_INFO, "Not support virtual cq, retCode=%#x, deviceId=%u.",
               static_cast<uint32_t>(error), deviceId_);
        return error;
    }
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：驱动接口VirtualCqAllocate调用失败
    // 原代码使用：ERROR_RETURN_MSG_INNER (上报内部错误，正确)
    // 错误码：内部错误（驱动接口失败属于内部错误）
    // 语法检查：
    // - 当前消息："Failed to allocate virtual cq, retCode=%#x, deviceId=%u." 正确，符合"Failed to"句式
    // 注意：驱动接口报错应使用内部错误码，ERROR_RETURN_MSG_INNER已正确使用
    // 建议：可使用自定义内部错误码（如EE9001），但当前实现已符合规范
    // zxx 接受
    ERROR_RETURN_MSG_INNER(error, "Failed to allocate virtual cq, retCode=%#x, deviceId=%u.",
        static_cast<uint32_t>(error), deviceId_);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：vSqBase_为nullptr（驱动返回指针为空）
    // 原代码使用：COND_RETURN_ERROR_MSG_CALL (需要确认是否上报结构化错误)
    // 错误码：内部错误（驱动返回的指针为空属于内部错误）
    // 语法检查：
    // - 当前消息："Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u." 正确，符合"Failed to"句式
    // 建议：使用REPORT_INNER_ERROR上报内部错误，或使用自定义内部错误码（如EE9003）
    // 整改示例：
    // REPORT_INNER_ERROR("EE9003", "Failed to allocate virtual cq. Reason: driver returned null pointer for vSqBase, deviceId=%u.", dev->Id_());
    // return RT_ERROR_INVALID_VALUE;
    // zxx 待分析
    COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, (vSqBase_ == nullptr), RT_ERROR_INVALID_VALUE,
        "Failed to allocate virtual cq, deviceId=%u, vSqReadonly=%u.", dev->Id_(), vSqReadonly_);
    dev_ = dev;

    return RT_ERROR_NONE;
}

rtError_t ShmCq::InitCqShm(const uint32_t streamId)
{
    // if vsq is read only, no need init.
    if (vSqReadonly_) {
        RT_LOG(RT_LOG_INFO, "device_id=%u vsq is read only, no need init, stream_id=%u", dev_->Id_(), streamId);
        return RT_ERROR_NONE;
    }

    // [ENGINE_ERROR_RECTIFICATION] 内部错误：streamShmTaskId_为nullptr（防御性编程）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (仅日志，不上报结构化错误)
    // 错误类型：防御性编程判断
    // 分析：
    // - streamShmTaskId_是ShmCq对象成员，在构造函数中初始化
    // - 若为nullptr，说明构造失败，理论上不应出现（防御性编程）
    // - 根据skill规范：防御性编程场景不需要上报结构化错误，只需打印日志
    // 建议：保持当前实现（仅日志），使用RT_LOG_ERROR而非ERROR_RETURN_MSG_INNER
    // 整改示例：
    // if (streamShmTaskId_ == nullptr) {
    //     RT_LOG_ERROR("Failed to init cq shm. Reason: internal allocation failed for streamShmTaskId.");
    //     return RT_ERROR_DRV_MALLOC_FAIL;
    // }
    // zxx 接受
    COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!");

    // [ENGINE_ERROR_RECTIFICATION] 内部错误：vSqBase_为nullptr（防御性编程）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (仅日志，不上报结构化错误)
    // 错误类型：防御性编程判断
    // 分析：
    // - vSqBase_在Init()中由驱动分配并验证，理论上不应为空（防御性编程）
    // - 根据skill规范：防御性编程场景不需要上报结构化错误，只需打印日志
    // 建议：保持当前实现（仅日志），使用RT_LOG_ERROR而非COND_RETURN_ERROR_MSG_INNER
    // 整改示例：
    // if (vSqBase_ == nullptr) {
    //     RT_LOG_ERROR("Failed to init cq shm. Reason: virtual SQ address is null.");
    //     return RT_ERROR_DRV_PTRNULL;
    // }
    // zxx接受
    COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
                                "Query cq shm failed, virtual SQ address is NULL.");
    // [ENGINE_ERROR_RECTIFICATION] 用户错误：streamId参数非法（参数范围检查）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (需要改为用户错误上报)
    // 应改为：使用REPORT_INPUT_ERROR上报用户错误（参数非法+期望值）
    // 错误码：ErrorCode::EE1003 (参数非法+期望值)
    // Arglist匹配：func, value, param, expect
    // 语法检查：
    // - 当前消息："Query cq shm failed, stream id is too large, stream_id=%u"
    //   问题1: 缺少期望值说明
    //   问题2: 缺少函数名上下文
    // - 整改示例："InitCqShm failed because value %u for parameter streamId is invalid. Expected value: [0, %u)."
    // 整改示例：
    // if (streamId >= RT_MAX_STREAM_ID) {
    //     REPORT_INPUT_ERROR("EE1003", "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    //         __func__, std::to_string(streamId).c_str(), "streamId", "[0, " + std::to_string(RT_MAX_STREAM_ID) + ")");
    //     return RT_ERROR_INVALID_VALUE;
    // }
    // zxx 待分析
    COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
                                "Query cq shm failed, stream id is too large, stream_id=%u", streamId);

    uint8_t * const shmAddr = vSqBase_ + (streamId * sizeof(rtShmQuery_t));
    volatile rtShmQuery_t * const shareMemory = RtPtrToPtr<volatile rtShmQuery_t *>(shmAddr);
    shareMemory->taskId = 0U;
    shareMemory->firstErrorCode = 0U;
    shareMemory->taskId1 = 0U;
    shareMemory->lastErrorCode = 0U;
    shareMemory->taskId2 = 0U;
    shareMemory->payLoad = 0U;
    shareMemory->payLoad2 = 0U;
    shareMemory->valid = 0U;

    RT_LOG(RT_LOG_DEBUG, "Init cq shm success, device_id=%u, ts_id=%u, stream_id=%u, task_id=%u, first_error_code=%u, "
           "task_id1=%u, last_error_code=%u, task_id2=%u", dev_->Id_(), tsId_, streamId, shareMemory->taskId,
           shareMemory->firstErrorCode, shareMemory->taskId1, shareMemory->lastErrorCode, shareMemory->taskId2);

    streamShmTaskId_[streamId] = MAX_UINT32_NUM;       // Add for record repeats shareMemoryInfo
    return RT_ERROR_NONE;
}

rtError_t ShmCq::QueryLatestTaskId(const uint32_t streamId, uint32_t &taskId) const
{
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：vSqBase_为nullptr（防御性编程）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (仅日志，不上报结构化错误)
    // 错误类型：防御性编程判断
    // 分析：
    // - vSqBase_在Init()中由驱动分配并验证，理论上不应为空（防御性编程）
    // - 根据skill规范：防御性编程场景不需要上报结构化错误，只需打印日志
    // 建议：保持当前实现（仅日志），使用RT_LOG_ERROR而非COND_RETURN_ERROR_MSG_INNER
    // 整改示例：
    // if (vSqBase_ == nullptr) {
    //     RT_LOG_ERROR("Failed to query cq shm. Reason: virtual SQ address is null.");
    //     return RT_ERROR_DRV_PTRNULL;
    // }
    // zxx 接受
    COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
                                "Query cq shm failed, virtual SQ address is NULL.");

    // [ENGINE_ERROR_RECTIFICATION] 用户错误：streamId参数非法（参数范围检查）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (需要改为用户错误上报)
    // 应改为：使用REPORT_INPUT_ERROR上报用户错误（参数非法+期望值）
    // 错误码：ErrorCode::EE1003 (参数非法+期望值)
    // Arglist匹配：func, value, param, expect
    // 语法检查：
    // - 当前消息："Query cq shm failed, stream id is too large, stream_id=%u"
    //   问题1: 缺少期望值说明
    //   问题2: 缺少函数名上下文
    // - 整改示例："QueryLatestTaskId failed because value %u for parameter streamId is invalid. Expected value: [0, %u)."
    // 整改示例：
    // if (streamId >= RT_MAX_STREAM_ID) {
    //     REPORT_INPUT_ERROR("EE1003", "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    //         __func__, std::to_string(streamId).c_str(), "streamId", "[0, " + std::to_string(RT_MAX_STREAM_ID) + ")");
    //     return RT_ERROR_INVALID_VALUE;
    // }
    // zxx 待分析
    COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
                                "Query cq shm failed, stream id is too large, stream_id=%u", streamId);

    uint8_t * const shmAddr = vSqBase_ + (streamId * sizeof(rtShmQuery_t));
    volatile rtShmQuery_t * const shmQuery = RtPtrToPtr<volatile rtShmQuery_t *>(shmAddr);
    taskId = shmQuery->taskId;
    if (shmQuery->valid != SQ_SHARE_MEMORY_VALID) {
        taskId = UINT32_MAX;
    } else {
        taskId = shmQuery->taskId;
    }

    RT_LOG(RT_LOG_DEBUG, "Query cq shm success, task_id=%u", taskId);
    return RT_ERROR_NONE;
}

uint32_t ShmCq::GetTaskIdFromStreamShmTaskId(const uint32_t streamId) const
{
    if (streamId >= RT_MAX_STREAM_ID) {
        return MAX_UINT32_NUM;
    } else {
        return streamShmTaskId_[streamId];
    }
}

TIMESTAMP_EXTERN(QueryCqShmData);
rtError_t ShmCq::QueryCqShm(const uint32_t streamId, rtShmQuery_t &shareMemInfo)
{
    TIMESTAMP_BEGIN(QueryCqShmData);
    // [ENGINE_ERROR_RECTIFICATION] 内部错误：vSqBase_为nullptr（防御性编程）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (仅日志，不上报结构化错误)
    // 错误类型：防御性编程判断
    // 分析：
    // - vSqBase_在Init()中由驱动分配并验证，理论上不应为空（防御性编程）
    // - 根据skill规范：防御性编程场景不需要上报结构化错误，只需打印日志
    // 建议：保持当前实现（仅日志），使用RT_LOG_ERROR而非COND_RETURN_ERROR_MSG_INNER
    // 整改示例：
    // if (vSqBase_ == nullptr) {
    //     RT_LOG_ERROR("Failed to query cq shm. Reason: virtual SQ address is null.");
    //     return RT_ERROR_DRV_PTRNULL;
    // }
    // zxx 接受
    COND_RETURN_ERROR_MSG_INNER(vSqBase_ == nullptr, RT_ERROR_DRV_PTRNULL,
                                "Query cq shm failed, virtual SQ address is NULL.");
    // [ENGINE_ERROR_RECTIFICATION] 用户错误：streamId参数非法（参数范围检查）
    // 原代码使用：COND_RETURN_ERROR_MSG_INNER (需要改为用户错误上报)
    // 应改为：使用REPORT_INPUT_ERROR上报用户错误（参数非法+期望值）
    // 错误码：ErrorCode::EE1003 (参数非法+期望值)
    // Arglist匹配：func, value, param, expect
    // 语法检查：
    // - 当前消息："Query cq shm failed, stream id is too large, stream_id=%u"
    //   问题1: 缺少期望值说明
    //   问题2: 缺少函数名上下文
    // - 整改示例："QueryCqShm failed because value %u for parameter streamId is invalid. Expected value: [0, %u)."
    // 整改示例：
    // if (streamId >= RT_MAX_STREAM_ID) {
    //     REPORT_INPUT_ERROR("EE1003", "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    //         __func__, std::to_string(streamId).c_str(), "streamId", "[0, " + std::to_string(RT_MAX_STREAM_ID) + ")");
    //     return RT_ERROR_INVALID_VALUE;
    // }
    // zxx 待分析
    COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
                                "Query cq shm failed, stream id is too large, stream_id=%u", streamId);

    uint8_t * const shmAddr = vSqBase_ + (streamId * sizeof(rtShmQuery_t));
    rtShmQuery_t * const shmQuery = RtPtrToPtr<rtShmQuery_t *>(shmAddr);
    // 按照标准函数格式
    (void)memcpy_s(&shareMemInfo, sizeof(rtShmQuery_t), shmQuery, sizeof(rtShmQuery_t));

    if (streamShmTaskId_[streamId] != shareMemInfo.taskId) {
        streamShmTaskId_[streamId] = shareMemInfo.taskId;
        RT_LOG(RT_LOG_DEBUG, "Query cq shm success, device_id=%u, ts_id=%u, stream_id=%u, task_id=%u, "
            "first_error_code=%u, task_id1=%u, last_error_code=%u, task_id2=%u, pay_load=%u,pay_load2=%u, valid=%#x",
            deviceId_, tsId_, streamId, shareMemInfo.taskId, shareMemInfo.firstErrorCode, shareMemInfo.taskId1,
            shareMemInfo.lastErrorCode, shareMemInfo.taskId2, shareMemInfo.payLoad, shareMemInfo.payLoad2,
            shareMemInfo.valid);
    }
    TIMESTAMP_END(QueryCqShmData);
    return RT_ERROR_NONE;
}
}  // namespace runtime
}  // namespace cce