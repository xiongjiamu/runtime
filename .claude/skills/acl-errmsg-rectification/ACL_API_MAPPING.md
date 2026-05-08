# ACL API接口对应关系分析

## 一、接口定义规则说明

### 头文件接口定义格式 (include/external/acl)
```c
ACL_FUNC_VISIBILITY aclError aclxxx(...)
ACL_FUNC_VISIBILITY uint32_t aclxxx(...)
ACL_FUNC_VISIBILITY const char* aclxxx(...)
```

### 实现文件接口定义格式 (src/acl)

**C++实现层 (aclrt_impl)**:
```cpp
aclError aclxxxImpl(...)  // Impl后缀实现
```

**C接口层 (aclrt_c)**:
```c
aclError aclxxx(...)      // 直接实现，无Impl后缀
```

---

## 二、接口对应关系映射表

### 1. 设备管理接口 (Device)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtSetDevice` | `aclrtSetDeviceImpl` | `aclrtSetDevice` | device.cpp / device.c |
| `aclrtResetDevice` | `aclrtResetDeviceImpl` | `aclrtResetDevice` | device.cpp / device.c |
| `aclrtResetDeviceForce` | `aclrtResetDeviceForceImpl` | - | device.cpp |
| `aclrtGetDevice` | `aclrtGetDeviceImpl` | `aclrtGetDevice` | device.cpp / device.c |
| `aclrtGetRunMode` | `aclrtGetRunModeImpl` | `aclrtGetRunMode` | device.cpp / device.c |
| `aclrtSynchronizeDevice` | `aclrtSynchronizeDeviceImpl` | - | device.cpp |
| `aclrtSynchronizeDeviceWithTimeout` | `aclrtSynchronizeDeviceWithTimeoutImpl` | - | device.cpp |
| `aclrtSetTsDevice` | `aclrtSetTsDeviceImpl` | - | device.cpp |
| `aclrtGetDeviceUtilizationRate` | `aclrtGetDeviceUtilizationRateImpl` | - | device.cpp |
| `aclrtGetDeviceCount` | `aclrtGetDeviceCountImpl` | - | device.cpp |
| `aclrtGetDeviceInfo` | `aclrtGetDeviceInfoImpl` | - | device.cpp |
| `aclrtDeviceGetStreamPriorityRange` | `aclrtDeviceGetStreamPriorityRangeImpl` | - | device.cpp |
| `aclrtGetDeviceCapability` | `aclrtGetDeviceCapabilityImpl` | - | device.cpp |
| `aclrtDeviceGetUuid` | `aclrtDeviceGetUuidImpl` | - | device.cpp |
| `aclrtSetDeviceWithoutTsdVXX` | `aclrtSetDeviceWithoutTsdVXXImpl` | - | device.cpp |
| `aclrtResetDeviceWithoutTsdVXX` | `aclrtResetDeviceWithoutTsdVXXImpl` | - | device.cpp |

### 2. 流管理接口 (Stream)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtCreateStream` | `aclrtCreateStreamImpl` | - | stream.cpp |
| `aclrtCreateStreamWithConfig` | `aclrtCreateStreamWithConfigImpl` | - | stream.cpp |
| `aclrtCreateStreamV2` | - | `aclrtCreateStreamV2` | stream.c |
| `aclrtDestroyStream` | `aclrtDestroyStreamImpl` | `aclrtDestroyStream` | stream.cpp / stream.c |
| `aclrtDestroyStreamForce` | `aclrtDestroyStreamForceImpl` | - | stream.cpp |
| `aclrtSynchronizeStream` | `aclrtSynchronizeStreamImpl` | `aclrtSynchronizeStream` | stream.cpp / stream.c |
| `aclrtSynchronizeStreamWithTimeout` | `aclrtSynchronizeStreamWithTimeoutImpl` | - | stream.cpp |
| `aclrtStreamQuery` | `aclrtStreamQueryImpl` | - | stream.cpp |
| `aclrtStreamGetPriority` | `aclrtStreamGetPriorityImpl` | - | stream.cpp |
| `aclrtStreamGetFlags` | `aclrtStreamGetFlagsImpl` | - | stream.cpp |
| `aclrtStreamWaitEvent` | `aclrtStreamWaitEventImpl` | - | stream.cpp |
| `aclrtStreamWaitEventWithTimeout` | `aclrtStreamWaitEventWithTimeoutImpl` | - | stream.cpp |
| `aclrtStreamGetId` | `aclrtStreamGetIdImpl` | - | stream.cpp |
| `aclrtSetStreamFailureMode` | `aclrtSetStreamFailureModeImpl` | - | stream.cpp |
| `aclrtDestroyStreamConfigHandle` | - | `aclrtDestroyStreamConfigHandle` | stream.c |
| `aclrtSetStreamConfigOpt` | - | `aclrtSetStreamConfigOpt` | stream.c |

