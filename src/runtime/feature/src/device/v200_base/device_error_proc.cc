/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "device_error_proc.hpp"
#include "device_error_proc_c.hpp"
#include "runtime.hpp"
 
namespace cce {
namespace runtime {
const std::map<uint32_t, std::string> g_mulBitEccEventId = {
    {0x80CD8008U, "L2BUFF multi bit Err."},
    {0x80F2180DU, "HBMA/MATA Os Err."},
    {0x80F38008U, "HBMA Multi Bit Ecc."},
    {0x81338002U, "TS Dispatch Input Err"},
    {0x81338004U, "TS Dispatch Config Err."},
    {0x81338008U, "TS Dispatch Multi Bit Ecc."},
    {0x813B8002U, "AIC Dispatch Input Error"},
    {0x813B8004U, "AIC Dispatch Config Error."},
    {0x813B8008U, "AIC Dispatch Multi Bit Ecc."},
    {0x81478002U, "DVPP Dispatch Input Error"},
    {0x81478004U, "DVPP Dispatch Config Error"},
    {0x81478008U, "DVPP Dispatch Multi Bit Ecc."},
    {0x815F8002U, "PERI Dispatch Input Error."},
    {0x815F8004U, "PERI Dispatch Config Error"},
    {0x815F8008U, "PERI Dispatch Multi Bit Ecc."},
    {0x81938002U, "DSA Dispatch Input Error."},
    {0x81938004U, "DSA Dispatch Config Error."},
    {0x81938008U, "DSA Dispatch Multi Bit Ecc."},
    {0x81958002U, "NIC Dispatch Input Error."},
    {0x81958004U, "NIC Dispatch Config Error."},
    {0x81958008U, "NIC Dispatch Multi Bit Ecc."},
    {0x81978002U, "PCIE Dispatch Input Error."},
    {0x81978004U, "PCIE Dispatch Config Error."},
    {0x81978008U, "PCIE Dispatch Multi Bit Ecc."}
};

const std::map<uint32_t, std::string> g_mulBitEccEventIdBlkList = {
    {0x80CD8008U, "L2BUFF multi bit Err."},
    {0x80F2180DU, "HBMA/MATA Os Err."},
    {0x80F38008U, "HBMA Multi Bit Ecc."},
    {0x81338002U, "TS Dispatch Input Err."},
    {0x81338004U, "TS Dispatch Config Err."},
    {0x813B8002U, "AIC Dispatch Input Error."},
    {0x813B8004U, "AIC Dispatch Config Error."},
    {0x815F8002U, "PERI Dispatch Input Error."},
    {0x815F8004U, "PERI Dispatch Config Error."},
    {0x81978002U, "PCIE Dispatch Input Error."},
    {0x81978004U, "PCIE Dispatch Config Error."},
    {0x81B58002U, "UB Dispatch Input Error."},
    {0x81B58004U, "UB Dispatch Config Error."},
    {0x81AF8008U, "UB Multi Bit Ecc."},
    {0x81B18008U, "UB_PORT Multi Bit Ecc."}
};

const std::map<uint32_t, std::string> g_l2MulBitEccEventIdBlkList = {
    {0x80E01801U, "HBM Multi Bit Error."},
    {0x80F2180DU, "HBMA/MATA Os Error."},
    {0x80F38008U, "HBMA Multi Bit Ecc."},
    {0x81338002U, "TS Dispatch Input Error"},
    {0x81338004U, "TS Dispatch Config Error."},
    {0x81338008U, "TS Dispatch Multi Bit Ecc."},
    {0x813B8002U, "AIC Dispatch Input Error"},
    {0x813B8004U, "AIC Dispatch Config Error."},
    {0x81478002U, "DVPP Dispatch Input Error"},
    {0x81478004U, "DVPP Dispatch Config Error"},
    {0x815F8002U, "PERI Dispatch Input Error."},
    {0x815F8004U, "PERI Dispatch Config Error"},
    {0x81978002U, "PCIE Dispatch Input Error."},
    {0x81978004U, "PCIE Dispatch Config Error."},
    {0x81B58002U, "UB Dispatch Input Error."},
    {0x81B58004U, "UB Dispatch Config Error."},
    {0x813D8009U, "AIC AA Ring Parity Error."},
    {0x81AF8009U, "UB Posion Error."}
};

const std::map<uint32_t, std::string> g_ubMemTimeoutEventIdBlkList = {
    {0x81B58002U, "UB Dispatch Input Error."},
    {0x81B58004U, "UB Dispatch Config Error."},
    {0x81B78009U, "UB AA Bus Error."},
    {0x81AF8000U, "UB Module Excerption."},
    {0x81AF8004U, "UB Software Config Error."},
    {0x81AF8008U, "UB Multi Bit Ecc."},
    {0x81B18008U, "UB_PORT Multi Bit Ecc."},
    {0x81B1800DU, "UB_PORT Link Error."}
};

const std::map<uint32_t, std::string> g_aicOrSdmaOrHcclLocalMulBitEccEventIdBlkList = {
    {0x80CD8008U, "L2BUFF multi bit Err."},
    {0x80F2180DU, "HBMA/MATA Os Err."},
    {0x80F38008U, "HBMA Multi Bit Ecc."},
    {0x81338002U, "TS Dispatch Input Err."},
    {0x81338004U, "TS Dispatch Config Err."},
    {0x813B8002U, "AIC Dispatch Input Error."},
    {0x813B8004U, "AIC Dispatch Config Error."},
    {0x81478002U, "DVPP Dispatch Input Error."},
    {0x81478004U, "DVPP Dispatch Config Error."},
    {0x815F8002U, "PERI Dispatch Input Error."},
    {0x815F8004U, "PERI Dispatch Config Error."},
    {0x81978002U, "PCIE Dispatch Input Error."},
    {0x81978004U, "PCIE Dispatch Config Error."},
    {0x81B58002U, "UB Dispatch Input Error."},
    {0x81B58004U, "UB Dispatch Config Error."},
    {0x813D8009U, "AIC AA Bus Error."},
    {0x81AF8008U, "UB multiple bit ecc error."},
    {0x81B18008U, "UB PORT multiple bit ecc error."}
};

const std::map<uint32_t, std::string> g_hcclRemoteMulBitEccEventIdBlkList = {
    {0x80CD8008U, "L2BUFF multi bit Err."},
    {0x80F2180DU, "HBMA/MATA Os Err."},
    {0x80F38008U, "HBMA Multi Bit Ecc."},
    {0x81338002U, "TS Dispatch Input Err."},
    {0x81338004U, "TS Dispatch Config Err."},
    {0x813B8002U, "AIC Dispatch Input Error."},
    {0x813B8004U, "AIC Dispatch Config Error."},
    {0x81478002U, "DVPP Dispatch Input Error."},
    {0x81478004U, "DVPP Dispatch Config Error."},
    {0x815F8002U, "PERI Dispatch Input Error."},
    {0x815F8004U, "PERI Dispatch Config Error."},
    {0x81978002U, "PCIE Dispatch Input Error."},
    {0x81978004U, "PCIE Dispatch Config Error."},
    {0x81B58002U, "UB Dispatch Input Error."},
    {0x81B58004U, "UB Dispatch Config Error."},
    {0x813D8009U, "AIC AA Bus Error."},
    {0x81B78009U, "UB AA bus error."},
    {0x81AF8000U, "UB Module error."},
    {0x81AF8004U, "UB software configuration error."},
    {0x81AF8008U, "UB Multi Bit Ecc."},
    {0x81B18008U, "UB_PORT Multi Bit Ecc."},
    {0x81B1800DU, "UB_PORT link error."}
};

const std::vector<EventRasFilter> g_ubNonMemPoisonRasList = {
    {0x81AF8009U, 0x03U, 0x02U, 0x10000000U, "poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x40000000U, "cpu seq data poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x20000000U, "dwqe data poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x04000000U, "P2P opertion poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x02000000U, "UB IO traffic atomic operation poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x01000000U, "UB IO traffic store operation poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00020000U, "UB: RX DMA 2-bit ECC error in IO read returns poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00008000U, "Read/atomic request address hitting DWQE space returns poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00002000U, "Atomic write data poisoning / Atomic lookup table exception / Atomic timeout exception / Atomic packet header assembly exception returns poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00000800U, "Read timeout exception / Read lookup table exception / Read packet header assembly exception returns poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00000200U, "CCUA read operation returns poison."}
};

const std::vector<EventRasFilter> g_ubMemPoisonRasList = {
    {0x81AF8009U, 0x03U, 0x03U, 0x80000000U, "UB MEM Atomic data Poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x08000000U, "UB MEM traffic poison."},
    {0x81AF8009U, 0x03U, 0x03U, 0x00800000U, "UB MEM read operation returned poison due to abnormal traffic."}
};

const std::vector<EventRasFilter> g_ubMemPoisonRasOnlyPosisonList = {
    {0x81AF8009U, 0x03U, 0x02U, 0x10000000U, "poison."}
};

const EventIdBlkListTypeMap g_EventIdBlkListMap = {
    {rtEventIdBlkListType::MUL_BIT_ECC, g_mulBitEccEventId},
    {rtEventIdBlkListType::HBM_MUIL_BIT_ECC, g_mulBitEccEventIdBlkList},
    {rtEventIdBlkListType::L2_MUL_BIT_ECC, g_l2MulBitEccEventIdBlkList},
    {rtEventIdBlkListType::UB_MEM_TIMEOUT, g_ubMemTimeoutEventIdBlkList},
    {rtEventIdBlkListType::AIC_SDMA_HCC_LOCAL_MUL_BIT_ECC, g_aicOrSdmaOrHcclLocalMulBitEccEventIdBlkList},
    {rtEventIdBlkListType::HCCL_REMOTE_MUL_BIT_ECC, g_hcclRemoteMulBitEccEventIdBlkList}
};

const std::map<uint8_t, std::vector<EventRasFilter>> g_EventRasFilterListMap = {
    {rtEventRasFilterListType::UB_NON_MEM_POISON, g_ubNonMemPoisonRasList},
    {rtEventRasFilterListType::UB_MEM_POISON, g_ubMemPoisonRasList},
    {rtEventRasFilterListType::UB_MEM_POISON_ONLY_POSION, g_ubMemPoisonRasOnlyPosisonList}
};

const std::map<uint32_t, std::string>& GetEventIdBlkListByType(rtEventIdBlkListType type)
{
    const auto &it = g_EventIdBlkListMap.find(type);
    if (it != g_EventIdBlkListMap.end()) {
        return it->second;
    }
    RT_LOG(RT_LOG_ERROR, "eventIdBlkList does not exit, eventIdBlkListType==%hhu.", type);
    static std::map<uint32_t, std::string> emptyEventIdBlkList;
    return emptyEventIdBlkList;
}

const std::vector<EventRasFilter>& GetEventRasFilterListByType(rtEventRasFilterListType type)
{
    const auto &it = g_EventRasFilterListMap.find(type);
    if (it != g_EventRasFilterListMap.end()) {
        return it->second;
    }
    RT_LOG(RT_LOG_ERROR, "eventRasFilterList does not exit, eventRasFilterListType==%hhu.", type);
    static std::vector<EventRasFilter> emptyEventRasFilterList;
    return emptyEventRasFilterList;
}

void UpdateDeviceErrorProcFunc(std::map<uint64_t, DeviceErrorProc::StarsErrorInfoProc> &funcMap)
{
    static const std::map<uint64_t, DeviceErrorProc::StarsErrorInfoProc> davidFuncMap = {
        {AICORE_ERROR, &ProcessDavidStarsCoreErrorInfo},
        {AIVECTOR_ERROR, &ProcessDavidStarsCoreErrorInfo},
        {WAIT_TIMEOUT_ERROR, &ProcessDavidStarsWaitTimeoutErrorInfo},
        {SDMA_ERROR, &ProcessStarsSdmaErrorInfo},
        {AICPU_ERROR, &ProcessStarsAicpuErrorInfo},
        {DVPP_ERROR, &DeviceErrorProc::ProcessStarsDvppErrorInfo},
        {SQE_ERROR, &DeviceErrorProc::ProcessStarsSqeErrorInfo},
        {FUSION_KERNEL_ERROR, &ProcessDavidStarsFusionKernelErrorInfo},
        {CCU_ERROR, &ProcessDavidStarsCcuErrorInfo}
    };
    funcMap = davidFuncMap;
    return;
}

uint16_t GetMteErrWaitCount()
{
    return 20U;
}

void MteErrorProc(const TaskInfo * const errTaskPtr, const Device * const dev, const int32_t errorCode, bool &hasSpecialErrorCode)
{
    UNUSED(errTaskPtr);
    UNUSED(errorCode);
    SetDeviceFaultTypeByErrorType(dev, AICORE_ERROR, hasSpecialErrorCode);
}

void SetDeviceFaultTypeByErrorType(const Device * const dev, const rtErrorType errorType, bool &hasSpecialErrorCode)
{
    constexpr uint32_t maxFaultNum = 128U;
    rtDmsFaultEvent *faultEventInfo = new (std::nothrow)rtDmsFaultEvent[maxFaultNum];
    COND_RETURN_VOID((faultEventInfo == nullptr), "new rtDmsFaultEvent failed.");
    const size_t totalSize = maxFaultNum * sizeof(rtDmsFaultEvent);
    (void)memset_s(faultEventInfo, totalSize, 0, totalSize);

    const std::function<void()> releaseFunc = [&faultEventInfo]() { DELETE_A(faultEventInfo); };
    ScopeGuard faultEventInfoRelease(releaseFunc);
    uint32_t eventCount = 0U;
    rtError_t error = GetDeviceFaultEvents(dev->Id_(), faultEventInfo, eventCount, maxFaultNum);
    if (error != RT_ERROR_NONE) {
        return;
    }

    if (errorType == AICORE_ERROR) {  // if hit the blacklist, aicore set aicore unknow error and sdma do nothing.
        (RtPtrToUnConstPtr<Device *>(dev))->SetDeviceFaultType(DeviceFaultType::AICORE_UNKNOWN_ERROR);
    }
    if (IsFaultEventOccur(L2_BUFFER_ECC_EVENT_ID, faultEventInfo, eventCount) &&
        (!IsHitBlacklist(faultEventInfo, eventCount, GetEventIdBlkListByType(rtEventIdBlkListType::L2_MUL_BIT_ECC)))) {
        hasSpecialErrorCode = true;
        (RtPtrToUnConstPtr<Device *>(dev))->SetDeviceFaultType(DeviceFaultType::L2_BUFFER_ERROR);
    } else if (IsFaultEventOccur(HBM_ECC_EVENT_ID, faultEventInfo, eventCount) &&
        (!IsHitBlacklist(faultEventInfo, eventCount, GetEventIdBlkListByType(rtEventIdBlkListType::HBM_MUIL_BIT_ECC)))) {
        hasSpecialErrorCode = true;
        (RtPtrToUnConstPtr<Device *>(dev))->SetDeviceFaultType(DeviceFaultType::HBM_UCE_ERROR);
    }
}
}  // namespace runtime
}  // namespace cce