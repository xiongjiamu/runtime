/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mockcpp/mockcpp.hpp"
#include "gtest/gtest.h"
#include "msprof_dlog.h"
#include "prof_tx_plugin.h"
#include "prof_runtime_plugin.h"
#include "errno/error_code.h"
#include "mmpa_api.h"
#include "acl/acl_base.h"
#include "runtime/base.h"

using namespace analysis::dvvp::common::error;
using namespace ProfAPI;
class PROF_TX_UTTEST : public testing::Test {
protected:
    virtual void SetUp() {
        MOCKER(dlopen).stubs().will(invoke(mmDlopen));
        MOCKER(dlsym).stubs().will(invoke(mmDlsym));
        MOCKER(dlclose).stubs().will(invoke(mmDlclose));
        MOCKER(dlerror).stubs().will(invoke(mmDlerror));
    }
    virtual void TearDown() {
        GlobalMockObject::verify();
    }
};

TEST_F(PROF_TX_UTTEST, PROF_ACLPOP)
{
    ProfTxPlugin::GetProftxInstance().ProftxApiInit((void*)0x1); 
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxPop());
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLRANGESTART)
{
    uint32_t rangeId;
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxRangeStart(nullptr, &rangeId));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLRANGESTOP)
{
    uint32_t rangeId;
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxRangeStop(rangeId));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLSETSTAMPTRACEMESSAGE)
{
    const char *message = "hello";
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxSetStampTraceMessage(nullptr, message, 6));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLMARK)
{
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxMark(nullptr));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLSETCATEGORYNAME)
{
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxSetCategoryName(0, nullptr));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLSETSTAMPCATEGORY)
{
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxSetStampCategory(nullptr, 0));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLSETSTAMPPAYLOAD)
{
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxSetStampPayload(nullptr, 0, nullptr));
}

TEST_F(PROF_TX_UTTEST, PROF_PROFACLCREATESTAMP)
{
    EXPECT_EQ(nullptr, ProfTxPlugin::GetProftxInstance().ProftxCreateStamp());
}

int gFuncRunFlage = 0;
TEST_F(PROF_TX_UTTEST, PROF_ACLPUSH)
{
    EXPECT_EQ(PROFILING_FAILED, ProfTxPlugin::GetProftxInstance().ProftxPush(nullptr));
}

void Fake_ProfAclDestroyStamp(void *)
{
    gFuncRunFlage = 2;
}
TEST_F(PROF_TX_UTTEST, PROF_ProfAclDestroyStamp)
{
    GlobalMockObject::verify();
    MOCKER(dlsym)
    .stubs()
    .will(returnValue((void *)&Fake_ProfAclDestroyStamp));
    ProfTxPlugin::GetProftxInstance().ProftxDestroyStamp(nullptr);
    EXPECT_EQ(2, gFuncRunFlage);
}

rtError_t rtProfilerTraceExStub2(uint64_t indexId, uint64_t modelId, uint16_t tagId, rtStream_t stm)
{
    (void)indexId;
    (void)modelId;
    (void)tagId;
    (void)stm;
    return -1;
}

TEST_F(PROF_TX_UTTEST, RuntimePluginBase)
{
    std::shared_ptr<ProfRuntimePlugin> plugin;
    plugin = std::make_shared<ProfRuntimePlugin>();
    // Failed to get api stub[rtProfilerTraceEx] func
    EXPECT_EQ(PROFILING_SUCCESS, plugin->RuntimeApiInit());
    EXPECT_EQ(PROFILING_FAILED, plugin->ProfMarkEx(0, 0, 0, nullptr));
    MOCKER(&ProfRuntimePlugin::GetPluginApiFunc)
        .stubs()
        .will(returnValue((void *)&rtProfilerTraceExStub2));
    EXPECT_EQ(PROFILING_FAILED, plugin->ProfMarkEx(0, 0, 0, nullptr));
    plugin->runtimeLibHandle_ = nullptr;
    plugin->runtimeApiInfoMap_.clear();
}

int32_t ProfTxPlugin::CopyTensorData(const aclprofTensorInfo* tensorInfo, uint8_t* dest, uint64_t& destOffset, size_t maxCopySize)
{
    for (size_t i = 0; i < tensorInfo->tensorNum && i < MAX_TENSOR_NUM; ++i) {
        aclprofTensor& tensor = tensorInfo->tensors[i];
        MsrofTensorData msTensor;
        msTensor.tensorType = tensor.type;
        msTensor.format = tensor.format;
        msTensor.dataType = tensor.dataType;
        for (size_t j = 0; j < tensor.shapeDim && j < MSPROF_GE_TENSOR_DATA_SHAPE_LEN; ++j) {
            msTensor.shape[j] = tensor.shape[j];
        }
        for (size_t k = tensor.shapeDim; k < MSPROF_GE_TENSOR_DATA_SHAPE_LEN; ++k) {
            msTensor.shape[k] = 0;
        }
        errno_t err = memcpy_s(dest + destOffset, maxCopySize - destOffset, &msTensor, sizeof(MsrofTensorData));
        if (err != EOK) {
            MSPROF_LOGE("memcpy_s msTensor failed, result=%d.", err);
            return PROFILING_FAILED;
        }
        destOffset += sizeof(MsrofTensorData);
    }
    return PROFILING_SUCCESS;
}