### 3. 事件管理接口 (Event)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtCreateEvent` | `aclrtCreateEventImpl` | - | event.cpp |
| `aclrtCreateEventWithFlag` | `aclrtCreateEventWithFlagImpl` | - | event.cpp |
| `aclrtCreateEventExWithFlag` | `aclrtCreateEventExWithFlagImpl` | - | event.cpp |
| `aclrtDestroyEvent` | `aclrtDestroyEventImpl` | - | event.cpp |
| `aclrtRecordEvent` | `aclrtRecordEventImpl` | - | event.cpp |
| `aclrtResetEvent` | `aclrtResetEventImpl` | - | event.cpp |
| `aclrtQueryEvent` | `aclrtQueryEventImpl` (deprecated) | - | event.cpp |
| `aclrtQueryEventStatus` | `aclrtQueryEventStatusImpl` | - | event.cpp |
| `aclrtQueryEventWaitStatus` | `aclrtQueryEventWaitStatusImpl` | - | event.cpp |
| `aclrtSynchronizeEvent` | `aclrtSynchronizeEventImpl` | - | event.cpp |
| `aclrtSynchronizeEventWithTimeout` | `aclrtSynchronizeEventWithTimeoutImpl` | - | event.cpp |
| `aclrtEventElapsedTime` | `aclrtEventElapsedTimeImpl` | - | event.cpp |
| `aclrtEventGetTimestamp` | `aclrtEventGetTimestampImpl` | - | event.cpp |
| `aclrtGetEventId` | `aclrtGetEventIdImpl` | - | event.cpp |
| `aclrtGetEventAvailNum` | `aclrtGetEventAvailNumImpl` | - | event.cpp |

