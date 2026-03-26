/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "operator_dumper.h"
#include "proto/op_mapping.pb.h"
#include "proto/op_mapping_v2.pb.h"
#include "runtime/rt.h"
#include "rts/rts_device.h"
#include "rts/rts_stream.h"
#include "rts/rts_kernel.h"
#include "aicpu_sched/common/aicpu_task_struct.h"
#include "dump_datatype.h"
#include "dump_memory.h"
#include "log/adx_log.h"

namespace Adx {
namespace {
constexpr uint32_t AI_CPU_LOAD_FLAG = 1U;
constexpr uint32_t TASK_ID_BITS_MASK = 0x0000FFFFU; // 16 bits, 1111,1111,1111,1111
constexpr int32_t TASK_ID_LEN_16 = 16;
constexpr char DUMP_KERNAL_OP_NAME[] = "DumpDataInfo";
// Dump开关的device内存
void *g_devMemDumpSwitch{nullptr};
// 静态图下发Dump算子proto的device内存
std::vector<void *> g_devMemProtoInfo;
constexpr uint32_t DUMP_SWITCH_DUMP_TENSOR = 0x1U;
constexpr uint32_t DUMP_SWITCH_DUMP_STATS = 0x2U;
constexpr uint32_t DUMP_SWITCH_DUMP_OVERFLOW = 0x4U;
} // namespace

OperatorDumper::OperatorDumper(const std::string &opType, const std::string &opName)
    : opType_(opType), opName_(opName), stream_(nullptr)
{
}

OperatorDumper::OperatorDumper(const DumpSetting &setting)
    : setting_(setting)
{
}

OperatorDumper &OperatorDumper::SetDumpSetting(const DumpSetting &setting)
{
    setting_ = setting;
    return *this;
}

OperatorDumper &OperatorDumper::InputDumpTensor(const std::vector<DumpTensor> &inputTensors)
{
    inputTensors_ = inputTensors;
    return *this;
}
OperatorDumper &OperatorDumper::OutputDumpTensor(const std::vector<DumpTensor> &outputTensors)
{
    outputTensors_ = outputTensors;
    return *this;
}

int32_t OperatorDumper::InitDevMemDumpSwitch()
{
    if (g_devMemDumpSwitch == nullptr) {
        uint64_t dumpSwitchSize = static_cast<uint64_t>(sizeof(uint64_t));
        uint16_t moduleId = static_cast<uint16_t>(IDEDD);
        rtError_t rtRet = rtMalloc(&g_devMemDumpSwitch, dumpSwitchSize, RT_MEMORY_HBM, moduleId);
        IDE_CTRL_VALUE_FAILED(rtRet == RT_ERROR_NONE, return ADUMP_FAILED,
            "rtMalloc for dump switch on device failed! ret: 0x%X", rtRet);
        IDE_LOGI("rtMalloc for dump switch on device success. addr: %p, size: %lu",
            g_devMemDumpSwitch, dumpSwitchSize);

        if (SetDevMemDumpSwitch() != ADUMP_SUCCESS) {
            IDE_LOGE("Init to set dump switch on device failed!");
            DumpMemory::FreeDevice(g_devMemDumpSwitch);
            return ADUMP_FAILED;
        }
    }
    return ADUMP_SUCCESS;
}

int32_t OperatorDumper::SetDevMemDumpSwitch()
{
    if (g_devMemDumpSwitch != nullptr) {
        uint64_t dumpSwitch = GetDevMemDumpSwitch();
        uint64_t dumpSwitchSize = static_cast<uint64_t>(sizeof(uint64_t));
        rtError_t rtRet = rtMemcpy(
            g_devMemDumpSwitch, dumpSwitchSize, &dumpSwitch, dumpSwitchSize, RT_MEMCPY_HOST_TO_DEVICE);
        IDE_CTRL_VALUE_FAILED(rtRet == RT_ERROR_NONE, return ADUMP_FAILED,
            "rtMemcpy for dump switch on device failed! ret: 0x%X", rtRet);
        IDE_LOGI("Set dump switch on device success. addr: %p, dump switch: %lu", g_devMemDumpSwitch, dumpSwitch);
    }
    return ADUMP_SUCCESS;
}

uint64_t OperatorDumper::GetDevMemDumpSwitch()
{
    uint64_t dumpSwitch = 0;
    if (setting_.GetDumpStatusEx()) {
        dumpSwitch |= (setting_.IsDumpDataStats()) ? DUMP_SWITCH_DUMP_STATS : DUMP_SWITCH_DUMP_TENSOR;
    }
    if (setting_.GetDumpDebugStatus()) {
        dumpSwitch |= DUMP_SWITCH_DUMP_OVERFLOW;
        if (!setting_.GetDumpStatusEx()) {
            // 默认tensor的溢出检测
            dumpSwitch |= DUMP_SWITCH_DUMP_TENSOR;
        }
    }
    return dumpSwitch;
}

void OperatorDumper::FreeDevMemProtoCache()
{
    for (void* devMemPtr : g_devMemProtoInfo) {
        DumpMemory::FreeDevice(devMemPtr);
    }
    g_devMemProtoInfo.clear();
    IDE_LOGI("Free all proto messages on device success.");
}

int32_t OperatorDumper::UpdateDevMemCache()
{
    FreeDevMemProtoCache();
    return SetDevMemDumpSwitch();
}

void OperatorDumper::FreeDevMemCache()
{
    if (g_devMemDumpSwitch != nullptr) {
        DumpMemory::FreeDevice(g_devMemDumpSwitch);
        IDE_LOGI("Free the dump switch on device success.");
    }
    FreeDevMemProtoCache();
}

OperatorDumper &OperatorDumper::RuntimeStream(aclrtStream stream)
{
    stream_ = stream;
    return *this;
}

int32_t OperatorDumper::Launch()
{
    IDE_LOGI("Start to launch dump op %s[%s], input(%zu), output(%zu).", opName_.c_str(), opType_.c_str(),
        inputTensors_.size(), outputTensors_.size());

    toolkit::aicpu::dump::OpMappingInfo opMappingInfo;
    int32_t ret = FillOpMappingInfo<
        toolkit::aicpu::dump::OpMappingInfo,
        toolkit::aicpu::dump::Task,
        toolkit::aicpu::dump::Input,
        toolkit::aicpu::dump::Output,
        toolkit::aicpu::dump::AddressType,
        toolkit::aicpu::dump::DumpData
        >(opMappingInfo);
    if (ret != ADUMP_SUCCESS) {
        IDE_LOGE("Fill op mapping info failed.");
        return ret;
    }

    IDE_CTRL_VALUE_FAILED(LaunchDumpKernal(opMappingInfo) == ADUMP_SUCCESS,
        return ADUMP_FAILED, "Launch dump kernal failed!");
    return ADUMP_SUCCESS;
}

int32_t OperatorDumper::LaunchWithCfg(const DumpCfg &dumpCfg)
{
    IDE_LOGI("Start to launch dump with cfg for op %s[%s], inputSize(%zu), outputSize(%zu).",
        opName_.c_str(), opType_.c_str(), inputTensors_.size(), outputTensors_.size());

    IDE_CTRL_VALUE_FAILED(InitDevMemDumpSwitch() == ADUMP_SUCCESS, return ADUMP_FAILED,
        "Init dump switch on device failed!");

    toolkitV2::aicpu::dump::OpMappingInfo opMappingInfo;
    int32_t ret = FillOpMappingInfo<
        toolkitV2::aicpu::dump::OpMappingInfo,
        toolkitV2::aicpu::dump::Task,
        toolkitV2::aicpu::dump::Input,
        toolkitV2::aicpu::dump::Output,
        toolkitV2::aicpu::dump::AddressType,
        toolkitV2::aicpu::dump::DumpData
        >(opMappingInfo);
    IDE_CTRL_VALUE_FAILED(ret == ADUMP_SUCCESS, return ADUMP_FAILED, "Fill op mapping info failed!");

    // 默认按静态图处理，下发算子后不执行同步流操作
    bool synchronize = false;
    FillOpMappingInfoWithCfg(opMappingInfo, dumpCfg, synchronize);

    IDE_CTRL_VALUE_FAILED(LaunchDumpKernal(opMappingInfo, synchronize) == ADUMP_SUCCESS,
        return ADUMP_FAILED, "Launch dump kernal with cfg failed!");
    return ADUMP_SUCCESS;
}

template <typename MappingT>
void OperatorDumper::FillOpMappingInfoWithCfg(MappingT &opMappingInfo, const DumpCfg &dumpCfg, bool &synchronize)
{
    for (size_t i = 0; i < dumpCfg.numAttrs; ++i) {
        DumpAttr* attr = &(dumpCfg.attrs[i]);
        switch (attr->id) {
            case DUMP_ATTR_MODEL_NAME:
                if (attr->value.modelName != nullptr) {
                    opMappingInfo.set_model_name(std::string(attr->value.modelName));
                    IDE_LOGD("Fill opMapping model_name: %s", attr->value.modelName);
                }
                break;
            case DUMP_ATTR_MODEL_ID:
                opMappingInfo.set_model_id(attr->value.modelId);
                IDE_LOGD("Fill opMapping model_id: %u", attr->value.modelId);
                break;
            case DUMP_ATTR_STEP_ID_ADDR:
                if (attr->value.stepIdAddr != 0U) {
                    opMappingInfo.set_step_id_addr(attr->value.stepIdAddr);
                    IDE_LOGD("Fill opMapping step_id_add: 0x%llx", attr->value.stepIdAddr);
                }
                break;
            case DUMP_ATTR_ITER_PER_LOOP_ADDR:
                if (attr->value.iterPerLoopAddr != 0U) {
                    opMappingInfo.set_iterations_per_loop_addr(attr->value.iterPerLoopAddr);
                    IDE_LOGD("Fill opMapping iterations_per_loop_addr: 0x%llx", attr->value.iterPerLoopAddr);
                }
                break;
            case DUMP_ATTR_LOOP_COND_ADDR:
                if (attr->value.loopCondAddr != 0U) {
                    opMappingInfo.set_loop_cond_addr(attr->value.loopCondAddr);
                    IDE_LOGD("Fill opMapping loop_cond_addr: 0x%llx", attr->value.loopCondAddr);
                }
                break;
            case DUMP_ATTR_DUMP_STEP:
                if (attr->value.dumpStep != nullptr) {
                    opMappingInfo.set_dump_step(std::string(attr->value.dumpStep));
                    IDE_LOGD("Fill opMapping dump_step: %s", attr->value.dumpStep);
                }
                break;
            case DUMP_ATTR_STREAM_MODEL:
                // 0：静态图，不执行同步流
                synchronize = attr->value.streamModel == 0U ? false : true;
                IDE_LOGD("to synchronize stream: %d", synchronize);
                break;
            default:
                break;
        }
    }
    IDE_LOGD("dump_switch_addr: 0x%llx", static_cast<uint64_t>(reinterpret_cast<uintptr_t>(g_devMemDumpSwitch)));
    opMappingInfo.set_dump_switch_addr(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(g_devMemDumpSwitch)));
}

