# PR #1822 ACL Errmsg整改 - 测试验收交付文档

## 一、整改概述

| 项目 | 内容 |
|------|------|
| **PR编号** | #1822 |
| **关联Issue** | https://gitcode.com/cann/runtime/issues/458 |
| **整改目标** | 优化Error Msg可读性，用户类错误使用EH0001~EH0014 |
| **变更文件** | 33个 |
| **新增行数** | 1583行 |
| **删除行数** | 817行 |

---

## 二、新增错误码定义（7个）

| 错误码 | 错误消息格式 | 适用场景 |
|--------|--------------|----------|
| **EH0007** | `%s failed because value %s for parameter %s is invalid. Expected value: %s.` | 参数值非法（可给出期望值） |
| **EH0008** | `%s failed because %s cannot be a NULL pointer.` | 空指针参数（函数执行失败） |
| **EH0009** | `%s failed. Value %s for parameter %s is invalid. Reason: %s.` | 参数值非法（无法给出期望值） |
| **EH0010** | `Failed to allocate %s bytes host memory for ACL.` | 内存分配失败 |
| **EH0011** | `The current system or device does not support %s.` | 系统/设备不支持 |
| **EH0012** | `%s execution failed because %s is not supported.` | 执行失败不支持 |
| **EH0013** | `%s failed. Reason: Standard function %s failed. [Errno %s] %s. %s` | 标准函数失败 |

---

## 三、修改文件与ACL接口对应清单

### 1. 内存管理模块（memory.cpp） - **40个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtMalloc | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| aclrtFree | 空指针检查 | EH0002 |
| aclrtMemcpy | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtMemcpyAsync | 参数值非法 | EH0007 |
| aclrtMemset | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtMallocHost | 内存分配失败 | EH0010 |
| aclrtFreeHost | 空指针检查 | EH0002 |
| aclrtMallocCached | 内存分配失败 | EH0010 |
| aclrtMallocWithCfg | 参数值非法 + 内存分配失败 | EH0007/EH0010 |
| aclrtMallocAlign32 | 内存分配失败 | EH0010 |
| aclrtPointerGetAttributes | 空指针检查 | EH0002 |
| aclrtMemManagedGetAttr | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtHostRegister | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtHostUnregister | 空指针检查 | EH0002 |
| aclrtDeviceCanAccessPeer | 参数值非法 | EH0007 |
| aclrtDeviceEnablePeerAccess | 参数值非法 | EH0007 |
| aclrtDeviceDisablePeerAccess | 参数值非法 | EH0007 |
| aclrtGetMemInfo | 空指针检查 | EH0002 |
| aclrtMemcpy2d | 参数值非法 | EH0007 |
| aclrtMemcpy2dAsync | 参数值非法 | EH0007 |
| aclrtReserveMemAddress | 参数值非法 | EH0007 |
| aclrtReleaseMemAddress | 参数值非法 | EH0007 |
| aclrtMallocPhysical | 参数值非法 + 内存分配失败 | EH0007/EH0010 |
| aclrtFreePhysical | 参数值非法 | EH0007 |
| aclrtMapMem | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtUnmapMem | 参数值非法 | EH0007 |
| aclrtMemGetAccess | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtMemAllocManaged | 内存分配失败 | EH0010 |
| aclrtMemManagedAdvise | 参数值非法 | EH0007 |
| aclrtMemFlush | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtMemInvalidate | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtHostGetDevicePointer | 空指针检查 | EH0002 |
| aclrtHostMemMapCapabilities | 空指针检查 | EH0002 |
| aclrtFreeWithDevSync | 空指针检查 | EH0002 |
| aclrtFreeHostWithDevSync | 空指针检查 | EH0002 |
| aclrtMemcpyAsyncWithCondition | 参数值非法 | EH0007 |
| aclrtMemsetAsync | 参数值非法 | EH0007 |
| aclrtGetMemUsageInfo | 空指针检查 | EH0002 |
| aclrtMemExportToShareableHandle | 参数值非法 | EH0007 |
| aclrtMallocHostWithCfg | 参数值非法 + 内存分配失败 | EH0007/EH0010 |

---