### 4. 内存管理接口 (Memory)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtMalloc` | `aclrtMallocImpl` | `aclrtMalloc` | memory.cpp / memory.c |
| `aclrtMallocAlign32` | `aclrtMallocAlign32Impl` | - | memory.cpp |
| `aclrtMallocCached` | `aclrtMallocCachedImpl` | - | memory.cpp |
| `aclrtMallocWithCfg` | `aclrtMallocWithCfgImpl` | - | memory.cpp |
| `aclrtMallocHost` | `aclrtMallocHostImpl` | - | memory.cpp |
| `aclrtMallocHostWithCfg` | `aclrtMallocHostWithCfgImpl` | - | memory.cpp |
| `aclrtFree` | `aclrtFreeImpl` | `aclrtFree` | memory.cpp / memory.c |
| `aclrtFreeHost` | `aclrtFreeHostImpl` | - | memory.cpp |
| `aclrtFreeWithDevSync` | `aclrtFreeWithDevSyncImpl` | - | memory.cpp |
| `aclrtFreeHostWithDevSync` | `aclrtFreeHostWithDevSyncImpl` | - | memory.cpp |
| `aclrtMemcpy` | `aclrtMemcpyImpl` | `aclrtMemcpy` | memory.cpp / memory.c |
| `aclrtMemcpyAsync` | `aclrtMemcpyAsyncImpl` | - | memory.cpp |
| `aclrtMemcpy2d` | `aclrtMemcpy2dImpl` | - | memory.cpp |
| `aclrtMemcpy2dAsync` | `aclrtMemcpy2dAsyncImpl` | - | memory.cpp |
| `aclrtMemset` | `aclrtMemsetImpl` | `aclrtMemset` | memory.cpp / memory.c |
| `aclrtMemsetAsync` | `aclrtMemsetAsyncImpl` | - | memory.cpp |
| `aclrtMemFlush` | `aclrtMemFlushImpl` | - | memory.cpp |
| `aclrtMemInvalidate` | `aclrtMemInvalidateImpl` | - | memory.cpp |
| `aclrtMemAllocManaged` | `aclrtMemAllocManagedImpl` | - | memory.cpp |
| `aclrtGetMemInfo` | `aclrtGetMemInfoImpl` | `aclrtGetMemInfo` | memory.cpp / memory.c |
| `aclrtPointerGetAttributes` | `aclrtPointerGetAttributesImpl` | - | memory.cpp |
| `aclrtHostRegister` | `aclrtHostRegisterImpl` | - | memory.cpp |
| `aclrtHostRegisterV2` | `aclrtHostRegisterV2Impl` | - | memory.cpp |
| `aclrtHostUnregister` | `aclrtHostUnregisterImpl` | - | memory.cpp |
| `aclrtReserveMemAddress` | `aclrtReserveMemAddressImpl` | - | memory.cpp |
| `aclrtReleaseMemAddress` | `aclrtReleaseMemAddressImpl` | - | memory.cpp |
| `aclrtMallocPhysical` | `aclrtMallocPhysicalImpl` | - | memory.cpp |
| `aclrtFreePhysical` | `aclrtFreePhysicalImpl` | - | memory.cpp |
| `aclrtMapMem` | `aclrtMapMemImpl` | - | memory.cpp |
| `aclrtUnmapMem` | `aclrtUnmapMemImpl` | - | memory.cpp |

### 5. 上下文管理接口 (Context)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtCreateContext` | `aclrtCreateContextImpl` | `aclrtCreateContext` | context.cpp / context.c |
| `aclrtDestroyContext` | `aclrtDestroyContextImpl` | `aclrtDestroyContext` | context.cpp / context.c |
| `aclrtSetCurrentContext` | `aclrtSetCurrentContextImpl` | `aclrtSetCurrentContext` | context.cpp / context.c |
| `aclrtGetCurrentContext` | `aclrtGetCurrentContextImpl` | `aclrtGetCurrentContext` | context.cpp / context.c |
| `aclrtCtxGetSysParamOpt` | `aclrtCtxGetSysParamOptImpl` | - | context.cpp |
| `aclrtCtxSetSysParamOpt` | `aclrtCtxSetSysParamOptImpl` | - | context.cpp |
| `aclrtGetSysParamOpt` | `aclrtGetSysParamOptImpl` | - | context.cpp |
| `aclrtSetSysParamOpt` | `aclrtSetSysParamOptImpl` | - | context.cpp |
| `aclrtPeekAtLastError` | `aclrtPeekAtLastErrorImpl` | - | context.cpp |
| `aclrtGetLastError` | `aclrtGetLastErrorImpl` | - | context.cpp |

### 6. 回调管理接口 (Callback)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtSubscribeReport` | `aclrtSubscribeReportImpl` | `aclrtSubscribeReport` | callback.cpp / callback.c |
| `aclrtLaunchCallback` | `aclrtLaunchCallbackImpl` | `aclrtLaunchCallback` | callback.cpp / callback.c |
| `aclrtProcessReport` | `aclrtProcessReportImpl` | `aclrtProcessReport` | callback.cpp / callback.c |
| `aclrtUnSubscribeReport` | `aclrtUnSubscribeReportImpl` | `aclrtUnSubscribeReport` | callback.cpp / callback.c |

