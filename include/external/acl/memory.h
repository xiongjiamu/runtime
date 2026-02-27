/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
 
#ifndef INC_EXTERNAL_ACL_MEMORY_H_
#define INC_EXTERNAL_ACL_MEMORY_H_
 
#include <stdint.h>
#include <stddef.h>
#include "acl_base.h"
// #include "acl/acl_rt.h"
 
#ifdef __cplusplus
extern "C" {
#endif
 
typedef void *aclrtMemPool;
 
/**
 * @ingroup AscendCL
 * @brief asynchronous allocate memory from specified memory pool
 *
 * @param ptr [OUT]       pointer to the device memory address allocated from memory pool
 * @param size [IN]          size of memory to allocate (unit: bytes, must be greater than 0)
 * @param memPool [IN]     unique ID of the target memory pool
 * @param stream [IN]      stream ID for asynchronous memory allocation operation
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval OtherValues Failure
 */
ACL_FUNC_VISIBILITY aclError aclrtMemPoolMallocAsync(void **ptr,
                                                      size_t size,
                                                      aclrtMemPool memPool,
                                                      aclrtStream stream);
 
/**
* @ingroup AscendCL
* @brief Asynchronous free memory from mempool
*
* @param ptr [IN]         address pointer of the memory to be released
* @param stream [IN]      asynchronized task stream
*
* @retval ACL_SUCCESS The function is successfully executed.
* @retval OtherValues Failure
*/
ACL_FUNC_VISIBILITY aclError aclrtMemPoolFreeAsync(void *ptr,
                                                   aclrtStream stream);
 
typedef enum aclrtMemPoolAttr{
    /**
     * （值类型 = int）
     * 允许 aclrtMemAllocAsync（或 aclrtMemPoolMallocAsync）重用在其他流上异步释放的内存，
     * 只要分配流和释放动作之间存在事件依赖关系。
     * 事件或空流交互可建立所需依赖。（默认启用）
     */
    ACLRT_MEM_POOL_REUSE_FOLLOW_EVENT_DEPENDENCIES = 0x1,
    /**
     * （值类型 = int）
     * 允许在没有任何依赖关系的情况下重用已完全释放的内存（机会性重用）。
     * （默认启用）
     */
    ACLRT_MEM_POOL_REUSE_ALLOW_OPPORTUNISTIC = 0x2,
    /**
     * （值类型 = int）
     * 允许 aclrtMemAllocAsync 插入新的流依赖，以建立复用
     * 由aclrtFreeAsync 释放出的内存所需的流序关系。（默认启用）
     */
    ACLRT_MEM_POOL_REUSE_ALLOW_INTERNAL_DEPENDENCIES = 0x3,
    /**
     * （值类型 = uint64_t）
     * 内存池在尝试将多余内存还给操作系统前要保留的字节数。
     * 当池持有的空闲内存超过此阈值时，在下一次流/事件/上下文同步时会尝试释放。
     * （默认 0，表示不保留）
     */
    ACLRT_MEM_POOL_ATTR_RELEASE_THRESHOLD = 0x4,
    /**
     * （值类型 = uint64_t）
     * 当前内存池从系统申请的内存总量（只读）。
     */
    ACLRT_MEM_POOL_ATTR_RESERVED_MEM_CURRENT = 0x5,
    /**
     * （值类型 = uint64_t）
     * 内存池从系统申请的内存量的历史峰值。只能重置为 0（只读）??只读怎么还能重置。
     */
    ACLRT_MEM_POOL_ATTR_RESERVED_MEM_HIGH = 0x6,
    /**
     * （值类型 = uint64_t）
     * 当前应用实际正在使用的内存池内存量（字节数）（只读）。
     */
    ACLRT_MEM_POOL_ATTR_USED_MEM_CURRENT = 0x7,
    /**
     * （值类型 = uint64_t）
     * 应用使用的内存池内存量的历史峰值。只能重置为 0（只读）。
     */
    ACLRT_MEM_POOL_ATTR_USED_MEM_HIGH = 0x8
} aclrtMemPoolAttr;
 
typedef enum aclrtGraphMemAttributeType{
    aclrtGraphMemAttrReservedMemCurrent = 0x0,
    aclrtGraphMemAttrReservedMemHigh = 0x1,
    aclrtGraphMemAttrUsedMemCurrent = 0x2,
    aclrtGraphMemAttrUsedMemHigh = 0x3
} aclrtGraphMemAttributeType;
 
typedef struct {
    uint32_t rtDevAttrMemoryPoolsSupported : 1;              // 设备是否支持异步内存API
    uint32_t rtDevAttrMemoryPoolSupportedHandleTypes : 1;    // 内存池基于IPC所支持的句柄类型
    uint32_t rtDevAttrHostNumaMemoryPoolsSupported : 1;      // 设备是否支持在HOST NUMA使用内存池API
    uint32_t rtDevAttrHostMemoryPoolsSupported : 1;          // 设备是否支持在HOST使用内存池API
    uint32_t reserved : 28;                                  // 剩余28bit
} aclrtDeviceAttr;
 
typedef enum aclrtMemAttr {
    ACL_DDR_MEM,
    ACL_HBM_MEM,
    ACL_DDR_MEM_HUGE,
    ACL_DDR_MEM_NORMAL,
    ACL_HBM_MEM_HUGE,
    ACL_HBM_MEM_NORMAL,
    ACL_DDR_MEM_P2P_HUGE,
    ACL_DDR_MEM_P2P_NORMAL,
    ACL_HBM_MEM_P2P_HUGE,
    ACL_HBM_MEM_P2P_NORMAL,
    ACL_HBM_MEM_HUGE1G,
    ACL_HBM_MEM_P2P_HUGE1G,
    ACL_MEM_NORMAL,
    ACL_MEM_HUGE,
    ACL_MEM_HUGE1G,
    ACL_MEM_P2P_NORMAL,
    ACL_MEM_P2P_HUGE,
    ACL_MEM_P2P_HUGE1G,
} aclrtMemAttr;
 
typedef enum aclrtMemAllocationType {
    ACL_MEM_ALLOCATION_TYPE_PINNED = 0,
} aclrtMemAllocationType;
 
typedef enum aclrtMemLocationType {
    ACL_MEM_LOCATION_TYPE_HOST = 0, /**< reserved enum, current version not support */
    ACL_MEM_LOCATION_TYPE_DEVICE,
    ACL_MEM_LOCATION_TYPE_UNREGISTERED,
    ACL_MEM_LOCATION_TYPE_HOST_NUMA = 4, /*alloc host memeory via NUMA ID */
} aclrtMemLocationType;
 
typedef struct aclrtMemLocation {
    uint32_t id;
    aclrtMemLocationType type;
} aclrtMemLocation;
 
typedef struct aclrtPtrAttributes {
    aclrtMemLocation location;
    uint32_t pageSize;
    uint32_t rsv[4];
} aclrtPtrAttributes;
 
typedef struct aclrtMemUsageInfo {
    char name[32];
    uint64_t curMemSize;
    uint64_t memPeakSize;
    size_t reserved[8];
} aclrtMemUsageInfo;
 
typedef enum aclrtMemHandleType {
    ACL_MEM_HANDLE_TYPE_NONE = 0x0,
    ACL_MEM_HANDLE_TYPE_FABRIC = 0x1,
    ACL_MEM_HANDLE_TYP_POSIX = 0x2,    /* 允许通过 POSIX 文件描述符导出内存（仅 POSIX 系统支持），类型为 int */
    ACL_MEM_HANDLE_TYPE_MAX = 0x3
} aclrtMemHandleType;
 
typedef enum aclrtMemSharedHandleType {
    ACL_MEM_SHARE_HANDLE_TYPE_DEFAULT = 0x1,
    ACL_MEM_SHARE_HANDLE_TYPE_FABRIC = 0x2,
} aclrtMemSharedHandleType;
 
typedef struct aclrtMemFabricHandle {
    uint8_t data[128];
} aclrtMemFabricHandle;
 
typedef struct aclrtPhysicalMemProp {
    aclrtMemHandleType handleType;
    aclrtMemAllocationType allocationType;
    aclrtMemAttr memAttr;
    aclrtMemLocation location;
    uint64_t reserve;
} aclrtPhysicalMemProp;
 
typedef struct {
    aclrtMemAllocationType allocType;  // 只能是pin
    aclrtMemHandleType handleType;     // 有两类
    aclrtMemLocation location;
    size_t maxSize;
    unsigned char reserved[32];
} aclrtMemPoolProps;
 
typedef struct {
    int shareId;
    int shareDevid;
    size_t size;
    unsigned char reserve[48];
} aclrtMemPoolPtrExportData;
 
/**
 * @ingroup AscendCL
 * @brief Create new memory pool
 *
 * @param poolProps [IN] the memory pool parameters
 * @param memPool [OUT] pointer to memory pool handle
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval OtherValues Failure
 */
ACL_FUNC_VISIBILITY aclError aclrtMemPoolCreate(aclrtMemPool *memPool, const aclrtMemPoolProps *poolProps);
 
/**
 * @ingroup AscendCL
 * @brief Destroy the memory pool
 *
 * @param memPool [IN] virtual mem pool handle
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval OtherValues Failure
 */
ACL_FUNC_VISIBILITY aclError aclrtMemPoolDestroy(const aclrtMemPool memPool);
 
/**
 * @ingroup AscendCL
 * @brief Set specific attribute of the memory pool
 *
 * @param memPool [IN] virtual mem pool handle
 * @param attr [IN] the Memory pool attribute to be modified
 * @param value [IN] the value to be modified
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval OtherValues Failure
 */
ACL_FUNC_VISIBILITY aclError aclrtMemPoolSetAttr(aclrtMemPool memPool, aclrtMemPoolAttr attr, void *value);
 
/**
 * @ingroup AscendCL
 * @brief Get specific attribute of the memory pool
 *
 * @param memPool [IN] virtual mem pool handle
 * @param attr [IN] the Memory pool attribute to be obtained
 * @param value [OUT] the value to be obtained
 *
 * @retval ACL_SUCCESS The function is successfully executed.
 * @retval OtherValues Failure
 */
ACL_FUNC_VISIBILITY aclError aclrtMemPoolGetAttr(aclrtMemPool memPool, aclrtMemPoolAttr attr, void *value);
 
 
#ifdef __cplusplus
}
#endif
 
#endif // INC_EXTERNAL_ACL_MEMORY_H_