### 2. Context模块（context.cpp） - **13个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtCreateContext | 内存分配失败 | EH0010 |
| aclrtDestroyContext | 空指针检查 | EH0002 |
| aclrtSetCurrentContext | 空指针检查 | EH0002 |
| aclrtGetCurrentContext | 空指针检查 | EH0002 |
| aclrtCtxGetSysParamOpt | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtCtxSetSysParamOpt | 参数值非法 | EH0007 |
| aclrtGetSysParamOpt | 参数值非法 | EH0007 |
| aclrtSetSysParamOpt | 参数值非法 | EH0007 |
| aclrtPeekAtLastError | 空指针检查 | EH0002 |
| aclrtGetLastError | 空指针检查 | EH0002 |
| aclrtCtxGetCurrentDefaultStream | 空指针检查 | EH0002 |
| aclrtCtxGetFloatOverflowAddr | 空指针检查 | EH0002 |
| aclrtGetPrimaryCtxState | 空指针检查 + 参数值非法 | EH0002/EH0007 |

---

### 3. Stream模块（stream.cpp） - **21个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtCreateStream | 内存分配失败 | EH0010 |
| aclrtCreateStreamWithConfig | 内存分配失败 + 参数值非法 | EH0010/EH0007 |
| aclrtDestroyStream | 空指针检查 | EH0002 |
| aclrtDestroyStreamForce | 空指针检查 | EH0002 |
| aclrtSynchronizeStream | 空指针检查 | EH0002 |
| aclrtSynchronizeStreamWithTimeout | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtStreamQuery | 空指针检查 | EH0002 |
| aclrtStreamGetPriority | 空指针检查 | EH0002 |
| aclrtStreamGetFlags | 空指针检查 | EH0002 |
| aclrtStreamWaitEvent | 空指针检查 | EH0008 |
| aclrtSetStreamFailureMode | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetStreamOverflowSwitch | 空指针检查 | EH0002 |
| aclrtSetStreamOverflowSwitch | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtStreamAbort | 空指针检查 | EH0002 |
| aclrtStreamGetId | 空指针检查 | EH0002 |
| aclrtGetStreamAvailableNum | 空指针检查 | EH0002 |
| aclrtSetStreamAttribute | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetStreamAttribute | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtActiveStream | 空指针检查 | EH0002 |
| aclrtSwitchStream | 空指针检查 | EH0002 |
| aclrtStreamStop | 空指针检查 | EH0002 |

---

### 4. Event模块（event.cpp） - **28个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtCreateEvent | 内存分配失败 | EH0010 |
| aclrtCreateEventWithFlag | 参数值非法 + 内存分配失败 | EH0007/EH0010 |
| aclrtCreateEventExWithFlag | 参数值非法 + 内存分配失败 | EH0007/EH0010 |
| aclrtDestroyEvent | 空指针检查 | EH0002 |
| aclrtRecordEvent | 空指针检查 | EH0008 |
| aclrtResetEvent | 空指针检查 | EH0008 |
| aclrtQueryEvent | 空指针检查 | EH0002 |
| aclrtQueryEventStatus | 空指针检查 | EH0002 |
| aclrtQueryEventWaitStatus | 空指针检查 | EH0002 |
| aclrtSynchronizeEvent | 空指针检查 | EH0002 |
| aclrtSynchronizeEventWithTimeout | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtEventElapsedTime | 空指针检查 | EH0008 |
| aclrtEventGetTimestamp | 空指针检查 | EH0008 |
| aclrtSetOpWaitTimeout | 参数值非法 | EH0007 |
| aclrtSetOpExecuteTimeOut | 参数值非法 | EH0007 |
| aclrtSetOpExecuteTimeOutWithMs | 参数值非法 | EH0007 |
| aclrtSetOpExecuteTimeOutV2 | 参数值非法 | EH0007 |
| aclrtGetOpTimeOutInterval | 空指针检查 | EH0002 |
| aclrtGetMemUceInfo | 空指针检查 | EH0002 |
| aclrtMemUceRepair | 空指针检查 | EH0002 |
| aclrtGetEventId | 空指针检查 | EH0002 |
| aclrtGetEventAvailNum | 空指针检查 | EH0002 |
| aclrtGetErrorVerbose | 空指针检查 | EH0002 |
| aclrtRepairError | 空指针检查 | EH0002 |
| aclrtStreamWaitEventWithTimeout | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtIpcGetEventHandle | 空指针检查 | EH0002 |
| aclrtIpcOpenEventHandle | 空指针检查 | EH0002 |