template <typename MappingT, typename TaskT, typename InputT, typename OutputT, typename AddressT, typename DataT>
int32_t OperatorDumper::FillOpMappingInfo(MappingT &opMappingInfo)
{
    // Set default
    opMappingInfo.clear_task();
    opMappingInfo.set_flag(AI_CPU_LOAD_FLAG);
    if (setting_.IsDumpDataStats()) {
        opMappingInfo.set_dump_data(DataT::STATS_DUMP_DATA);
    } else {
        opMappingInfo.set_dump_data(DataT::TENSOR_DUMP_DATA);
    }

    int32_t deviceId = 0;
    rtError_t rtRet = rtGetDevice(&deviceId);
    if (rtRet != RT_ERROR_NONE || deviceId < 0) {
        IDE_LOGE("rtGetDevice failed, ret 0x%X, devId: %d", rtRet, deviceId);
        return ADUMP_FAILED;
    }

    int32_t ret = FillDumpPath(opMappingInfo, deviceId);
    IDE_CTRL_VALUE_FAILED(ret == ADUMP_SUCCESS, return ret, "Fill dump path failed!");

    ret = FillDumpTask<MappingT, TaskT, InputT, OutputT, AddressT>(opMappingInfo, deviceId);
    IDE_CTRL_VALUE_FAILED(ret == ADUMP_SUCCESS, return ret, "Fill dump task failed!");
    return ADUMP_SUCCESS;
}