### 7. 初始化接口 (Init/Finalize)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclInit` | `aclInitImpl` | `aclInit` | acl.cpp / acl_rt.c |
| `aclFinalize` | `aclFinalizeImpl` | `aclFinalize` | acl.cpp / acl_rt.c |
| `aclFinalizeReference` | `aclFinalizeReferenceImpl` | - | acl.cpp |
| `aclrtGetVersion` | `aclrtGetVersionImpl` | `aclrtGetVersion` | acl_rt_impl_base.cpp / acl_rt.c |
| `aclGetRecentErrMsg` | `aclGetRecentErrMsgImpl` | `aclGetRecentErrMsg` | acl.cpp / acl_rt.c |

### 8. 版本查询接口 (Version)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclsysGetCANNVersion` | `aclsysGetCANNVersionImpl` (deprecated) | - | acl.cpp |
| `aclsysGetVersionStr` | `aclsysGetVersionStrImpl` | - | acl.cpp |
| `aclsysGetVersionNum` | `aclsysGetVersionNumImpl` | - | acl.cpp |
| `aclGetCannAttributeList` | `aclGetCannAttributeListImpl` | - | acl.cpp |
| `aclGetCannAttribute` | `aclGetCannAttributeImpl` | - | acl.cpp |
| `aclGetDeviceCapability` | `aclGetDeviceCapabilityImpl` | - | acl.cpp |

### 9. Kernel执行接口 (Kernel)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtCreateBinary` | `aclrtCreateBinaryImpl` | - | kernel.cpp |
| `aclrtDestroyBinary` | `aclrtDestroyBinaryImpl` | - | kernel.cpp |
| `aclrtBinaryLoad` | `aclrtBinaryLoadImpl` | - | kernel.cpp |
| `aclrtBinaryUnLoad` | `aclrtBinaryUnLoadImpl` | - | kernel.cpp |
| `aclrtBinaryGetFunction` | `aclrtBinaryGetFunctionImpl` | - | kernel.cpp |
| `aclrtLaunchKernel` | `aclrtLaunchKernelImpl` | - | kernel.cpp |
| `aclrtLaunchKernelV2` | `aclrtLaunchKernelV2Impl` | - | kernel.cpp |
| `aclrtLaunchKernelWithConfig` | `aclrtLaunchKernelWithConfigImpl` | - | kernel.cpp |
| `aclrtGetFunctionAddr` | `aclrtGetFunctionAddrImpl` | - | kernel.cpp |

