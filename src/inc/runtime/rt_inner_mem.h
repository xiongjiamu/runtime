/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCE_RUNTIME_RT_INNER_MEM_H
#define CCE_RUNTIME_RT_INNER_MEM_H

#include "base.h"

#if defined(__cplusplus)
extern "C" {
#endif


typedef struct {
    uint32_t side;
    uint32_t devId;
    rtDrvMemHandleType handleType;
    size_t maxSize;
    uint64_t reserve;
} rtMemPoolProps;

typedef void *rtMemPool_t;

typedef enum rtMemPoolAttr {
    rtMemPoolReuseFollowEventDependencies = 0x1,
    rtMemPoolReuseAllowOpportunistic = 0x2,
    rtMemPoolReuseAllowInternalDependencies = 0x3,
    rtMemPoolAttrReleaseThreshold = 0x4,
    rtMemPoolAttrReservedMemCurrent = 0x5,
    rtMemPoolAttrReservedMemHigh = 0x6,
    rtMemPoolAttrUsedMemCurrent = 0x7,
    rtMemPoolAttrUsedMemHigh = 0x8
} rtMemPoolAttr;

typedef enum rtGraphMemAttributeType {
    rtGraphMemAttrReservedMemCurrent = 0x0,
    rtGraphMemAttrReservedMemHigh = 0x1,
    rtGraphMemAttrUsedMemCurrent = 0x2,
    rtGraphMemAttrUsedMemHigh = 0x3
} rtGraphMemAttributeType;

typedef enum rtMemPoolReleaseFlag {
    rtMemPoolReleaseFlagSingle = 0x0,
    rtMemPoolReleaseFlagForce = 0x1,
    rtMemPoolReleaseFlagAll = 0x2
} rtMemPoolReleaseFlag;

typedef enum {
    rtMemLocationTypeInvalid = 0,
    rtMemLocationTypeDevice = 1,
    rtMemLocationTypeHost = 2,
    rtMemLocationTypeHostNuma = 3,
    rtMemLocationTypeHostNumaCurrent = 4,
    rtMemLocationTypeMax
} rtMemManagedLocationType;

typedef struct {
    rtMemManagedLocationType type;
    int32_t id;
} rtMemManagedLocation;

/**
* @ingroup rt_mem
* @brief Create new memory pool.
* @param [IN] poolProps The memory pool parameters.
* @param [OUT] memPool Pointer to memory pool handle.
* @return RT_ERROR_NONE for ok
* @return RT_ERROR_INVALID_VALUE for error input
*/
RTS_API rtError_t rtMemPoolCreate(rtMemPool_t *memPool, const rtMemPoolProps *poolProps);

/**
* @ingroup rt_mem
* @brief Destroy the memory pool.
* @param [IN] memPool Virtual mem pool handle.
* @return RT_ERROR_NONE for ok
* @return RT_ERROR_INVALID_VALUE for error input
*/
RTS_API rtError_t rtMemPoolDestroy(const rtMemPool_t memPool);

/**
* @ingroup rt_mem
* @brief Set specific attribute of the memory pool.
* @param [IN] memPool Virtual mem pool handle.
* @param [IN] attr The Memory pool attribute to be modified.
* @param [IN] value The value to be modified.
* @return RT_ERROR_NONE for ok
* @return RT_ERROR_INVALID_VALUE for error input
*/
RTS_API rtError_t rtMemPoolSetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);

/**
* @ingroup rt_mem
* @brief Get specific attribute of the memory pool.
* @param [IN] memPool Virtual mem pool handle.
* @param [IN] attr The Memory pool attribute to be obtained.
* @param [OUT] value The value to be obtained.
* @return RT_ERROR_NONE for ok
* @return RT_ERROR_INVALID_VALUE for error input
*/
RTS_API rtError_t rtMemPoolGetAttr(rtMemPool_t memPool, rtMemPoolAttr attr, void *value);

/**
 * @ingroup dvrt_mem
 * @brief get start address and size of memory block
 * @param  [in] ptr Address whithin a certain memory block range
 * @param  [out] pbase Start address of the memory block
 * @param  [out] psize Size of th memory block
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 * @return RT_ERROR_DRV_ERR for driver error
 */
RTS_API rtError_t rtMemGetAddressRange(void *ptr, void **pbase, size_t *psize);

/**
 * @ingroup dvrt_mem
 * @brief Prefetch memory to device
 * @param devPtr [IN]   Device memory address
 * @param len [IN]  Size of the memory
 * @param devId [IN]  Physical id
 * @return RT_ERROR_NONE for ok
 * @return RT_ERROR_INVALID_VALUE for error input
 * @return RT_ERROR_DRV_ERR for driver error
 */
RTS_API rtError_t rtMemPrefetchToDevice(void *devPtr, uint64_t len, int32_t devId);

/**
 * @ingroup rt_mem
 * @brief This command is used to asynchronously prefetch memory from host to device or from device to host.
 * @param [in] ptr      address of the memory which will be prefetched.
 * @param [in] size     prefetched memory size (in byte).
 * @param [in] location preferched target location.
 * @param [in] flags    reserved para, currently need to be set to 0.
 * @param [out] stream  prefetched memory which is taken out in stream format.
 * @return RT_ERROR_NONE : success
 * @return RT_ERROR_XXX : fail
 */
RTS_API rtError_t rtMemManagedPrefetchAsync(const void* ptr, size_t size, rtMemManagedLocation location,
    uint32_t flags, rtStream_t stream);

/**
 * @ingroup rt_mem
 * @brief This command is used to batch asynchronously prefetch memory from host to device or from device to host.
 * @param [in] ptrs             address of the memory which will be prefetched.
 * @param [in] sizes            prefetched memory size (in byte).
 * @param [in] count            prefetched memory block number.
 * @param [in] prefetchLocs     preferched target location . 
 * @param [in] prefetchLocIdxs  reserved para, currently need to be set to 0.
 * @param [in] numPrefetchLocs  
 * @param [in] flags            
 * @param [out] stream          prefetched memory which is taken out in stream format.
 * @return RT_ERROR_NONE : success
 * @return RT_ERROR_XXX : fail
 */
RTS_API rtError_t rtMemManagedPrefetchBatchAsync(const void** ptrs, size_t* sizes, size_t count,
    rtMemManagedLocation* prefetchLocs, size_t* prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags,
    rtStream_t stream);

#if defined(__cplusplus)
}
#endif
#endif // CCE_RUNTIME_RT_INNER_MEM_H