---

### 5. Device模块（device.cpp） - **35个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtSetDevice | 参数值非法 | EH0007 |
| aclrtResetDevice | 参数值非法 | EH0007 |
| aclrtResetDeviceForce | 参数值非法 | EH0007 |
| aclrtGetDevice | 空指针检查 | EH0002 |
| aclrtGetRunMode | 空指针检查 | EH0002 |
| aclrtSynchronizeDevice | 参数值非法 | EH0007 |
| aclrtSynchronizeDeviceWithTimeout | 参数值非法 | EH0007 |
| aclrtSetTsDevice | 空指针检查 | EH0002 |
| aclrtGetDeviceUtilizationRate | 空指针检查 | EH0002 |
| aclrtGetDeviceCount | 空指针检查 | EH0002 |
| aclrtGetDeviceSatMode | 空指针检查 | EH0002 |
| aclrtSetDeviceSatMode | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetOverflowStatus | 空指针检查 | EH0002 |
| aclrtResetOverflowStatus | 空指针检查 | EH0002 |
| aclrtQueryDeviceStatus | 空指针检查 | EH0002 |
| aclrtDeviceTaskAbort | 空指针检查 | EH0002 |
| aclrtGetDeviceInfo | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtDeviceGetStreamPriorityRange | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetDeviceCapability | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtDeviceGetHostAtomicCapabilities | 空指针检查 | EH0002 |
| aclrtDeviceGetP2PAtomicCapabilities | 空指针检查 | EH0002 |
| aclrtDeviceGetUuid | 空指针检查 | EH0002 |
| aclrtGetDeviceResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtSetDeviceResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtResetDeviceResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetStreamResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtSetStreamResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtResetStreamResLimit | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtUseStreamResInCurrentThread | 空指针检查 | EH0002 |
| aclrtUnuseStreamResInCurrentThread | 空指针检查 | EH0002 |
| aclrtGetResInCurrentThread | 空指针检查 | EH0002 |
| aclrtGetDevicesTopo | 空指针检查 | EH0002 |
| aclrtGetLogicDevIdByUserDevId | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtGetUserDevIdByLogicDevId | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtCheckArchCompatibility | 空指针检查 | EH0002 |

---

### 6. Kernel模块（kernel.cpp） - **40个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtCreateBinary | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| aclrtDestroyBinary | 空指针检查 | EH0002 |
| aclrtBinaryLoad | 空指针检查 | EH0008 |
| aclrtBinaryUnLoad | 空指针检查 | EH0002 |
| aclrtBinaryGetFunction | 空指针检查 | EH0008 |
| aclrtLaunchKernel | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtBinaryLoadFromFile | 空指针检查 | EH0002 |
| aclrtBinaryGetDevAddress | 空指针检查 | EH0002 |
| aclrtBinaryGetFunctionByEntry | 空指针检查 | EH0008 |
| aclrtGetFunctionAddr | 空指针检查 | EH0002 |
| aclrtGetFunctionSize | 空指针检查 | EH0002 |
| aclrtLaunchKernelWithConfig | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtKernelArgsInit | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| aclrtKernelArgsInitByUserMem | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtKernelArgsGetMemSize | 空指针检查 | EH0002 |
| aclrtKernelArgsGetHandleMemSize | 空指针检查 | EH0002 |
| aclrtKernelArgsAppend | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtKernelArgsAppendPlaceHolder | 参数值非法 | EH0007 |
| aclrtKernelArgsGetPlaceHolderBuffer | 空指针检查 | EH0002 |
| aclrtKernelArgsParaUpdate | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtKernelArgsFinalize | 空指针检查 | EH0002 |
| aclrtGetThreadLastTaskId | 空指针检查 | EH0002 |
| aclrtGetFunctionName | 空指针检查 | EH0002 |
| aclrtBinaryLoadFromData | 空指针检查 | EH0002 |
| aclrtRegisterCpuFunc | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| aclrtLaunchKernelV2 | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtLaunchKernelWithHostArgs | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| aclrtGetFloatOverflowStatus | 空指针检查 | EH0002 |
| aclrtResetFloatOverflowStatus | 空指针检查 | EH0002 |
| aclrtNpuGetFloatOverFlowStatus | 空指针检查 | EH0002 |
| aclrtNpuClearFloatOverFlowStatus | 空指针检查 | EH0002 |
| aclrtGetHardwareSyncAddr | 空指针检查 | EH0002 |
| aclrtRandomNumAsync | 空指针检查 | EH0002 |
| aclrtTaskUpdateAsync | 空指针检查 | EH0002 |
| aclrtCacheLastTaskOpInfo | 空指针检查 | EH0002 |
| aclrtCacheLastTaskExtendInfo | 空指针检查 | EH0002 |
| aclrtGetFunctionAttribute | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtFunctionGetBinary | 空指针检查 | EH0002 |
| aclmdlRITaskGetType | 空指针检查 | EH0002 |
| aclmdlRITaskGetParams | 空指针检查 | EH0002 |
| aclmdlRITaskSetParams | 空指针检查 | EH0002 |