template <typename MappingT>
int32_t OperatorDumper::FillDumpPath(MappingT &opMappingInfo, int32_t deviceId)
{
    Path dumpPathWithDevId(setting_.GetDumpPath());
    dumpPathWithDevId.Append(std::to_string(deviceId));
    opMappingInfo.set_dump_path(dumpPathWithDevId.GetString());
    IDE_LOGI("Dump op to path %s.", dumpPathWithDevId.GetCString());
    return ADUMP_SUCCESS;
}

template <typename MappingT, typename TaskT, typename InputT, typename OutputT, typename AddressT>
int32_t OperatorDumper::FillDumpTask(MappingT &opMappingInfo, int32_t deviceId)
{
    TaskT task;
    task.mutable_op()->set_op_name(opName_);
    task.mutable_op()->set_op_type(opType_);

    uint32_t taskId = 0U;
    rtError_t rtRet = rtsGetThreadLastTaskId(&taskId);
    if (rtRet != RT_ERROR_NONE) {
        IDE_LOGE("Call rtsGetThreadLastTaskId failed, ret 0x%X", rtRet);
        return ADUMP_FAILED;
    }

    int32_t streamId = 0U;
    rtRet = rtsStreamGetId(stream_, &streamId);
    if (rtRet != RT_ERROR_NONE) {
        IDE_LOGE("Call rtsStreamGetId failed, ret 0x%X", rtRet);
        return ADUMP_FAILED;
    }

    int32_t taskIdLen = 0;
    rtRet = rtsDeviceGetCapability(deviceId, RT_FEATURE_SYSTEM_TASKID_BIT_WIDTH, &taskIdLen);
    if (rtRet != RT_ERROR_NONE) {
        IDE_LOGE("Call rtsDeviceGetCapability failed, ret 0x%X", rtRet);
        return ADUMP_FAILED;
    }
    if (taskIdLen == TASK_ID_LEN_16) {
        taskId = taskId & TASK_ID_BITS_MASK;
    }

    task.set_task_id(taskId);
    task.set_stream_id(static_cast<uint32_t>(streamId));
    IDE_LOGI("Task id is %u, stream id is %d", taskId, streamId);

    uint32_t dumpMode = setting_.GetDumpMode();
    if ((dumpMode & DUMP_MODE_OUTPUT) != 0) {
        DumpOutput<TaskT, OutputT, AddressT>(task);
    }

    if ((dumpMode & DUMP_MODE_INPUT) != 0) {
        DumpInput<TaskT, InputT, AddressT>(task);
    }

    opMappingInfo.mutable_task()->Add(std::move(task));
    return ADUMP_SUCCESS;
}

