/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "dump.h"
#include "ascend_dump_library.h"

#include <mutex>
#include <sstream>
#include <set>
#include <dlfcn.h>

#include "mmpa/mmpa_api.h"

#include "common/json_parser.h"
#include "common/error_codes_inner.h"

#include "common/log_inner.h"
#include "utils/string_utils.h"
#include "utils/file_utils.h"
#include "aclrt_impl/acl_rt_impl_base.h"
#include "aclrt_impl/acl_rt_impl.h"

AscendDumpLibrary& AscendDumpLibrary::GetInstance() {
    static AscendDumpLibrary instance;
    return instance;
}

bool AscendDumpLibrary::IsLoaded() const {
    return handle_ != nullptr;
}

bool AscendDumpLibrary::Load() {
    if (handle_) {
        return true;
    }
    
    std::string soPath = "";
    if (acl::file_utils::GetSoRealPath(soPath) != ACL_SUCCESS) {
        ACL_LOG_ERROR("Get So path failed.");
        return false;
    }
    std::string soName = soPath + "libascend_dump.so";
#ifndef RUN_TEST
    handle_ = mmDlopen(soName.c_str(), RTLD_LAZY);
#else
    handle_ = dlopen(soName.c_str(), RTLD_LAZY);
#endif
    if (!handle_) {
        ACL_LOG_WARN("Failed to load %s: %s", soName.c_str(), dlerror());
        return false;
    }
#ifndef RUN_TEST
    AdxDataDumpServerInitPtr_ = reinterpret_cast<int32_t (*)()>(mmDlsym(handle_, "AdxDataDumpServerInit"));
    AdxDataDumpServerUnInitPtr_ = reinterpret_cast<int32_t (*)()>(mmDlsym(handle_, "AdxDataDumpServerUnInit"));
    AdumpSetDumpConfigPtr_ = reinterpret_cast<int32_t (*)(void*)>(mmDlsym(handle_, "Adx_AdumpSetDumpConfig"));
    AdumpUnSetDumpPtr_ = reinterpret_cast<int32_t (*)()>(mmDlsym(handle_, "Adx_AdumpUnSetDump"));
#else
    AdxDataDumpServerInitPtr_ = reinterpret_cast<int32_t (*)()>(dlsym(handle_, "AdxDataDumpServerInit"));
    AdxDataDumpServerUnInitPtr_ = reinterpret_cast<int32_t (*)()>(dlsym(handle_, "AdxDataDumpServerUnInit"));
    AdumpSetDumpConfigPtr_ = reinterpret_cast<int32_t (*)(void*)>(dlsym(handle_, "Adx_AdumpSetDumpConfig"));
    AdumpUnSetDumpPtr_ = reinterpret_cast<int32_t (*)()>(dlsym(handle_, "Adx_AdumpUnSetDump"));
#endif
    if (!AdxDataDumpServerInitPtr_ || !AdxDataDumpServerUnInitPtr_ || 
        !AdumpSetDumpConfigPtr_ || !AdumpUnSetDumpPtr_) {
        ACL_LOG_WARN("Failed to load functions from %s: %s", soName.c_str(), dlerror());
#ifndef RUN_TEST
        mmDlclose(handle_);
#else
        dlclose(handle_);
#endif
        handle_ = nullptr;
        return false;
    }
    
    return true;
}

void AscendDumpLibrary::Unload() {
    if (handle_) {
#ifndef RUN_TEST
        mmDlclose(handle_);
#else
        dlclose(handle_);
#endif
        handle_ = nullptr;
        AdxDataDumpServerInitPtr_ = nullptr;
        AdxDataDumpServerUnInitPtr_ = nullptr;
        AdumpSetDumpConfigPtr_ = nullptr;
        AdumpUnSetDumpPtr_ = nullptr;
    }
}

AscendDumpLibrary::~AscendDumpLibrary() {
    Unload();
}

namespace {
    struct DumpConfigInfo {
        const char* dumpConfigPath;
        const char* dumpConfigData;
        size_t dumpConfigSize;
    };
    