### 10. ModelRI接口 (模型快速执行)

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclmdlRIExecuteAsync` | `aclmdlRIExecuteAsyncImpl` | - | model_ri.cpp |
| `aclmdlRIDestroy` | `aclmdlRIDestroyImpl` | - | model_ri.cpp |
| `aclmdlRICaptureBegin` | `aclmdlRICaptureBeginImpl` | - | model_ri.cpp |
| `aclmdlRICaptureEnd` | `aclmdlRICaptureEndImpl` | - | model_ri.cpp |
| `aclmdlRICaptureGetInfo` | `aclmdlRICaptureGetInfoImpl` | - | model_ri.cpp |
| `aclmdlRIUpdate` | `aclmdlRIUpdateImpl` | - | model_ri.cpp |
| `aclmdlRIDebugPrint` | `aclmdlRIDebugPrintImpl` | - | model_ri.cpp |

### 11. 数据传输队列接口 (TDT Queue)

| 头文件接口 | C++实现 (acl_tdt_queue) | C实现 | 文件位置 |
|------------|------------------------|-------|----------|
| `acltdtCreateQueue` | QueueProcessor::acltdtCreateQueue | - | queue.cpp |
| `acltdtDestroyQueue` | QueueProcessor::acltdtDestroyQueue | - | queue.cpp |
| `acltdtEnqueue` | QueueProcessor::acltdtEnqueue | - | queue.cpp |
| `acltdtDequeue` | QueueProcessor::acltdtDequeue | - | queue.cpp |
| `acltdtBindQueueRoutes` | QueueProcessor::acltdtBindQueueRoutes | - | queue.cpp |
| `acltdtUnbindQueueRoutes` | QueueProcessor::acltdtUnbindQueueRoutes | - | queue.cpp |
| `acltdtAllocBuf` | QueueProcessor::acltdtAllocBuf | - | queue.cpp |
| `acltdtFreeBuf` | QueueProcessor::acltdtFreeBuf | - | queue.cpp |
| `acltdtGetBufData` | QueueProcessor::acltdtGetBufData | - | queue.cpp |

### 12. HostFunc接口

| 头文件接口 | C++实现 (aclrt_impl) | C实现 (aclrt_c) | 文件位置 |
|------------|---------------------|-----------------|----------|
| `aclrtSubscribeHostFunc` | - | `aclrtSubscribeHostFunc` | host_func.c |
| `aclrtProcessHostFunc` | - | `aclrtProcessHostFunc` | host_func.c |
| `aclrtUnSubscribeHostFunc` | - | `aclrtUnSubscribeHostFunc` | host_func.c |

---

## 三、接口实现形态对比

### 1. C++版本 (aclrt_impl) 特点

- 所有接口都有 `Impl` 后缀实现
- 通过 `acl_rt_wrapper.h` 宏自动生成转发层
- 实现逻辑完整，支持配置解析、回调通知
- 文件位置: `src/acl/aclrt_impl/*.cpp`

### 2. C版本 (aclrt_c) 特点

- 部分接口直接实现，无Impl层
- 调用runtime底层 (rtInit/rtSetDevice等)
- 实现相对简化，部分接口缺失
- 文件位置: `src/acl/aclrt_c/*.c`

### 3. 接口覆盖情况

| 分类 | C++实现数量 | C实现数量 | 说明 |
|------|------------|-----------|------|
| Device | 22 | 5 | C版本仅基础接口 |
| Stream | 15 | 4 | C版本缺少高级配置 |
| Event | 15 | 0 | C版本无Event接口 |
| Memory | 30+ | 5 | C版本仅基础Malloc/Free/Memcpy |
| Context | 11 | 4 | C版本基础接口 |
| Callback | 4 | 4 | 两版本一致 |
| Init | 3 | 2 | C版本简化流程 |

---

## 四、宏定义接口清单 (ACL_RT_FUNC_MAP)

以下接口通过 `ACL_RT_FUNC_MAP` 宏在 `acl_rt_wrapper.h` 中定义:

```cpp
#define ACL_RT_FUNC_MAP(_)                                          \
    _(aclError, aclrtPeekAtLastError, (aclrtLastErrLevel level), (level)) \
    _(aclError, aclrtGetLastError, (aclrtLastErrLevel level), (level)) \
    _(aclError, aclrtSetExceptionInfoCallback, (aclrtExceptionInfoCallback callback), (callback)) \
    _(uint32_t, aclrtGetTaskIdFromExceptionInfo, (const aclrtExceptionInfo * info), (info)) \
    ...
```

宏参数说明:
- 第1参数: 返回类型
- 第2参数: 函数名 (不带Impl)
- 第3参数: 函数签名
- 第4参数: 调用参数 (用于转发)

---

## 五、特殊接口说明

### 1. 废弃接口
- `aclsysGetCANNVersion` → 使用 `aclsysGetVersionStr/aclsysGetVersionNum` 替代
- `aclrtQueryEvent` → 使用 `aclrtQueryEventStatus` 替代
- `aclrtSetDeviceWithoutTsdVXX` → 仅支持Ascend910芯片

### 2. VXX系列接口
这些接口在 `set_device_vxx.h` 中单独定义:
- `aclrtSetDeviceWithoutTsdVXX`
- `aclrtResetDeviceWithoutTsdVXX`

### 3. 无Impl层接口 (C直接实现)
以下接口仅在 `aclrt_c` 中实现:
- `aclrtCreateStreamV2`
- `aclrtDestroyStreamConfigHandle`
- `aclrtSetStreamConfigOpt`
- `aclrtSubscribeHostFunc`
- `aclrtProcessHostFunc`
- `aclrtUnSubscribeHostFunc`

---

## 六、统计信息

| 项目 | 数量 |
|------|------|
| 头文件接口总数 | ~408 |
| Impl实现函数 | ~344 |
| C直接实现函数 | ~28 |
| 宏定义接口 | ~200+ |

---

*报告生成时间: 2026-04-23*