template <typename AddressT>
AddressT OperatorDumper::ConvertAddressType(const DumpTensor &dumpTensor)
{
    AddressType addressType = dumpTensor.GetAddressType();
    if (addressType == AddressType::NOTILING) {
        return AddressT::NOTILING_ADDR;
    } else if (addressType == AddressType::RAW) {
        return AddressT::RAW_ADDR;
    } else {
        return AddressT::TRADITIONAL_ADDR;
    }
}

template <typename TaskT, typename InputT, typename AddressT>
void OperatorDumper::DumpInput(TaskT &task)
{
    for (const auto &dumpTensor : inputTensors_) {
        InputT input;
        auto ir_data_type = DumpDataType::GetIrDataType(static_cast<GeDataType>(dumpTensor.GetDataType()));
        input.set_data_type(static_cast<int32_t>(ir_data_type));
        input.set_format(static_cast<int32_t>(dumpTensor.GetFormat()));

        std::vector<int64_t> shape = dumpTensor.GetShape();
        for (auto dim : shape) {
            input.mutable_shape()->add_dim(static_cast<uint64_t>(dim));
        }
        std::vector<int64_t> originShape = dumpTensor.GetOriginShape();
        for (auto dim : originShape) {
            input.mutable_origin_shape()->add_dim(static_cast<uint64_t>(dim));
        }

        size_t dumpSize = dumpTensor.GetSize();
        const void *dumpAddr = dumpTensor.GetAddress();
        input.set_size(static_cast<uint64_t>(dumpSize));
        input.set_address(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dumpAddr)));
        IDE_LOGI("Dump op(%s) input addr(%p), size(%zu).", opName_.c_str(), dumpAddr, dumpSize);
        input.set_addr_type(ConvertAddressType<AddressT>(dumpTensor));
        task.mutable_input()->Add(std::move(input));
    }
}

template <typename TaskT, typename OutputT, typename AddressT>
void OperatorDumper::DumpOutput(TaskT &task)
{
    for (const auto &dumpTensor : outputTensors_) {
        OutputT output;
        auto ir_data_type = DumpDataType::GetIrDataType(static_cast<GeDataType>(dumpTensor.GetDataType()));
        output.set_data_type(static_cast<int32_t>(ir_data_type));
        output.set_format(static_cast<int32_t>(dumpTensor.GetFormat()));
        std::vector<int64_t> shape = dumpTensor.GetShape();
        for (auto dim : shape) {
            output.mutable_shape()->add_dim(static_cast<uint64_t>(dim));
        }
        std::vector<int64_t> originShape = dumpTensor.GetOriginShape();
        for (auto dim : originShape) {
            output.mutable_origin_shape()->add_dim(static_cast<uint64_t>(dim));
        }

        size_t dumpSize = dumpTensor.GetSize();
        const void *dumpAddr = dumpTensor.GetAddress();
        output.set_size(static_cast<uint64_t>(dumpSize));
        output.set_address(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dumpAddr)));
        IDE_LOGI("Dump op(%s) output addr(%p), size(%zu).", opName_.c_str(), dumpAddr, dumpSize);
        output.set_addr_type(ConvertAddressType<AddressT>(dumpTensor));
        task.mutable_output()->Add(std::move(output));
    }
}