    bool aclmdlInitDumpFlag = false;
    std::mutex aclDumpMutex;
    constexpr int32_t ADX_ERROR_NONE = 0;
    constexpr int32_t ADX_ERROR_INVALID_CONFIG = 1;
}

namespace acl {
    AclDump &AclDump::GetInstance()
    {
        static AclDump aclDumpProc;
        return aclDumpProc;
    }

    aclError AclDump::HandleDumpCommand(const char *configStr, size_t size, const char *configPath)
    {
        ACL_LOG_INFO("start to execute HandleDumpCommand.");

        auto& dumpLib = AscendDumpLibrary::GetInstance();
        if (!dumpLib.Load()) {
            ACL_LOG_WARN("libascend_dump.so not available, skipping dump initialization.");
            acl::AclDump::GetInstance().SetAdxInitFromAclInitFlag(false);
            return ACL_SUCCESS;
        }

        int32_t adxRet = dumpLib.AdxDataDumpServerInitPtr_();
        if (adxRet != ADX_ERROR_NONE) {
            ACL_LOG_INNER_ERROR("[AdxDataDumpServer][Init]dump server run failed, adx errorCode = %d", adxRet);
            return ACL_ERROR_INTERNAL_ERROR;
        }
        acl::AclDump::GetInstance().SetAdxInitFromAclInitFlag(true);

        // base dump
        DumpConfigInfo configInfo;
        configInfo.dumpConfigPath = configPath;
        configInfo.dumpConfigData = configStr;
        configInfo.dumpConfigSize = size;
        adxRet = dumpLib.AdumpSetDumpConfigPtr_(&configInfo);
        if (adxRet != ADX_ERROR_NONE) {
            auto ret =
                (adxRet == ADX_ERROR_INVALID_CONFIG) ? ACL_ERROR_INVALID_DUMP_CONFIG : ACL_ERROR_INTERNAL_ERROR;
            ACL_LOG_INNER_ERROR("[Set][Dump]set dump config failed, adx errorCode = %d", adxRet);
            return ret;
        }

        return ACL_SUCCESS;
    }

    aclError AclDump::HandleDumpConfig(const char_t *const configPath)
    {
        ACL_LOG_INFO("start to execute HandleDumpConfig.");
        std::string configStr;
        aclError ret = acl::JsonParser::GetConfigStrFromFile(configPath, configStr);
        if (ret != ACL_SUCCESS) {
            ACL_LOG_INNER_ERROR("Get config string from file[%s] failed, errorCode = %d",
                configPath, ret);
            return ret;
        }
        try {
            if (!configStr.empty()) {
                return HandleDumpCommand(configStr.c_str(), configStr.size(), configPath);
            }
        } catch (const nlohmann::json::exception &e) {
            ACL_LOG_INNER_ERROR("[Convert][DumpConfig]parse json for config failed, exception:%s.",
                e.what());
            return ACL_ERROR_INVALID_DUMP_CONFIG;
        }
        ACL_LOG_INFO("HandleDumpConfig end in HandleDumpConfig.");
        return ACL_SUCCESS;
    }
} // namespace acl