---

### 7. Callback模块（callback.cpp） - **17个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclrtSubscribeReport | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtSetExceptionInfoCallback | 空指针检查 | EH0002 |
| aclrtGetTaskIdFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetStreamIdFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetThreadIdFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetDeviceIdFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetErrorCodeFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetArgsFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtGetFuncHandleFromExceptionInfo | 空指针检查 | EH0002 |
| aclrtBinarySetExceptionCallback | 空指针检查 | EH0002 |
| aclrtLaunchCallback | 空指针检查 + 内存分配失败 | EH0008/EH0010 |
| aclrtLaunchHostFunc | 空指针检查 + 内存分配失败 | EH0008/EH0010 |
| aclrtProcessReport | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclrtUnSubscribeReport | 空指针检查 | EH0002 |
| aclrtRegStreamStateCallback | 空指针检查 | EH0002 |
| aclrtRegDeviceStateCallback | 空指针检查 | EH0002 |
| aclrtSetDeviceTaskAbortCallback | 空指针检查 | EH0002 |

---

### 8. ACL初始化模块（acl.cpp） - **9个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| aclInit | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| aclFinalize | 内存分配失败 | EH0010 |
| aclFinalizeReference | 内存分配失败 | EH0010 |
| aclsysGetCANNVersion | 空指针检查 | EH0002 |
| aclsysGetVersionStr | 空指针检查 | EH0002 |
| aclsysGetVersionNum | 空指针检查 | EH0002 |
| aclGetRecentErrMsg | 空指针检查 | EH0002 |
| aclGetCannAttributeList | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| aclGetCannAttribute | 空指针检查 + 参数值非法 | EH0002/EH0007 |

---

### 9. TDT Tensor数据传输模块（tensor_data_transfer.cpp） - **21个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| acltdtGetTensorTypeFromItem | 空指针检查 | EH0002 |
| acltdtGetDataTypeFromItem | 空指针检查 | EH0002 |
| acltdtGetDataAddrFromItem | 空指针检查 | EH0002 |
| acltdtGetDataSizeFromItem | 空指针检查 | EH0002 |
| acltdtGetDimNumFromItem | 空指针检查 | EH0008 |
| acltdtGetSliceInfoFromItem | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| acltdtGetDimsFromItem | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| acltdtGetDatasetName | 空指针检查 | EH0002 |
| acltdtCreateDataItem | 空指针检查 + 参数值非法 + 内存分配失败 | EH0002/EH0007/EH0010 |
| acltdtDestroyDataItem | 空指针检查 | EH0002 |
| acltdtCreateDataset | 内存分配失败 | EH0010 |
| acltdtDestroyDataset | 空指针检查 | EH0002 |
| acltdtAddDataItem | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| acltdtGetDataItem | 空指针检查 + 参数值非法 | EH0008/EH0007 |
| acltdtGetDatasetSize | 空指针检查 | EH0002 |
| acltdtCreateChannel | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| acltdtCreateChannelWithCapacity | 空指针检查 + 参数值非法 + 内存分配失败 | EH0002/EH0007/EH0010 |
| acltdtStopChannel | 空指针检查 | EH0002 |
| acltdtDestroyChannel | 空指针检查 | EH0002 |
| acltdtSendTensor | 空指针检查 | EH0008 |
| acltdtReceiveTensor | 空指针检查 | EH0008 |

