/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "platform_manager_v2.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

PlatformManagerV2 &PlatformManagerV2::Instance() {
    static PlatformManagerV2 instance;
    return instance;
}

uint32_t PlatformManagerV2::LoadIniFile(const std::string &ini_file_real_path) {
    return 0;
}

uint32_t PlatformManagerV2::AssemblePlatformInfoVector(std::map<std::string, std::map<std::string, std::string>> &content_info_map) {
    return 0;
}

void PlatformManagerV2::FillupFixPipeInfo(fe::PlatFormInfos &platform_infos) {
    // stub
}

void PlatformManagerV2::ParseAICoreintrinsicDtypeMap(std::map<std::string, std::string> &ai_coreintrinsic_dtype_map,
                                                    fe::PlatFormInfos &platform_info_temp) {
    // stub
}

void PlatformManagerV2::ParseVectorCoreintrinsicDtypeMap(std::map<std::string, std::string> &vector_coreintrinsic_dtype_map,
                                                        fe::PlatFormInfos &platform_info_temp) {
    // stub
}

void PlatformManagerV2::ParsePlatformRes(const std::string &label,
                                        std::map<std::string, std::string> &platform_res_map,
                                        fe::PlatFormInfos &platform_info_temp) {
    // stub
}

uint32_t PlatformManagerV2::ParsePlatformInfo(std::map<std::string, std::map<std::string, std::string>> &content_info_map,
                                              fe::PlatFormInfos &platform_info_temp) {
    return 0;
}

std::string PlatformManagerV2::RealPath(const std::string &path) {
    return std::string();
}

std::string PlatformManagerV2::GetSoFilePath() {
    return std::string();
}

std::string PlatformManagerV2::GetConfigFilePath() {
    return std::string();
}

uint32_t PlatformManagerV2::InitPlatformInfos(const std::string &soc_version) {
    return 0;
}

int32_t PlatformManagerV2::GetPlatformInfos(const std::string &soc_version, fe::PlatFormInfos &platform_info) {
    return 0;
}

int32_t PlatformManagerV2::GetSocSpec(const std::string &soc_version,
                                       const std::string &label, const std::string &key, std::string &value) {
    return 0;
}

#ifdef __cplusplus
}
#endif // __cplusplus
