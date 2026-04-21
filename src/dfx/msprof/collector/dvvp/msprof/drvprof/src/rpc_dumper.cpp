/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "rpc_dumper.h"
#include <algorithm>
#include "config/config.h"
#include "error_code.h"
#include "prof_params.h"
#include "msprof_dlog.h"
#include "rpc_data_handle.h"
#include "utils.h"
#include "param_validation.h"

namespace Msprof {
namespace Engine {
using namespace analysis::dvvp::common::error;
using namespace analysis::dvvp::common::config;
using namespace analysis::dvvp::common::utils;
using namespace analysis::dvvp::common::validation;
using namespace Analysis::Dvvp::MsprofErrMgr;
/**
* @brief RpcDumper: the construct function
* @param [in] module: the path of profiling data to be saved
*/
RpcDumper::RpcDumper(const std::string &module)
    : DataDumper(), moduleNameWithId_(module), hostPid_(-1), devId_(-1), dataHandle_(nullptr)
{
}

RpcDumper::~RpcDumper()
{
    Stop();
}

int32_t RpcDumper::GetNameAndId(const std::string &module)
{
    MSPROF_LOGI("GetNameAndId module:%s", module.c_str());
    size_t posTmp = module.find_first_of("-");
    if (posTmp == std::string::npos) {
        module_ = module;
        return PROFILING_SUCCESS;
    }
    size_t pos = module.find_last_of("-");
    if (posTmp >= pos) {
        MSPROF_LOGE("get pos failed, module:%s", module.c_str());
        MSPROF_INNER_ERROR("EK9999", "get pos failed, module:%s", module.c_str());
        return PROFILING_FAILED;
    }
    module_ = module.substr(0, posTmp);
    std::string hostPidStr = module.substr(posTmp + 1, pos - posTmp - 1);
    try {
        hostPid_ = std::stoi(hostPidStr);
    } catch (...) {
        MSPROF_LOGE("Failed to transfer hostPidStr(%s) to integer.", hostPidStr.c_str());
        MSPROF_INNER_ERROR("EK9999", "Failed to transfer hostPidStr(%s) to integer.", hostPidStr.c_str());
        return PROFILING_FAILED;
    }
    std::string devIdStr = module.substr(pos + 1, module.size());
    try {
        devId_ = std::stoi(devIdStr);
    } catch (...) {
        MSPROF_LOGE("Failed to transfer hostPidStr(%s) to integer.", devIdStr.c_str());
        MSPROF_INNER_ERROR("EK9999", "Failed to transfer hostPidStr(%s) to integer.", devIdStr.c_str());
        return PROFILING_FAILED;
    }
    MSPROF_LOGI("Get module:%s, hostPid:%d, devId:%d success", module_.c_str(), hostPid_, devId_);
    return PROFILING_SUCCESS;
}

/**
* @brief Start: init variables of RpcDumper for can receive data from user plugin
*               start a new thread to check the data from user and write data to local files
* @return : success return PROFILING_SUCCESS, failed return PROFIING_FAILED
*/
int32_t RpcDumper::Start()
{
    if (started_) {
        MSPROF_LOGW("this reporter has been started!");
        return PROFILING_SUCCESS;
    }
    int32_t ret = GetNameAndId(moduleNameWithId_);
    if (ret != PROFILING_SUCCESS) {
        MSPROF_LOGE("RpcDumper GetNameAndId failed");
        MSPROF_INNER_ERROR("EK9999", "RpcDumper GetNameAndId failed");
        return PROFILING_FAILED;
    }
    ReceiveData::moduleName_ = module_;
    MSVP_MAKE_SHARED4(dataHandle_, RpcDataHandle, moduleNameWithId_, module_, hostPid_, devId_,
        return PROFILING_FAILED);
    ret = dataHandle_->Init();
    if (ret != PROFILING_SUCCESS) {
        MSPROF_LOGE("RpcDumper dataHandle init failed");
        MSPROF_INNER_ERROR("EK9999", "RpcDumper dataHandle init failed");
        return PROFILING_FAILED;
    }
    ret = dataHandle_->TryToConnect();
    FUNRET_CHECK_EXPR_ACTION_LOGW(ret != PROFILING_SUCCESS, return PROFILING_FAILED,
        "RpcDumper dataHandle try connect unsuccessfully.");

    Thread::SetThreadName(analysis::dvvp::common::config::MSVP_RPC_DUMPER_THREAD_NAME);
    ret = Thread::Start();
    if (ret != PROFILING_SUCCESS) {
        MSPROF_LOGE("Failed to start the reporter %s in RpcDumper::Start().", moduleNameWithId_.c_str());
        MSPROF_INNER_ERROR("EK9999", "Failed to start the reporter %s in RpcDumper::Start().",
            moduleNameWithId_.c_str());
        return PROFILING_FAILED;
    } else {
        MSPROF_LOGI("Succeeded in starting the reporter %s in RpcDumper::Start().", moduleNameWithId_.c_str());
    }

    size_t capacity = RING_BUFF_CAPACITY;
    auto iter = std::find_if(std::begin(MSPROF_MODULE_ID_NAME_MAP), std::end(MSPROF_MODULE_ID_NAME_MAP),
        [&](ModuleIdName m) { return m.name == module_; });
    if (iter != std::end(MSPROF_MODULE_ID_NAME_MAP)) {
        ReceiveData::moduleId_ = iter->id;
        capacity = iter->ringBufSize;
    }
    ret = ReceiveData::Init();
    if (ret != PROFILING_SUCCESS) {
        MSPROF_LOGE("ReceiveData Init failed");
        MSPROF_INNER_ERROR("EK9999", "ReceiveData Init failed");
        return PROFILING_FAILED;
    }
    started_ = true;
    MSPROF_LOGI("start reporter success. module:%s, capacity:%" PRIu64, module_.c_str(), capacity);
    return PROFILING_SUCCESS;
}

int32_t RpcDumper::Report(CONST_REPORT_DATA_PTR rData)
{
    return DoReport(rData);
}

uint32_t RpcDumper::GetReportDataMaxLen() const
{
    MSPROF_LOGI("GetReporterMaxLen from module: %s", module_.c_str());
    return RECEIVE_CHUNK_SIZE;
}

/**
* @brief Run: the thread function to deal with user datas
*/
void RpcDumper::Run(const struct error_message::Context &errorContext)
{
    MsprofErrorManager::instance()->SetErrorContext(errorContext);
    DoReportRun();
}

void RpcDumper::DoReportRun()
{
}

/**
* @brief Stop: wait data write finished, then stop the thread, which check data from user
*/
int32_t RpcDumper::Stop()
{
    int32_t ret = PROFILING_SUCCESS;
    if (started_) {
        started_ = false;
        ReceiveData::StopReceiveData();
        ret = Thread::Stop();
        if (ret != PROFILING_SUCCESS) {
            MSPROF_LOGE("Failed to stop the reporter %s in RpcDumper::Stop().", module_.c_str());
            MSPROF_INNER_ERROR("EK9999", "Failed to stop the reporter %s in RpcDumper::Stop().", module_.c_str());
            return PROFILING_FAILED;
        } else {
            MSPROF_LOGI("Succeeded in stopping the reporter %s in RpcDumper::Stop().", module_.c_str());
        }
        dataHandle_->UnInit();
        ReceiveData::PrintTotalSize();
        MSPROF_LOGI("RpcDumper stop module:%s", moduleNameWithId_.c_str());
    }
    return ret;
}

void RpcDumper::WriteDone()
{
}

/**
* @brief Flush: write all datas from user to local files
* @return : success return PROFILING_SUCCESS, failed return PROFIING_FAILED
*/
int32_t RpcDumper::Flush()
{
    if (!started_) {
        MSPROF_LOGW("this reporter has been stopped");
        return PROFILING_SUCCESS;
    }
    MSPROF_LOGD("[RpcDumper::Flush]Begin to flush data, module:%s", moduleNameWithId_.c_str());
    ReceiveData::Flush();
    TimedTask();
    MSPROF_LOGD("[RpcDumper::Flush]End to flush data, module:%s", moduleNameWithId_.c_str());
    return PROFILING_SUCCESS;
}

void RpcDumper::TimedTask()
{
    dataHandle_->Flush();
}

int32_t RpcDumper::Dump(std::vector<SHARED_PTR_ALIA<ProfileFileChunk>> &message)
{
    UNUSED(message);
    MSPROF_LOGD("message size is : %zu", message.size());
    return PROFILING_SUCCESS;
}
}
}