---

### 10. TDT队列模块（queue.cpp） - **34个接口**

| 接口名称 | 整改类型 | 错误码 |
|---------|---------|--------|
| acltdtCreateQueue | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| acltdtDestroyQueue | 空指针检查 | EH0002 |
| acltdtEnqueue | 空指针检查 | EH0008 |
| acltdtDequeue | 空指针检查 | EH0008 |
| acltdtEnqueueData | 空指针检查 | EH0008 |
| acltdtDequeueData | 空指针检查 | EH0008 |
| acltdtGrantQueue | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtAttachQueue | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtBindQueueRoutes | 空指针检查 | EH0002 |
| acltdtUnbindQueueRoutes | 空指针检查 | EH0002 |
| acltdtQueryQueueRoutes | 空指针检查 | EH0002 |
| acltdtAllocBuf | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| acltdtFreeBuf | 空指针检查 | EH0002 |
| acltdtGetBufData | 空指针检查 | EH0002 |
| acltdtSetBufDataLen | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtGetBufDataLen | 空指针检查 | EH0002 |
| acltdtAppendBufChain | 空指针检查 | EH0002 |
| acltdtGetBufChainNum | 空指针检查 | EH0002 |
| acltdtGetBufFromChain | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtGetBufUserData | 空指针检查 | EH0002 |
| acltdtSetBufUserData | 空指针检查 | EH0002 |
| acltdtCopyBufRef | 空指针检查 | EH0002 |
| acltdtCreateQueueAttr | 内存分配失败 | EH0010 |
| acltdtDestroyQueueAttr | 空指针检查 | EH0002 |
| acltdtSetQueueAttr | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtGetQueueAttr | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtCreateQueueRoute | 内存分配失败 | EH0010 |
| acltdtDestroyQueueRoute | 空指针检查 | EH0002 |
| acltdtGetQueueRouteParam | 空指针检查 | EH0002 |
| acltdtCreateQueueRouteList | 空指针检查 + 内存分配失败 | EH0002/EH0010 |
| acltdtDestroyQueueRouteList | 空指针检查 | EH0002 |
| acltdtAddQueueRoute | 空指针检查 | EH0002 |
| acltdtGetQueueRoute | 空指针检查 + 参数值非法 | EH0002/EH0007 |
| acltdtGetQueueRouteNum | 空指针检查 | EH0002 |
| acltdtCreateQueueRouteQueryInfo | 内存分配失败 | EH0010 |

---

## 四、测试验收关键点汇总

| 整改类型 | 涉及接口数 | 测试重点 |
|---------|-----------|---------|
| **空指针参数** | ~200处 | 验证空指针返回EH0002/EH0008，消息明确指出参数名 |
| **参数值非法** | ~150处 | 验证非法值返回EH0007/EH0009，输出期望值或原因 |
| **内存分配失败** | ~40处 | 验证malloc失败返回EH0010，消息包含字节大小 |
| **安全函数失败** | ~10处 | 验证memcpy_s失败正确区分用户/内部参数 |
| **防御性编程** | ~30处 | 验证仅打印ACL_LOG_ERROR，不上报结构化错误 |

---

## 五、测试验收必测场景清单

### 1. 空指针参数测试（覆盖率最高）

```cpp
// 测试示例
aclrtMalloc(nullptr, 1024, ACL_MEM_MALLOC_NORMAL_ONLY);
// 预期：EH0002，消息："Argument [devPtr] must not be null."

aclrtMemcpy(nullptr, dstSize, srcPtr, srcSize, kind);
// 预期：EH0008，消息："aclrtMemcpy failed because dstPtr cannot be a NULL pointer."
```

