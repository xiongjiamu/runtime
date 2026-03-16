/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "context_manage.hpp"
#include "context.hpp"
#include "runtime.hpp"
#include "raw_device.hpp"
#include "capture_model_utils.hpp"
#include "device_snapshot.hpp"

namespace cce {
namespace runtime {
namespace {
ContextDataManage &GetContextDataManage()
{
    static ContextDataManage &g_ctxMan = ContextDataManage::Instance();
    return g_ctxMan;
}

rtError_t PreProcessBackup()
{
    // 做device同步，确保已经没有任务在执行
    rtError_t ret = RT_ERROR_CONTEXT_NULL;
    ContextDataManage &g_ctxMan = GetContextDataManage();
    const ReadProtect wp(&(g_ctxMan.GetSetRwLock()));
    for (Context *const ctx : g_ctxMan.GetSetObj()) {
        ret = ctx->Synchronize(-1); // -1表示永不超时
        ERROR_RETURN(ret, "Synchronize failed, ret=%#x.", ret);
    }
    return ret;
}

rtError_t DeviceRestore()
{
    // 先重新打开所有device
    for (int32_t devId = 0; devId < static_cast<int32_t>(RT_MAX_DEV_NUM); ++devId) {
        Device *dev = Runtime::Instance()->GetDevice(devId, 0U);
        if (dev == nullptr) {
            continue;
        }

        const rtError_t ret = dev->ReOpen();
        if (ret == RT_ERROR_DRV_NOT_SUPPORT) {
            return ret;
        }
        ERROR_RETURN(ret, "DeviceOpen failed, ret=%#x, devId=%d.", ret, devId);
    }

    // 恢复进程上所有的页表信息
    return NpuDriver::ProcessResRestore();
}

rtError_t ResourceRestore()
{
    rtError_t ret = RT_ERROR_CONTEXT_NULL;
    {
        ContextDataManage &g_ctxMan = GetContextDataManage();
        const ReadProtect wp(&(g_ctxMan.GetSetRwLock()));
        // 重新申请所有ctx上的stream id/event id/notify id
        for (Context *const ctx : g_ctxMan.GetSetObj()) {
            ret = ctx->StreamsTaskClean();
            ERROR_RETURN(ret, "clean stream, ret=%#x.", ret);
            ret = ctx->StreamsRestore();
            ERROR_RETURN(ret, "Realloc stream id failed, ret=%#x.", ret);
        }
    }

    // 重新下发device上的配置任务，需要在stream上下发任务，因此必须在stream恢复之后做
    for (int32_t devId = 0; devId < static_cast<int32_t>(RT_MAX_DEV_NUM); ++devId) {
        Device *dev = Runtime::Instance()->GetDevice(devId, 0U);
        if (dev == nullptr) {
            continue;
        }
        ret = dev->EventsReAllocId();
        ERROR_RETURN(ret, "Realloc event id failed, ret=%#x.", ret);

        ret = dev->NotifiesReAllocId();
        ERROR_RETURN(ret, "Realloc notify id failed, ret=%#x.", ret);
 
        ret = dev->ResourceRestore();
        ERROR_RETURN(ret, "Device resource restore failed, devId=%d, ret=%#x.", devId, ret);
        
        ret = dev->EventExpandingPoolRestore();
        ERROR_RETURN(ret, "EventexpandingPool restore failed, devId=%d, ret=%#x.", devId, ret);
    }
    return ret;
}
}  // namespace

rtError_t ContextManage::SnapShotProcessBackup()
{
    rtError_t ret = PreProcessBackup();
    ERROR_RETURN(ret, "PreProcessBackup failed, ret=%#x.", ret);

    for (uint32_t devId = 0; devId < static_cast<uint32_t>(RT_MAX_DEV_NUM); devId++) {
        Device *dev = Runtime::Instance()->GetDevice(devId, 0U);
        if (dev == nullptr) {
            continue;
        }
        ret = ModelBackup(static_cast<int32_t>(devId));
        COND_RETURN_WITH_NOLOG(ret != RT_ERROR_NONE, ret);
    }

    // 申请host内存，保存所有launch过的算子.o
    Runtime::Instance()->SaveModule();

    // driver备份
    return NpuDriver::ProcessResBackup();
}

rtError_t ContextManage::AclGraphRestore(Device * const dev)
{
    RT_LOG(RT_LOG_INFO, "Start to restore aclgraph.");
    NULL_PTR_RETURN(dev, RT_ERROR_DEVICE_NULL);
    const int32_t deviceId = dev->Id_();
    auto mdlList = std::make_unique<rtModelList_t>();
    NULL_PTR_RETURN(mdlList, RT_ERROR_MEMORY_ALLOCATION);
    DeviceGetModelList(deviceId, mdlList.get());
    COND_RETURN_DEBUG((mdlList->mdlNum == 0U),
        RT_ERROR_NONE, "No model needs to be restore, devId=%d.", deviceId);

    Driver *drv = dev->Driver_();
    const uint32_t tsId = dev->DevGetTsId();

    for (uint32_t i = 0; i < mdlList->mdlNum; i ++) {
        Model *mdl = RtPtrToPtr<Model *>(mdlList->mdls[i]);
        // 只恢复扩流场景的mode
        if (mdl->GetModelType() != ModelType::RT_MODEL_CAPTURE_MODEL) {
            continue;
        }
        CaptureModel *capMdl = dynamic_cast<CaptureModel *>(mdl);
        if (capMdl == nullptr) {
            RT_LOG(RT_LOG_WARNING, "Dynamic cast to CaptureModel failed, modelId=%u.", mdl->Id_());
            continue;
        }
        if (capMdl->IsSoftwareSqEnable() && capMdl->IsCaptureFinish()) {
            // 恢复modelID
            rtError_t err = drv->ReAllocResourceId(deviceId, tsId, 0U, mdl->Id_(), DRV_MODEL_ID);
            ERROR_RETURN(err, "Realloc modelId failed, deviceId=%u, tsId=%u, retCode=%#x!",
                deviceId, tsId, static_cast<uint32_t>(err));
            
            err = capMdl->RestoreForSoftwareSq(dev);
            ERROR_RETURN(err, "Restore capture model failed, deviceId=%u, tsId=%u, retCode=%#x!",
                deviceId, tsId, static_cast<uint32_t>(err));
        }
    }
    
    rtError_t err = dev->RestoreSqCqPool();
    ERROR_RETURN(err, "Restore SqCqPool failed, deviceId=%u, retCode=%#x!",
                deviceId, static_cast<uint32_t>(err));
    return RT_ERROR_NONE;
}

rtError_t ContextManage::SnapShotProcessRestore()
{
    RT_LOG(RT_LOG_INFO, "start to restore resource");
    rtError_t ret = DeviceRestore();
    if (ret == RT_ERROR_DRV_NOT_SUPPORT) {
        return ret;
    }
    ERROR_RETURN(ret, "DeviceRestore failed, ret=%#x.", ret);

    ret = ResourceRestore();
    ERROR_RETURN(ret, "Resource Restore failed, ret=%#x.", ret);
    for (uint32_t devId = 0; devId < static_cast<uint32_t>(RT_MAX_DEV_NUM); devId++) {
        Device *dev = Runtime::Instance()->GetDevice(devId, 0U);
        if (dev == nullptr) {
            continue;
        }

        DeviceSnapshot *deviceSnapShot = dev->GetDeviceSnapShot();
        NULL_PTR_RETURN_MSG(deviceSnapShot, RT_ERROR_MEMORY_ALLOCATION);

        ret = deviceSnapShot->OpMemoryRestore();
        ERROR_RETURN(ret, "memory restore failed, ret=%#x, devId=%u", static_cast<uint32_t>(ret), devId);

        ret = deviceSnapShot->ArgsPoolRestore();
        ERROR_RETURN(ret, "args pool addr restore failed, ret=%#x, devId=%u", static_cast<uint32_t>(ret), devId);

        ret = ModelRestore(static_cast<int32_t>(devId));
        ERROR_RETURN(ret, "ModelRestore failed, ret=%#x, devId=%u.", static_cast<uint32_t>(ret), devId);

        ret = AclGraphRestore(dev);
        ERROR_RETURN(ret, "AclGraph restore failed, ret=%#x, devId=%u.", static_cast<uint32_t>(ret), devId);

        dev->ArgLoader_()->RestoreAiCpuKernelInfo();
    }

    // kernel info restore
    ret = Runtime::Instance()->RestoreModule();
    ERROR_RETURN(ret, "Module Restore failed, ret=%#x.", static_cast<uint32_t>(ret));
    RT_LOG(RT_LOG_INFO, "the resource is restored successfully");
    return RT_ERROR_NONE;
}

rtError_t ContextManage::SinkTaskMemoryBackup(const int32_t devId)
{
    Device *dev = Runtime::Instance()->GetDevice(static_cast<uint32_t>(devId), 0U);
    COND_RETURN_ERROR((dev == nullptr), RT_ERROR_DEVICE_NULL, "Get dev nullptr, devId=%d", devId);
    DeviceSnapshot *deviceSnapShot = dev->GetDeviceSnapShot();
    NULL_PTR_RETURN_MSG(deviceSnapShot, RT_ERROR_MEMORY_ALLOCATION);
    const rtError_t error = deviceSnapShot->OpMemoryBackup();
    ERROR_RETURN(error, "memcpy back up failed, retCode=%#x.", error);
    return error;
}
}  // namespace runtime
}  // namespace cce
