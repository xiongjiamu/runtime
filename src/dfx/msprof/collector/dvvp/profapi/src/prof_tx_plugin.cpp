/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "prof_tx_plugin.h"
#include "errno/error_code.h"
#include "prof_acl_api.h"

using namespace analysis::dvvp::common::error;

namespace ProfAPI {
void ProfTxPlugin::ProftxApiInit(VOID_PTR handle)
{
    loadApi_.ProfLoadApiInit(handle);
}

VOID_PTR ProfTxPlugin::ProftxCreateStamp()
{
    if (proftxCreateStamp_ == nullptr) {
        proftxCreateStamp_ = loadApi_.LoadProfTxApi<decltype(proftxCreateStamp_)>("ProfAclCreateStamp");
        if (proftxCreateStamp_ == nullptr) {
            return nullptr;
        }
    }

    return proftxCreateStamp_();
}

void ProfTxPlugin::ProftxDestroyStamp(VOID_PTR stamp)
{
    if (proftxDestroyStamp_ == nullptr) {
        proftxDestroyStamp_ = loadApi_.LoadProfTxApi<decltype(proftxDestroyStamp_)>("ProfAclDestroyStamp");
        if (proftxDestroyStamp_ == nullptr) {
            return;
        }
    }

    proftxDestroyStamp_(stamp);
}

int32_t ProfTxPlugin::ProftxPush(VOID_PTR stamp)
{
    if (proftxPush_ == nullptr) {
        proftxPush_ = loadApi_.LoadProfTxApi<decltype(proftxPush_)>("ProfAclPush");
        if (proftxPush_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxPush_(stamp);
}

int32_t ProfTxPlugin::ProftxPop()
{
    if (proftxPop_ == nullptr) {
        proftxPop_ = loadApi_.LoadProfTxApi<decltype(proftxPop_)>("ProfAclPop");
        if (proftxPop_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxPop_();
}

int32_t ProfTxPlugin::ProftxRangeStart(VOID_PTR stamp, uint32_t *rangeId)
{
    if (proftxRangeStart_ == nullptr) {
        proftxRangeStart_ = loadApi_.LoadProfTxApi<decltype(proftxRangeStart_)>("ProfAclRangeStart");
        if (proftxRangeStart_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxRangeStart_(stamp, rangeId);
}

int32_t ProfTxPlugin::ProftxRangeStop(uint32_t rangeId)
{
    if (proftxRangeStop_ == nullptr) {
        proftxRangeStop_ = loadApi_.LoadProfTxApi<decltype(proftxRangeStop_)>("ProfAclRangeStop");
        if (proftxRangeStop_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxRangeStop_(rangeId);
}

int32_t ProfTxPlugin::ProftxSetStampTraceMessage(VOID_PTR stamp, const char *msg, uint32_t msgLen)
{
    if (proftxSetStampTraceMessage_ == nullptr) {
        proftxSetStampTraceMessage_ = loadApi_.LoadProfTxApi<decltype(proftxSetStampTraceMessage_)>(
            "ProfAclSetStampTraceMessage");
        if (proftxSetStampTraceMessage_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxSetStampTraceMessage_(stamp, msg, msgLen);
}

int32_t ProfTxPlugin::ProftxMark(VOID_PTR stamp)
{
    if (proftxMark_ == nullptr) {
        proftxMark_ = loadApi_.LoadProfTxApi<decltype(proftxMark_)>("ProfAclMark");
        if (proftxMark_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxMark_(stamp);
}

int32_t ProfTxPlugin::ProftxMarkEx(const char *msg, size_t msgLen, aclrtStream stream)
{
    if (proftxMarkEx_ == nullptr) {
        proftxMarkEx_ = loadApi_.LoadProfTxApi<decltype(proftxMarkEx_)>("ProfAclMarkEx");
        if (proftxMarkEx_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxMarkEx_(msg, msgLen, stream);
}

int32_t ProfTxPlugin::ProftxSetCategoryName(uint32_t category, const char *categoryName)
{
    if (proftxSetCategoryName_ == nullptr) {
        proftxSetCategoryName_ = loadApi_.LoadProfTxApi<decltype(proftxSetCategoryName_)>("ProfAclSetCategoryName");
        if (proftxSetCategoryName_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxSetCategoryName_(category, categoryName);
}

int32_t ProfTxPlugin::ProftxSetStampCategory(VOID_PTR stamp, uint32_t category)
{
    if (proftxSetStampCategory_ == nullptr) {
        proftxSetStampCategory_ = loadApi_.LoadProfTxApi<decltype(proftxSetStampCategory_)>("ProfAclSetStampCategory");
        if (proftxSetStampCategory_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxSetStampCategory_(stamp, category);
}

int32_t ProfTxPlugin::ProftxSetStampPayload(VOID_PTR stamp, const int32_t type, VOID_PTR value)
{
    if (proftxSetStampPayload_ == nullptr) {
        proftxSetStampPayload_ = loadApi_.LoadProfTxApi<decltype(proftxSetStampPayload_)>("ProfAclSetStampPayload");
        if (proftxSetStampPayload_ == nullptr) {
            return PROFILING_FAILED;
        }
    }

    return proftxSetStampPayload_(stamp, type, value);
}

int32_t ProfTxPlugin::ProftxRangePushEx(ACLPROF_EVENT_ATTR_PTR attr)
{
    if (attr->messageType != MESSAGE_TYPE_TENSOR_INFO) {
        return PROFILING_SUCCESS;
    }
    MSVP_MAKE_SHARED0(addInfo_, MsprofAdditionalInfo, return PROFILING_FAILED);
    addInfo_.level = MSPROF_REPORT_NODE_LEVEL;
    addInfo_.type = MSPROF_REPORT_NODE_TENSOR_INFO_TYPE;
    addInfo_.threadId = static_cast<uint32_t>(OsalGetTid());
    addInfo_.dataLen = static_cast<uint32_t>(calculateDataSize(attr));
    addInfo_.timeStamp = MsprofSysCycleTime();
    copyToData(&attr, addInfo_.data);
    return MsprofReportAdditionalInfo(0, static_cast<VOID_PTR>(const_cast<void *>(addInfo_)), 256);
}

int32_t ProfTxPlugin::ProftxRangePop(ACLPROF_EVENT_ATTR_PTR attr)
{
    
    return MsprofReportAdditionalInfo(0, static_cast<VOID_PTR>(const_cast<void *>(addInfo)), 256);
}

size_t calculateDataSize(const ACLPROF_EVENT_ATTR_PTR attr) {
    const aclprofTensorInfo* tensorInfo = attr->message.tensorInfo;
    size_t size = sizeof(tensorInfo->id) + sizeof(tensorInfo->tensorNum);
    for (uint32_t i = 0; i < tensorInfo->tensorNum; ++i) {
        size += sizeof(aclprofTensor);
    }
    return size;
}

void copyToData(const ACLPROF_EVENT_ATTR_PTR attr, uint8_t* data) {
    const aclprofTensorInfo* tensorInfo = attr->message.tensorInfo;
    errno_t err = memcpy_s(data, sizeof(tensorInfo->id), &tensorInfo->id, sizeof(tensorInfo->id));
    if (err != EOK) {
        MSPROF_LOGE("memcpy_s tensorInfo->id failed, result=%d.", err);
        return;
    }
    data += sizeof(tensorInfo->id);
    err = memcpy_s(data, sizeof(tensorInfo->tensorNum), &tensorInfo->tensorNum, sizeof(tensorInfo->tensorNum));
    if (err != EOK) {
        MSPROF_LOGE("memcpy_s tensorInfo->tensorNum failed, result=%d.", err);
        return;
    }
    data += sizeof(tensorInfo->tensorNum);
    for (uint32_t i = 0; i < tensorInfo->tensorNum; ++i) {
        aclprofTensor& tensor = tensorInfo->tensors[i];
        err = memcpy_s(data, sizeof(tensor->type), &tensor->type, sizeof(tensor->type));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s tensor->type failed, result=%d.", err);
            return;
        }
        data += sizeof(tensor->type);
        err = memcpy_s(data, sizeof(tensor->format), &tensor->format, sizeof(tensor->format));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s tensor->format failed, result=%d.", err);
            return;
        }
        data += sizeof(tensor->format);
        err = memcpy_s(data, sizeof(tensor->dataType), &tensor->dataType, sizeof(tensor->dataType));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s tensor->dataType failed, result=%d.", err);
            return;
        }
        data += sizeof(tensor->dataType);
        err = memcpy_s(data, sizeof(tensor->shapeDim), &tensor->shapeDim, sizeof(tensor->shapeDim));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s tensor->shapeDim failed, result=%d.", err);
            return;
        }
        data += sizeof(tensor->shapeDim);
        err = memcpy_s(data, sizeof(tensor->shape), &tensor->shape, sizeof(tensor->shape));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s tensor->shape failed, result=%d.", err);
            return;
        }
        data += sizeof(tensor->shape);
    }
}

void LoadProftxApiInit(VOID_PTR handle)
{
    ProfTxPlugin::GetProftxInstance().ProftxApiInit(handle);
}
}