aclError aclmdlInitDumpImpl()
{
    ACL_LOG_INFO("start to execute aclmdlInitDump.");
    if (!acl::GetAclInitFlag()) {
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlInitDump is not supported because it does not execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (aclmdlInitDumpFlag) {
        ACL_LOG_INNER_ERROR("[Check][InitDumpFlag]repeatedly initialized dump in aclmdlInitDump, "
            "only initialized once");
        return ACL_ERROR_REPEAT_INITIALIZE;
    }

    auto& dumpLib = AscendDumpLibrary::GetInstance();
    if (!dumpLib.Load()) {
        ACL_LOG_WARN("libascend_dump.so not available, skipping dump initialization.");
        aclmdlInitDumpFlag = true;
        return ACL_SUCCESS;
    }

    const int32_t adxRet = dumpLib.AdxDataDumpServerInitPtr_();
    if (adxRet != ADX_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("[AdxDataDumpServer][Init]dump server run failed, adx errorCode = %d", adxRet);
        return ACL_ERROR_INTERNAL_ERROR;
    }

    aclmdlInitDumpFlag = true;
    ACL_LOG_INFO("successfully initialized dump in aclmdlInitDump.");
    return ACL_SUCCESS;
}

aclError aclmdlSetDumpImpl(const char *dumpCfgPath)
{
    ACL_LOG_INFO("start to execute aclmdlSetDump.");
    if (!acl::GetAclInitFlag()) {
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlSetDump is not supported because it does not execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (!aclmdlInitDumpFlag) {
        ACL_LOG_INNER_ERROR("[Check][aclmdlInitDumpFlag]dump is not initialized in aclmdlInitDump");
        return ACL_ERROR_DUMP_NOT_RUN;
    }

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dumpCfgPath);
    std::string configStr;
    aclError ret = acl::JsonParser::GetConfigStrFromFile(dumpCfgPath, configStr);
    if (ret != ACL_SUCCESS) {
        ACL_LOG_INNER_ERROR("Get config string from file[%s] failed, errorCode = %d",
            dumpCfgPath, ret);
        return ret;
    }

    // base dump
    if (!configStr.empty()) {
        ACL_LOG_INFO("Start to set dump.");
        auto& dumpLib = AscendDumpLibrary::GetInstance();
        if (dumpLib.Load()) {
            DumpConfigInfo configInfo;
            configInfo.dumpConfigPath = dumpCfgPath;
            configInfo.dumpConfigData = configStr.c_str();
            configInfo.dumpConfigSize = configStr.size();
            const auto adxRet = dumpLib.AdumpSetDumpConfigPtr_(&configInfo);
            if (adxRet != ADX_ERROR_NONE) {
                ret =
                    (adxRet == ADX_ERROR_INVALID_CONFIG) ? ACL_ERROR_INVALID_DUMP_CONFIG : ACL_ERROR_INTERNAL_ERROR;
                ACL_LOG_INNER_ERROR("[Set][Dump]set dump config failed, adx errorCode = %d", adxRet);
                return ret;
            }
        } else {
            ACL_LOG_WARN("libascend_dump.so not available, skipping dump configuration.");
        }
    }
    ACL_LOG_INFO("set dump config successfully.");
    return ACL_SUCCESS;
}

aclError aclmdlFinalizeDumpImpl()
{
    ACL_LOG_INFO("start to execute aclmdlFinalizeDump.");
    if (!acl::GetAclInitFlag()) {
        ACL_LOG_INNER_ERROR("[Check][AclInitFlag]aclmdlFinalizeDump is not supported because it does not "
            "execute aclInit");
        return ACL_ERROR_UNINITIALIZE;
    }

    const std::unique_lock<std::mutex> lk(aclDumpMutex);
    if (!aclmdlInitDumpFlag) {
        ACL_LOG_INNER_ERROR("[Check][aclmdlInitDumpFlag]dump is not initialized in aclmdlInitDump");
        return ACL_ERROR_DUMP_NOT_RUN;
    }

    // close adump opened
    auto& dumpLib = AscendDumpLibrary::GetInstance();
    if (dumpLib.IsLoaded()) {
        int32_t adxRet = dumpLib.AdumpUnSetDumpPtr_();
        if (adxRet != ADX_ERROR_NONE) {
            ACL_LOG_INNER_ERROR("[Set][Dump]set dump off failed, adx errorCode = %d", adxRet);
            return ACL_ERROR_INTERNAL_ERROR;
        }

        // close dump server
        adxRet = dumpLib.AdxDataDumpServerUnInitPtr_();
        if (adxRet != ADX_ERROR_NONE) {
            ACL_LOG_CALL_ERROR("[AdxDataDumpServer][UnInit]generate dump file failed in disk, adx errorCode = %d", adxRet);
            return ACL_ERROR_INTERNAL_ERROR;
        }
        
        dumpLib.Unload();
    } else {
        ACL_LOG_WARN("libascend_dump.so not available, skipping dump finalization.");
    }

    aclmdlInitDumpFlag = false;
    ACL_LOG_INFO("successfully execute aclmdlFinalizeDump, the dump task completed!");
    return ACL_SUCCESS;
}