int32_t ProfTxPlugin::ReportAdditionalInfo(const aclprofTensorInfo* tensorInfo, 
                                            uint64_t timeStampPush, uint64_t timeStampPop)
{
    MsprofAdditionalInfo addInfo;
    addInfo.level = MSPROF_REPORT_NODE_LEVEL;
    addInfo.type = MSPROF_REPORT_NODE_TENSOR_INFO_TYPE;
    addInfo.threadId = static_cast<uint32_t>(OsalGetTid());
    addInfo.dataLen = sizeof(tensorInfo->opNameId) + sizeof(tensorInfo->tensorNum) + 
                      (sizeof(aclprofTensor) * tensorInfo->tensorNum);
    addInfo.timeStamp = (timeStampPush >> 1) + (timeStampPop >> 1) + ((timeStampPush & 1) & (timeStampPop & 1));
    uint8_t *dest = static_cast<uint8_t *>(addInfo.data);
    uint64_t destOffset = 0;
    errno_t err = memcpy_s(dest + destOffset, sizeof(tensorInfo->opNameId), 
                           &tensorInfo->opNameId, sizeof(tensorInfo->opNameId));
    if (err != EOK) {
        MSPROF_LOGE("memcpy_s tensorInfo->opNameId failed, result=%d.", err);
        return PROFILING_FAILED;
    }
    destOffset += sizeof(tensorInfo->opNameId);
    err = memcpy_s(dest + destOffset, sizeof(tensorInfo->tensorNum), &tensorInfo->tensorNum, sizeof(tensorInfo->tensorNum));
    if (err != EOK) {
        MSPROF_LOGE("memcpy_s tensorInfo->tensorNum failed, result=%d.", err);
        return PROFILING_FAILED;
    }
    destOffset += sizeof(tensorInfo->tensorNum);
    int32_t ret = CopyTensorData(tensorInfo, dest, destOffset, sizeof(addInfo.data));
    if (ret != PROFILING_SUCCESS) {
        return ret;
    }
    MSPROF_LOGI("Execute ReportAdditionalInfo successfully, report data to msprof.");
    return MsprofReportAdditionalInfo(0, (void *)(&addInfo), sizeof(MsprofAdditionalInfo));
}

int32_t ProfTxPlugin::ReportCacheOpInfo2RT(const aclprofTensorInfo* tensorInfo)
{
    CacheOpInfoBasic cacheOpInfoBasic;
    size_t infoSize = sizeof(CacheOpInfoBasic) + (sizeof(MsrofTensorData) * tensorInfo->tensorNum);
    void *infoPtr = Utils::ProfMalloc(infoSize);
    if (infoPtr == nullptr) {
        MSPROF_LOGE("malloc CacheOpInfoBasic failed");
        return PROFILING_FAILED;
    }
    uint8_t *dest = static_cast<uint8_t *>(infoPtr);
    uint64_t destOffset = 0;
    cacheOpInfoBasic.taskType = tensorInfo->kernelType;
    cacheOpInfoBasic.blockdim = tensorInfo->blockNums;
    cacheOpInfoBasic.nodeId = tensorInfo->opNameId;
    cacheOpInfoBasic.opType = tensorInfo->opTypeId;
    cacheOpInfoBasic.tensorNum = tensorInfo->tensorNum;
    errno_t err = memcpy_s(dest + destOffset, infoSize - destOffset, &cacheOpInfoBasic, sizeof(cacheOpInfoBasic));
    if (err != EOK) {
        void *freeInfoPtr = static_cast<void *>(infoPtr);
        Utils::ProfFree(freeInfoPtr);
        MSPROF_LOGE("memcpy_s cacheOpInfoBasic failed, result=%d.", err);
        return PROFILING_FAILED;
    }
    destOffset += sizeof(CacheOpInfoBasic);
    int32_t ret = CopyTensorData(tensorInfo, dest, destOffset, infoSize);
    if (ret != PROFILING_SUCCESS) {
        void *freeInfoPtr = static_cast<void *>(infoPtr);
        Utils::ProfFree(freeInfoPtr);
        return ret;
    }
    ret = ProfAPI::ProfRuntimePlugin::instance()->ProfRtCacheLastTaskOpInfo(infoPtr, infoSize);
    if (ret != RT_ERROR_NONE) {
        void *freeInfoPtr = static_cast<void *>(infoPtr);
        Utils::ProfFree(freeInfoPtr);
        MSPROF_LOGE("Failed to execute rtCacheLastTaskOpInfo, ret=%d", ret);
        return PROFILING_FAILED;
    }
    return PROFILING_SUCCESS;
}