### 2. 参数值非法测试

```cpp
// 测试示例
aclrtMalloc(devPtr, 0, ACL_MEM_MALLOC_NORMAL_ONLY);
// 预期：EH0007，消息："aclrtMalloc failed because value 0 for parameter size is invalid. Expected value: positive."

aclrtSetDevice(9999);  // 越界设备ID
// 预期：EH0007，消息包含非法值和期望范围
```

### 3. 内存分配失败测试

```cpp
// 测试示例：模拟malloc失败
aclrtMalloc(devPtr, SIZE_MAX, ACL_MEM_MALLOC_NORMAL_ONLY);
// 预期：EH0010，消息："Failed to allocate [size] bytes host memory for ACL."
```

### 4. 枚举值打印描述测试

```cpp
// 测试示例
acltdtCreateDataItem(item, ACL_TDT_DATA_TENSOR, ACL_DT_UNDEFINED, nullptr);
// 预期：消息中打印"ACL_DT_UNDEFINED"而非数值
```

---

## 六、统计汇总

| 类别 | 数量 |
|------|------|
| **修改文件总数** | 33个 |
| **新增错误码** | 7个 (EH0007~EH0013) |
| **新增错误处理宏** | 15个 |
| **涉及ACL接口总数** | **约258个** |
| **空指针检查整改** | ~200处 |
| **参数值非法整改** | ~150处 |
| **内存分配失败整改** | ~40处 |
| **防御性编程整改** | ~30处 |
| **新增单元测试** | 222行 |

---

## 七、整改规则对照表

| 规则 | 说明 | 涉及文件数 | 是否完成 |
|------|------|------------|----------|
| (a) 用户类错误非EH9999 | 用户错误使用非EH9999错误码 | 14 | ✓ |
| (b) 用户原因→非EH9999 | 可能由用户使用不当的错误上报用户错误 | 18 | ✓ |
| (c) 内部错误→EH9999 | 非用户原因错误上报EH9999 | 3 | ✓ |
| (d) 宏合理性 | 优先使用专用宏 | 15个新宏 | ✓ |
| (e) 标准库函数 | 安全函数入参判断原则 | 5 | ✓ |
| (f) 驱动接口不重复上报 | 驱动已上报时外部仅打印日志 | 多处 | ✓ |
| (g) new/malloc→EH0010 | 内存分配失败使用EH0010 | 18 | ✓ |
| (h) 不需上报→ACL_LOG_ERROR | 不需要上报的改为ACL_LOG_ERROR | 19 | ✓ |
| (i) 不修改返回值与业务逻辑 | 整改不改返回值与业务逻辑 | 全部 | ✓ |
| (j) 第一现场打印日志 | 内部错误需找到源头打印 | 全部 | ✓ |
| (k) 防御性编程 | 不上报结构化错误 | 19 | ✓ |
| (l) 资源不足→内部错误 | 资源不足归为EH9999 | 特例处理 | ✓ |
| (m) 日志描述合理性 | 日志格式规范 | 19 | ✓ |
| (n) 参数值无效→EH0007 | 参数值非法使用EH0007 | 14 | ✓ |
| (o) 特性不支持→EH0006/EH0011/EH0012 | 不支持场景选择正确错误码 | 2 | ✓ |
| (p) 空指针参数→EH0002/EH0008 | 空指针使用EH0002/EH0008 | 14 | ✓ |
| (q) 不重复上报 | 分析调用链不重复上报 | 全部 | ✓ |
| (r) 检查用户类错误合理性 | 参考规则验证 | 全部 | ✓ |
| (s) ACL Graph大小写规范 | 统一使用"ACL Graph" | 全部 | ✓ |
| (t) 枚举值打印描述 | 枚举值打印描述而非数值 | 1个新工具 | ✓ |
| (u) 非Error日志不做整改 | 没有Error日志的不整改 | 全部 | ✓ |

---

**文档生成时间**: 2026-04-30  
**PR链接**: https://gitcode.com/cann/runtime/merge_requests/1822  
**Issue链接**: https://gitcode.com/cann/runtime/issues/458