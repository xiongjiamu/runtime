/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef OPERATOR_DUMPER_H
#define OPERATOR_DUMPER_H
#include <string>
#include <vector>
#include "adump_pub.h"
#include "dump_setting.h"
#include "dump_tensor.h"

namespace Adx {
class OperatorDumper {
public:
    OperatorDumper(const std::string &opType, const std::string &opName);
    OperatorDumper(const DumpSetting &setting);
    OperatorDumper &SetDumpSetting(const DumpSetting &setting);
    OperatorDumper &InputDumpTensor(const std::vector<DumpTensor> &inputTensors);
    OperatorDumper &OutputDumpTensor(const std::vector<DumpTensor> &outputTensors);
    OperatorDumper &RuntimeStream(aclrtStream stream);
    int32_t Launch();
    int32_t LaunchWithCfg(const DumpCfg &dumpCfg);
    int32_t UpdateDevMemCache();
    static void FreeDevMemCache();

private:
    template <typename MappingT, typename TaskT, typename InputT, typename OutputT, typename AddressT, typename DataT>
    int32_t FillOpMappingInfo(MappingT &opMappingInfo);
    template <typename MappingT>
    int32_t FillDumpPath(MappingT &opMappingInfo, int32_t deviceId);
    template <typename MappingT, typename TaskT, typename InputT, typename OutputT, typename AddressT>
    int32_t FillDumpTask(MappingT &opMappingInfo, int32_t deviceId);
    template <typename MappingT>
    void FillOpMappingInfoWithCfg(MappingT &opMappingInfo, const DumpCfg &dumpCfg, bool &synchronize);
    template <typename TaskT, typename InputT, typename AddressT>
    void DumpInput(TaskT &task);
    template <typename TaskT, typename OutputT, typename AddressT>
    void DumpOutput(TaskT &task);
    template <typename AddressT>
    AddressT ConvertAddressType(const DumpTensor &dumpTensor);
    int32_t InitDevMemDumpSwitch();
    int32_t SetDevMemDumpSwitch();
    uint64_t GetDevMemDumpSwitch();
    static void FreeDevMemProtoCache();
    template <typename MappingT>
    int32_t LaunchDumpKernal(MappingT &opMappingInfo, bool synchronize = true) const;
    int32_t LaunchDumpKernal(const void *const protoMsgDevMem, const void *const protoMsgSizeDevMem,
        bool synchronize) const;

    std::string opType_;
    std::string opName_;
    DumpSetting setting_;
    std::vector<DumpTensor> inputTensors_;
    std::vector<DumpTensor> outputTensors_;
    aclrtStream stream_;
};
} // namespace Adx
#endif // OPERATOR_DUMPER_H