template <typename MappingT>
int32_t OperatorDumper::LaunchDumpKernal(MappingT &opMappingInfo, bool synchronize) const
{
    std::string protoMsg;
    const size_t protoSize = opMappingInfo.ByteSizeLong();
    const bool ret = opMappingInfo.SerializeToString(&protoMsg);
    if ((!ret) || (protoSize == 0U)) {
        IDE_LOGE("Serialize proto msg failed, size is %zu", protoSize);
        return ADUMP_FAILED;
    }

    void *protoMsgDevMem = DumpMemory::CopyHostToDevice(protoMsg.c_str(), static_cast<uint64_t>(protoSize));
    IDE_CTRL_VALUE_FAILED(protoMsgDevMem != nullptr, return ADUMP_FAILED,
        "Copy proto msg to device failed! size: %zu", protoSize);
    if (synchronize) {
        DEVICE_RT_MEMORY_GUARD(protoMsgDevMem);
    } else {
        g_devMemProtoInfo.push_back(protoMsgDevMem);
    }

    void *protoMsgSizeDevMem = DumpMemory::CopyHostToDevice(&protoSize, static_cast<uint64_t>(sizeof(size_t)));
    IDE_CTRL_VALUE_FAILED(protoMsgSizeDevMem != nullptr, return ADUMP_FAILED,
        "Copy proto msg size to device failed! size: %zu", protoSize);
    if (synchronize) {
        DEVICE_RT_MEMORY_GUARD(protoMsgSizeDevMem);
    } else {
        g_devMemProtoInfo.push_back(protoMsgSizeDevMem);
    }

    return LaunchDumpKernal(protoMsgDevMem, protoMsgSizeDevMem, synchronize);
}

int32_t OperatorDumper::LaunchDumpKernal(const void *const protoMsgDevMem,
    const void *const protoMsgSizeDevMem, bool synchronize) const
{
    constexpr uint32_t ioAddrNum = 2U;
    constexpr uint32_t argSize = sizeof(aicpu::AicpuParamHead) + (ioAddrNum * sizeof(uint64_t));
    uint8_t args[argSize] = {};

    // fill head
    aicpu::AicpuParamHead *paramHead = reinterpret_cast<aicpu::AicpuParamHead *>(args);
    paramHead->length = argSize;
    paramHead->ioAddrNum = ioAddrNum;

    // fill body
    constexpr size_t protoMsgOffset = sizeof(aicpu::AicpuParamHead);
    constexpr size_t protoMsgSizeOffset = sizeof(aicpu::AicpuParamHead) + sizeof(uint64_t);
    uint64_t protoMsgDevAddr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(protoMsgDevMem));
    uint64_t protoMsgSizeDevAddr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(protoMsgSizeDevMem));

    // use memcpy to avoid 'uint64_t type 8 byte alignment requires'
    const auto cpyMsg = memcpy_s(&args[protoMsgOffset], sizeof(uint64_t), &protoMsgDevAddr, sizeof(uint64_t));
    const auto cpySize = memcpy_s(&args[protoMsgSizeOffset], sizeof(uint64_t), &protoMsgSizeDevAddr, sizeof(uint64_t));
    IDE_CTRL_VALUE_FAILED(cpyMsg == EOK && cpySize == EOK, return ADUMP_FAILED, "Copy addr to args failed.");

    rtArgsEx_t argsInfo = {};
    argsInfo.args = reinterpret_cast<void *>(args);
    argsInfo.argsSize = argSize;
    // launch dump op
    rtError_t rtRet = rtCpuKernelLaunchWithFlag(nullptr, DUMP_KERNAL_OP_NAME, 1U, &argsInfo, nullptr, stream_, 0U);
    if (rtRet != RT_ERROR_NONE) {
        IDE_LOGE("rtCpuKernelLaunchWithFlag failed, ret: 0x%X", rtRet);
        return ADUMP_FAILED;
    }

    if (synchronize) {
        rtRet = rtStreamSynchronize(stream_);
        IDE_CTRL_VALUE_FAILED(rtRet == RT_ERROR_NONE, return ADUMP_FAILED,
            "rtStreamSynchronize failed, ret: 0x%X", rtRet);
    }

    IDE_LOGI("Kernel launch dump op %s success", opName_.c_str());
    return ADUMP_SUCCESS;
}
} // namespace Adx
