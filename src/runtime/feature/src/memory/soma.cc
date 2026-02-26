/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 * Description: Stream Ordered Memory Allocator
 */
 
#include "soma.hpp"
 
namespace cce {
namespace runtime {

// std::unique_ptr<Driver> SomaApi::drv_(NpuDriver::Instance_());

rtError_t SomaApi::StreamMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps)
{
    // 先查询是否存在设备
    rtMemPoolProps curPoolProps = *poolProps;
    size_t freeSize;
    size_t totalSize;
    uint32_t phyDevId;
    std::unique_ptr<Driver> drv_(NpuDriver::Instance_());
    rtError_t error = Runtime::Instance()->ChgUserDevIdToDeviceId(curPoolProps.devId, &phyDevId, false);
    ERROR_RETURN_MSG_INNER(error, "Convert user devId to physical devId failed! userDevId=%u, error Code=%u!",
        curPoolProps.devId, static_cast<uint32_t>(error));
    
    error = drv_->MemGetInfoEx(phyDevId, RT_MEMORYINFO_HBM, &freeSize, &totalSize);
    ERROR_RETURN_MSG_INNER(error, "Get device totalSize failed, deviceId=%u, retCode=%#x!",
        phyDevId, static_cast<uint32_t>(error));
 
    SegmentManager *retMemPool = nullptr;
    error = SomaApi::CreateMemPool(curPoolProps, totalSize, retMemPool);
    ERROR_RETURN(error, "Failed to create MemPool, size=%zu, error code=%u", curPoolProps.maxSize, error);
 
    RT_LOG(RT_LOG_DEBUG, "Allocate segment with basePtr %p and size %zu.", retMemPool->PoolSegAddr(), retMemPool->PoolSize());
    error = drv_->StreamMemPoolCreate(retMemPool->DeviceId(), retMemPool->MemPoolId(),
        retMemPool->PoolSegAddr(), retMemPool->PoolSize(), false);
    if (error != RT_ERROR_NONE) {
        (void)SomaApi::DestroyMemPool(retMemPool);
        RT_LOG(RT_LOG_ERROR, "Failed to create memory pool in driver.");
        return error;
    }

    *memPool = RtPtrToPtr<rtMemPool_t>(retMemPool);
    RT_LOG(RT_LOG_DEBUG, "Stream mem pool create success, memPool=%p.", memPool);
    return RT_ERROR_NONE;
}
 
rtError_t SomaApi::StreamMemPoolDestroy(const rtMemPool_t memPool)
{
    rtError_t error;
    SegmentManager *delMemPool = RtPtrToPtr<SegmentManager*>(memPool);
    std::unique_ptr<Driver> drv_(NpuDriver::Instance_());
    // NpuDriver drv_;

    error = SomaApi::CheckMemPool(delMemPool);
    ERROR_RETURN(error, "Failed to destroy memPoolId=%p", delMemPool);
    error = drv_->StreamMemPoolDestroy(delMemPool->DeviceId(), delMemPool->MemPoolId());
    ERROR_RETURN(error, "Failed to destroy memPoolId in device, deviceId=",
        delMemPool->DeviceId(), delMemPool->MemPoolId());
    (void)SomaApi::DestroyMemPool(delMemPool);
    return error;
}
 
rtError_t SomaApi::StreamMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    if (PoolRegistry::Instance().QueryMemPool(RtPtrToPtr<SegmentManager *>(memPool)) == false) {
        RT_LOG(RT_LOG_ERROR, "Memory pool is not created.");
        return RT_ERROR_INVALID_VALUE;
    }
    return RtPtrToPtr<SegmentManager *>(memPool)->SetAttribute(attr, value);
}

rtError_t SomaApi::StreamMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value)
{
    if (PoolRegistry::Instance().QueryMemPool(RtPtrToPtr<SegmentManager *>(memPool)) == false) {
        RT_LOG(RT_LOG_ERROR, "Memory pool is not created.");
        return RT_ERROR_INVALID_VALUE;
    }
    return RtPtrToPtr<SegmentManager *>(memPool)->GetAttribute(attr, value);
}
 
}
}