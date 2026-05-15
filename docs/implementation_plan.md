# aclrtLaunchSIMTKernelWithArgsArray 接口实现方案

## 1. 需求背景

新增 `aclrtLaunchSIMTKernelWithArgsArray` 接口，与 `aclrtLaunchKernelWithArgsArray` 功能类似，但隐式地在核函数参数左侧插入 6 个 uint32_t 参数（blockDim.z, blockDim.y, blockDim.x, gridDim.z, gridDim.y, gridDim.x）。

## 2. 类型定义

### 2.1 ACL 对外类型 — `include/external/acl/acl_rt.h`

```c
typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t z;
} dim3;
```

### 2.2 RT 内部类型 — `src/inc/runtime/rt_inner_task.h`

```c
typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t z;
} rtDim3;
```

### 2.3 扩展 RtArgsWithType — `src/runtime/core/inc/args/args_inner.h`

新增枚举值 + 扩展结构体，同时定义隐式参数常量供全局复用：

```c
// SIMT 隐式参数常量
constexpr uint32_t SIMT_IMPLICIT_PARAM_COUNT = 6;
constexpr uint32_t SIMT_IMPLICIT_PARAM_SIZE = SIMT_IMPLICIT_PARAM_COUNT * sizeof(uint32_t);

// 新增：SIMT kernel参数描述
struct SimtArgs {
    rtDim3 gridDim;
    rtDim3 blockDim;
    void **argsArrayInfo;  // 用户传入的原始args（不含隐式参数）
};

enum ArgsType : int32_t {
    RT_ARGS_NON_CPU_EX = 1,
    RT_ARGS_CPU_EX,
    RT_ARGS_HANDLE,
    RT_ARGS_ARRAY,
    RT_SIMT_ARGS_ARRAY,   // 新增
    RT_ARGS_MAX
};

struct RtArgsWithType {
    ArgsType type;
    union {
        rtArgsEx_t *nonCpuArgsInfo;
        rtCpuKernelArgs_t *cpuArgsInfo;
        RtArgsHandle *argHandle;
        void **argsArrayInfo;
        SimtArgs *simtArgs;  // 新增，仅RT_SIMT_ARGS_ARRAY时有效
    } args;
};
```

## 3. 接口声明

### 3.1 ACL 对外接口 — `include/external/acl/acl_rt.h`

```c
ACL_FUNC_VISIBILITY aclError aclrtLaunchSIMTKernelWithArgsArray(
    void *func, dim3 gridDim, dim3 blockDim,
    aclrtStream stream, aclrtLaunchKernelCfg *cfg,
    void **args);
```

### 3.2 RT 内部接口 — `src/inc/runtime/rt_inner_task.h`

```c
RTS_API rtError_t rtLaunchSIMTKernelWithArgsArray(void *func, rtDim3 gridDim, rtDim3 blockDim,
                                                  rtStream_t stm, rtKernelLaunchCfg_t *cfg,
                                                  void **args);
```

### 3.3 ACL 内部 Impl 声明

`acl_rt_wrapper.h` 中 `ACL_RT_FUNC_MAP` 新增宏注册：

```c
_(aclError, aclrtLaunchSIMTKernelWithArgsArray, (void *func, dim3 gridDim, dim3 blockDim,
   aclrtStream stream, aclrtLaunchKernelCfg *cfg, void **args),
   (func, gridDim, blockDim, stream, cfg, args))
```

## 4. 分层实现

### 4.1 ACL Impl 层（`kernel.cpp`）

参数校验 + `dim3 → rtDim3` 转换 + 透传 RT（不做任何 args 组装）：

```cpp
aclError aclrtLaunchSIMTKernelWithArgsArrayImpl(void *func, dim3 gridDim, dim3 blockDim,
                                                aclrtStream stream, aclrtLaunchKernelCfg *cfg,
                                                void **args)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtLaunchSIMTKernelWithArgsArray);
    ACL_LOG_INFO("Start to execute aclrtLaunchSIMTKernelWithArgsArray");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(func);

    rtDim3 rtGridDim = {gridDim.x, gridDim.y, gridDim.z};
    rtDim3 rtBlockDim = {blockDim.x, blockDim.y, blockDim.z};
    rtKernelLaunchCfg_t *rt_cfg = reinterpret_cast<rtKernelLaunchCfg_t *>(cfg);

    const rtError_t rtErr = rtLaunchSIMTKernelWithArgsArray(func, rtGridDim, rtBlockDim, stream, rt_cfg, args);
    if (rtErr != ACL_RT_SUCCESS) {
        if (rtErr == ACL_ERROR_RT_INVALID_HANDLE) {
            ACL_LOG_WARN("rtLaunchSIMTKernelWithArgsArray func is invalid, runtime result = %d.", rtErr);
            return ACL_ERROR_RT_INVALID_HANDLE;
        } else if (rtErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("rtLaunchSIMTKernelWithArgsArray not support, runtime result = %d.", rtErr);
            return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
        } else {
            ACL_LOG_CALL_ERROR("rtLaunchSIMTKernelWithArgsArray failed, runtime result = %d.", rtErr);
            return ACL_GET_ERRCODE_RTS(rtErr);
        }
    }
    return ACL_SUCCESS;
}
```

### 4.2 RT 层标准实现（`api_c_standard_soc.cc`）

> **注意**：因编译使用 `-fvisibility=hidden`，函数定义前必须增加 `VISIBILITY_DEFAULT`（如文件中其他 API 函数），否则符号不可见导致 `acl_rt_impl` 链接 `undefined reference` 错误。

不做组装，仅传递 `gridDim/blockDim` 到 `RtArgsWithType`：

```cpp
VISIBILITY_DEFAULT
rtError_t rtLaunchSIMTKernelWithArgsArray(void *func, rtDim3 gridDim, rtDim3 blockDim,
                                          rtStream_t stm, rtKernelLaunchCfg_t *cfg, void **args)
{
    GLOBAL_STATE_WAIT_IF_LOCKED();
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    const Runtime * const rtInstance = Runtime::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(rtInstance);
    if (IS_SUPPORT_CHIP_FEATURE(rtInstance->GetChipType(), RtOptionalFeatureType::RT_FEATURE_XPU)) {
        RT_LOG(RT_LOG_WARNING, "XPU not support rtLaunchSIMTKernelWithArgsArray");
        return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
    }

    Kernel * const kernel = RtPtrToPtr<Kernel *>(func);
    const auto watchDogHandle = ThreadLocalContainer::GetOrCreateWatchDogHandle();
    (void)AwdStartThreadWatchdog(watchDogHandle);

    // SimtArgs在栈上分配，生命周期覆盖LaunchKernelV2调用
    SimtArgs simtArgs = {};
    simtArgs.gridDim = gridDim;
    simtArgs.blockDim = blockDim;
    simtArgs.argsArrayInfo = args;

    RtArgsWithType argsWithType = {};
    argsWithType.type = RT_SIMT_ARGS_ARRAY;
    argsWithType.args.simtArgs = &simtArgs;

    RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream, exeStream);
    const rtError_t ret = apiInstance->LaunchKernelV2(kernel, 0U, &argsWithType, exeStream, cfg);

    (void)AwdStopThreadWatchdog(watchDogHandle);
    COND_RETURN_WITH_NOLOG(ret == RT_ERROR_KERNEL_INVALID, ACL_ERROR_RT_INVALID_HANDLE);
    COND_RETURN_WITH_NOLOG(ret == RT_ERROR_FEATURE_NOT_SUPPORT, ACL_ERROR_RT_FEATURE_NOT_SUPPORT);
    ERROR_RETURN_WITH_EXT_ERRCODE(ret);
    return ACL_RT_SUCCESS;
}
```

### 4.3 新增公共函数 — `para_convertor.cc/hpp`

在 `para_convertor.hpp` 中新增声明，`para_convertor.cc` 中实现。将隐式参数组装和 argsEx 转换合并为一步：

```cpp
// para_convertor.hpp新增
rtError_t ConvertSimtArgsArrayToArgsEx(rtArgsEx_t &argsEx, const Kernel *kernel, SimtArgs *simtArgs);
```

```cpp
// para_convertor.cc新增
rtError_t ConvertSimtArgsArrayToArgsEx(rtArgsEx_t &argsEx, const Kernel *kernel, SimtArgs *simtArgs)
{
    const uint64_t paramTotalSize = kernel->GetParamTotalSize();
    const uint64_t combinedSize = static_cast<uint64_t>(SIMT_IMPLICIT_PARAM_SIZE) + paramTotalSize;

    void *argsBuffer = ThreadLocalContainer::GetOrCreateArgsBuffer(combinedSize);
    if (argsBuffer == nullptr) {
        RT_LOG(RT_LOG_ERROR, "GetOrCreateArgsBuffer failed, combinedSize=%lu.",
               combinedSize);
        return RT_ERROR_MEMORY_ALLOCATION;
    }

    // 写入6个隐式参数到buffer头部
    uint32_t implicitData[SIMT_IMPLICIT_PARAM_COUNT] = {
        simtArgs->blockDim.z, simtArgs->blockDim.y, simtArgs->blockDim.x,
        simtArgs->gridDim.z,  simtArgs->gridDim.y,  simtArgs->gridDim.x
    };
    const errno_t ret = memcpy_s(argsBuffer, static_cast<size_t>(combinedSize), implicitData, SIMT_IMPLICIT_PARAM_SIZE);
    if (ret != EOK) {
        RT_LOG(RT_LOG_ERROR, "memcpy_s implicit params failed, ret=%d.", ret);
        return RT_ERROR_SEC_HANDLE;
    }

    // 拷贝kernel自身参数到隐式参数之后
    const uint32_t paramCount = kernel->GetParamCount();
    for (uint32_t i = 0U; i < paramCount; i++) {
        uint32_t offset = 0U;
        uint32_t size = 0U;
        rtError_t error = kernel->GetParamInfo(i, &offset, &size);
        if (error != RT_ERROR_NONE) {
            RT_LOG(RT_LOG_ERROR, "GetParamInfo failed, index=%u, ret=%#x.",
                   i, static_cast<uint32_t>(error));
            return error;
        }

        void *src = simtArgs->argsArrayInfo[i];
        if (src == nullptr) {
            RT_LOG(RT_LOG_ERROR, "argsArrayInfo[%u] is null.", i);
            return RT_ERROR_INVALID_VALUE;
        }

        void *destAddr = static_cast<char *>(argsBuffer) + SIMT_IMPLICIT_PARAM_SIZE + offset;
        const errno_t ret2 = memcpy_s(destAddr, static_cast<size_t>(size), src, static_cast<size_t>(size));
        if (ret2 != EOK) {
            RT_LOG(RT_LOG_ERROR, "memcpy_s kernel param[%u] failed, ret=%d.", i, ret2);
            return RT_ERROR_SEC_HANDLE;
        }
    }

    argsEx.args = argsBuffer;
    argsEx.argsSize = static_cast<uint32_t>(combinedSize);
    argsEx.isNoNeedH2DCopy = 0U;
    return RT_ERROR_NONE;
}
```

### 4.4 ApiImpl::LaunchKernelV2 新增 case — `api_impl.cc`

改用 `StreamLaunchKernelV2` 直调（与其他 case 如 `RT_ARGS_ARRAY` 一致），并将 `simtArgs` 传入 `launchKernelExtendArgs`，使标准路径的 `StreamLaunchKernelV2` 能据此设置 `simtParamOffset`：

```cpp
case RT_SIMT_ARGS_ARRAY: {
    rtArgsEx_t argsEx = {};
    error = ConvertSimtArgsArrayToArgsEx(argsEx, kernel, argsWithType->args.simtArgs);
    if (error != RT_ERROR_NONE) {
        break;
    }
    const bool isVecLaunch = (taskCfg.isExtendValid == 1U) && (taskCfg.extend.engineType == RT_ENGINE_TYPE_AIV);
    rtStreamLaunchKernelV2ExtendArgs_t launchKernelExtendArgs = {};
    launchKernelExtendArgs.argsInfo = &argsEx;
    launchKernelExtendArgs.taskCfg = &taskCfg;
    launchKernelExtendArgs.simtArgs = argsWithType->args.simtArgs;
    error = StreamLaunchKernelV2(kernel, blockDim, curStm, &launchKernelExtendArgs, isVecLaunch);
    break;
}
```

### 4.5 ApiImplDavid::LaunchKernelV2 修改 — `api_impl_david.cc`

**新增 `RT_SIMT_ARGS_ARRAY` case**：

```cpp
case RT_SIMT_ARGS_ARRAY: {
    rtArgsEx_t nonCpuArgsInfo = {};
    nonCpuArgsInfo.argsSize = static_cast<uint32_t>(kernel->GetParamTotalSize()) + SIMT_IMPLICIT_PARAM_SIZE;
    rtStreamLaunchKernelV2ExtendArgs_t launchKernelExtendArgs = {};
    ConstructStreamLaunchKernelV2ExtendArgs(&nonCpuArgsInfo, nullptr, nullptr,
        &taskCfg, &launchKernelExtendArgs);
    launchKernelExtendArgs.simtArgs = argsWithType->args.simtArgs;
    error = StreamLaunchKernelV2(kernel, coreDim, stm, &launchKernelExtendArgs);
    break;
}
```

**同步修改已有 `RT_ARGS_ARRAY` case**：同样预填 `nonCpuArgsInfo.argsSize`，使 `StreamLaunchKernelV2` 统一走 `argsInfo->argsSize`：

```cpp
case RT_ARGS_ARRAY: {
    rtArgsEx_t nonCpuArgsInfo = {};
    nonCpuArgsInfo.argsSize = static_cast<uint32_t>(kernel->GetParamTotalSize());
    rtStreamLaunchKernelV2ExtendArgs_t launchKernelExtendArgs = {};
    ConstructStreamLaunchKernelV2ExtendArgs(&nonCpuArgsInfo, nullptr, nullptr,
        &taskCfg, &launchKernelExtendArgs);
    launchKernelExtendArgs.argsArray = argsWithType->args.argsArrayInfo;
    error = StreamLaunchKernelV2(kernel, coreDim, stm, &launchKernelExtendArgs);
    break;
}
```

### 4.6 扩展 David 层 — `aix_c.hpp` / `aix_c.cc`

在 `rtStreamLaunchKernelV2ExtendArgs_t` 中新增 `simtArgs` 字段：

```cpp
struct rtStreamLaunchKernelV2ExtendArgs_t {
    const rtArgsEx_t *argsInfo;
    const rtTaskCfgInfo_t *cfgInfo;
    const LaunchTaskCfgInfo_t *launchTaskCfg;
    const TaskCfg *taskCfg;
    void **argsArray;
    SimtArgs *simtArgs;  // 新增，non-null时代表SIMT kernel启动
};
```

在 `StreamLaunchKernelV2`（`aix_c.cc:527`）中新增分支，优先走 `simtArgs` 路径（`argsSize` 已在调用方 `ApiImplDavid::LaunchKernelV2` 中预填到 `argsInfo`，此处直接复用）：

```cpp
if (extendAgrs->simtArgs != nullptr) {
    // SIMT路径：调用重载的LoadArgsFromArray
    uint32_t totalArgsSize = argsInfo->argsSize;
    useArgPool = useArgPool && (totalArgsSize <= STM_ARG_POOL_COPY_SIZE);
    error = static_cast<DavidStream *>(dstStm)->LoadSimtArgsFromArray(
        useArgPool, kernel, extendAgrs->simtArgs, &result);
} else if (extendAgrs->argsArray != nullptr) {
```

注意：
- `totalArgsSize` 直接从 `argsInfo->argsSize` 获取（已在调用方预填）。
- 不在此块内设 `aicTask->comm.argsSize`。现有 line 543 的三元表达式改为统一取 `argsInfo->argsSize`（`argsArray` 和 `simtArgs` 分支的调用方均已预填正确值）：
  ```cpp
  aicTask->comm.argsSize = argsInfo->argsSize;
  ```
- 最后 `SetArgsAix(stm, argsInfo, kernelTask, &result)` 仍使用 `argsInfo`（已包含正确 `argsSize`），与已有 `RT_ARGS_ARRAY` 模式一致。

### 4.7 新增 LoadSimtArgsFromArray — `arg_manage_david.hpp`

在 `DavidArgManage` 中新增虚函数：

```cpp
virtual rtError_t LoadSimtArgsFromArray(const bool useArgPool,
    const Kernel *kernel, SimtArgs *simtArgs, DavidArgLoaderResult *result);
```

各实现：

**PcieArgManage**（`arg_manage_pcie.cc`）：

```cpp
rtError_t PcieArgManage::LoadSimtArgsFromArray(const bool useArgPool,
    const Kernel *kernel, SimtArgs *simtArgs, DavidArgLoaderResult *result)
{
    uint64_t paramTotalSize = kernel->GetParamTotalSize();
    uint32_t totalArgsSize = static_cast<uint32_t>(paramTotalSize) + SIMT_IMPLICIT_PARAM_SIZE;

    rtError_t error = AllocCopyPtr(totalArgsSize, useArgPool, result);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Alloc args copy ptr failed, size=%u, device_id=%u, stream_id=%d.",
            totalArgsSize, stream_->Device_()->Id_(), stream_->Id_());
        return error;
    }

    void *argsBuffer = ThreadLocalContainer::GetOrCreateArgsBuffer(
        static_cast<uint64_t>(totalArgsSize));
    if (argsBuffer == nullptr) {
        FreeFail(result);
        RT_LOG(RT_LOG_ERROR, "GetOrCreateArgsBuffer failed, size=%u.", totalArgsSize);
        return RT_ERROR_MEMORY_ALLOCATION;
    }

    // 写入6个隐式uint32参数到buffer头部
    uint32_t implicitData[6] = {
        simtArgs->blockDim.z, simtArgs->blockDim.y, simtArgs->blockDim.x,
        simtArgs->gridDim.z,  simtArgs->gridDim.y,  simtArgs->gridDim.x
    };
    errno_t ret = memcpy_s(argsBuffer, totalArgsSize, implicitData, SIMT_IMPLICIT_PARAM_SIZE);
    if (ret != EOK) {
        FreeFail(result);
        return RT_ERROR_SEC_HANDLE;
    }

    // 拷贝kernel自身参数到隐式参数之后
    void *kernelArgsStart = static_cast<char *>(argsBuffer) + SIMT_IMPLICIT_PARAM_SIZE;
    error = CopyKernelParamsToBuffer(kernel, simtArgs->argsArrayInfo, kernelArgsStart);
    if (error != RT_ERROR_NONE) {
        FreeFail(result);
        return error;
    }

    return H2DArgCopy(result, argsBuffer, totalArgsSize);
}
```

> **说明**：这里在栈上分配 `implicitData[6]`（24 字节），`CopyKernelParamsToBuffer` 从 `argsBuffer + SIMT_IMPLICIT_PARAM_SIZE` 开始写入，因此 `argsBuffer` 的布局是 [6 隐式 uint32] + [kernel params]，与标准路径的 `ConvertSimtArgsArrayToArgsEx` 一致。

**UbArgManage**（`arg_manage_ub.cc`）：

```cpp
rtError_t UbArgManage::LoadSimtArgsFromArray(const bool useArgPool,
    const Kernel *kernel, SimtArgs *simtArgs, DavidArgLoaderResult *result)
{
    uint64_t paramTotalSize = kernel->GetParamTotalSize();
    uint32_t totalArgsSize = static_cast<uint32_t>(paramTotalSize) + SIMT_IMPLICIT_PARAM_SIZE;

    rtError_t error = AllocCopyPtr(totalArgsSize, useArgPool, result);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Alloc args copy ptr failed, size=%u, device_id=%u, stream_id=%d.",
            totalArgsSize, stream_->Device_()->Id_(), stream_->Id_());
        return error;
    }

    void *argsBuffer = result->hostAddr;
    uint32_t implicitData[6] = {
        simtArgs->blockDim.z, simtArgs->blockDim.y, simtArgs->blockDim.x,
        simtArgs->gridDim.z,  simtArgs->gridDim.y,  simtArgs->gridDim.x
    };
    errno_t ret = memcpy_s(argsBuffer, totalArgsSize, implicitData, SIMT_IMPLICIT_PARAM_SIZE);
    if (ret != EOK) {
        FreeFail(result);
        return RT_ERROR_SEC_HANDLE;
    }

    void *kernelArgsStart = static_cast<char *>(argsBuffer) + SIMT_IMPLICIT_PARAM_SIZE;
    error = CopyKernelParamsToBuffer(kernel, simtArgs->argsArrayInfo, kernelArgsStart);
    if (error != RT_ERROR_NONE) {
        FreeFail(result);
        return error;
    }

    return ParseArgsCpyWqe(result, totalArgsSize);
}
```

**XpuArgManage**（`arg_manage_xpu.cc`）：

```cpp
rtError_t XpuArgManage::LoadSimtArgsFromArray(const bool useArgPool,
    const Kernel *kernel, SimtArgs *simtArgs, DavidArgLoaderResult *result)
{
    UNUSED(useArgPool);
    UNUSED(kernel);
    UNUSED(simtArgs);
    UNUSED(result);
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}
```

**DavidStream**（`stream_david.hpp`）：

```cpp
rtError_t LoadSimtArgsFromArray(const bool useArgPool,
    const Kernel *kernel, SimtArgs *simtArgs, DavidArgLoaderResult *result)
{
    if (argManage_ != nullptr) {
        return argManage_->LoadSimtArgsFromArray(useArgPool, kernel, simtArgs, result);
    }
    result->kerArgs = nullptr;
    return RT_ERROR_NONE;
}
```

### 4.8 ApiErrorDecorator::CheckArgsWithType 新增 case — `api_error.cc`

```cpp
case RT_SIMT_ARGS_ARRAY: {
    COND_RETURN_WARN(kernel->GetKernelRegisterType() == RT_KERNEL_REG_TYPE_CPU,
        RT_ERROR_FEATURE_NOT_SUPPORT, "aicpu kernel not support.");
    COND_RETURN_AND_MSG_OUTER(!kernel->HasParamSummary(), RT_ERROR_INVALID_VALUE,
        ErrorCode::EE1001, "kernel does not have param info.");
    break;
}
```

### 4.9 RT 层 tiny stub（`api_c_tiny_stub.cc`）

```cpp
rtError_t rtLaunchSIMTKernelWithArgsArray(void *func, rtDim3 gridDim, rtDim3 blockDim,
                                          rtStream_t stm, rtKernelLaunchCfg_t *cfg, void **args)
{
    UNUSED(func); UNUSED(gridDim); UNUSED(blockDim);
    UNUSED(stm); UNUSED(cfg); UNUSED(args);
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}
```

### 4.10 提取 args 加载分支为独立函数（`aix_starsv2.cc`）

`StreamLaunchKernelV2` 中三个 args 加载分支（`simtArgs`/`argsArray`/`argsInfo`）加上公共错误处理，提取为独立函数 `LoadArgsForStreamLaunchV2`，降低函数复杂度：

```cpp
static rtError_t LoadArgsForStreamLaunchV2(
    const rtStreamLaunchKernelV2ExtendArgs_t *extendAgrs,
    const Kernel *kernel,
    Stream *dstStm,
    const rtArgsEx_t *argsInfo,
    bool &useArgPool,
    StarsArgLoaderResult &result,
    Stream *stm)
{
    rtError_t error = RT_ERROR_NONE;
    if (extendAgrs->simtArgs != nullptr) {
        uint32_t totalArgsSize = argsInfo->argsSize;
        useArgPool = useArgPool && (totalArgsSize <= STM_ARG_POOL_COPY_SIZE);
        error = static_cast<DavidStream *>(dstStm)->LoadSimtArgsFromArray(
            useArgPool, kernel, extendAgrs->simtArgs, &result);
    } else if (extendAgrs->argsArray != nullptr) {
        uint64_t paramTotalSize = kernel->GetParamTotalSize();
        useArgPool = useArgPool && (paramTotalSize <= STM_ARG_POOL_COPY_SIZE);
        error = static_cast<DavidStream *>(dstStm)->LoadArgsFromArray(
            useArgPool, kernel, extendAgrs->argsArray, &result);
    } else {
        error = static_cast<DavidStream *>(dstStm)->LoadArgsInfo(argsInfo, useArgPool, &result);
    }
    return error;
}
```

`StreamLaunchKernelV2` 中替换为：

```cpp
    error = LoadArgsForStreamLaunchV2(extendAgrs, kernel, dstStm, argsInfo, useArgPool, result, stm);
    ERROR_RETURN_MSG_INNER(error, "Failed to load args, stream_id=%d, useArgPool=%u, retCode=%#x.",
        stm->Id_(), useArgPool, static_cast<uint32_t>(error));
```

### 4.11 SIMT 隐式参数偏移 — `simtParamOffset`（方案 C）

SIMT 的 args buffer 布局为 `[6 implicit uint32(24B)][kernel params]`。硬件要求 `param_addr` 指向 kernel params 起始位置，而非 buffer 头。采用类似 AICPU `headParamOffset` 的模式，在 `AicTaskInfo` 中新增偏移字段，在 SQE 构造时补偿。

**Step 1：`AicTaskInfo` 新增字段**（`task_info_base.hpp`）

```cpp
struct AicTaskInfo {
    // ... 现有字段 ...
    uint32_t dynamicShareMemSize;
    uint32_t simtDcuSmSize;
    uint32_t simtParamOffset;  // 新增，SIMT 隐式参数偏移量，非 SIMT 时为 0
    uint64_t timeout;
    LaunchParam launchParam;
};
```

**Step 2a：David 路径 `StreamLaunchKernelV2` 中赋值**（`aix_starsv2.cc`）

`SetArgsAix` 之后、`aicTask->comm.argsSize` 之后添加：

```cpp
    SetArgsAix(stm, argsInfo, kernelTask, &result);
    aicTask->comm.argsSize = argsInfo->argsSize;
    if (extendAgrs->simtArgs != nullptr) {
        aicTask->simtParamOffset = SIMT_IMPLICIT_PARAM_SIZE;
    }
```

**Step 2b：标准路径 `StreamLaunchKernelV2` 中赋值**（`aix_stars.cc`）

`aicTask` 各字段设置之后、`InternalLaunchKernelSubmit` 之前添加：

```cpp
    aicTask->funcAddr1 = kernelPc2;
    kernel->SetPrefetchCnt1_(prefetchCnt1);
    kernel->SetPrefetchCnt2_(prefetchCnt2);

    if (extendAgrs->simtArgs != nullptr) {
        aicTask->simtParamOffset = SIMT_IMPLICIT_PARAM_SIZE;
    }
```

对应的调用方（`api_impl.cc` `RT_SIMT_ARGS_ARRAY` case）需将 `simtArgs` 传入 `launchKernelExtendArgs`，并改用 `StreamLaunchKernelV2` 直调（而非通过 `curCtx->LaunchKernel`），见 4.4 更新。

**Step 3：Stars V1 (AICore) 路径 SQE 构造**（`davinci_kernel_task.cc`，`ConstructAICoreSqeForDavinciTask` 中 L730）

```cpp
const uint64_t addr = RtPtrToValue(aicTaskInfo->comm.args) + aicTaskInfo->simtParamOffset;
sqe->paramAddrLow = static_cast<uint32_t>(addr);
sqe->param_addr_high = static_cast<uint32_t>(addr >> UINT32_BIT_NUM);
```

**Step 4：David V200 路径 SQE 构造**（`davinci_kernel_task_v200_base.cc`，`ConstructDavidAICoreSqeForDavinciTask` 中 L289）

`addr` 传参处加上偏移：

```cpp
const uint64_t addr = RtPtrToValue(aicTaskInfo->comm.args) + aicTaskInfo->simtParamOffset;
```

`comm.argsSize` **不调整**，保持总量（含隐式参数）。该字段仅在 FFTSPlus SQE 的 `res8[0]` 和 FFTS 调度上下文中使用，不影响 param_addr 指向。

## 5. 参数校验与错误码

| 校验项 | 方式 | 错误码 |
|---|---|---|
| func == nullptr | ACL Impl 层 `ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT` | `ACL_ERROR_INVALID_PARAM` |
| cfg == nullptr | 允许，转 `nullptr` 传给 RT | - |
| RT 返回 KERNEL_INVALID | `COND_RETURN_WITH_NOLOG` | `ACL_ERROR_RT_INVALID_HANDLE` |
| RT 返回 FEATURE_NOT_SUPPORT | `COND_RETURN_WITH_NOLOG` | `ACL_ERROR_RT_FEATURE_NOT_SUPPORT` |
| RT 返回其他错误 | `ERROR_RETURN_WITH_EXT_ERRCODE` | `ACL_GET_ERRCODE_RTS(rtErr)` |

## 6. Profiling 注册

| 文件 | 修改 |
|---|---|
| `src/acl/common/prof_reporter.h` | 枚举 `AclrtLaunchSIMTKernelWithArgsArray` 插入到 `AclrtLaunchKernelWithArgsArray` 之后 |
| `src/acl/aclrt_impl/toolchain/profiling_manager.cpp` | 名称映射 `"aclrtLaunchSIMTKernelWithArgsArray"` |

## 7. 修改文件清单

| 序号 | 文件 | 修改类型 |
|---|---|---|
| 1 | `include/external/acl/acl_rt.h` | 新增 `dim3` 类型定义 + 接口声明 |
| 2 | `src/inc/runtime/rt_inner_task.h` | 新增 `rtDim3` 类型定义 + RT 内部接口声明 |
| 3 | `src/runtime/core/inc/args/args_inner.h` | 新增 `RT_SIMT_ARGS_ARRAY` 枚举 + `RtArgsWithType` 扩展字段 |
| 4 | `src/acl/aclrt_impl/acl_rt_wrapper.h` | ACL_RT_FUNC_MAP 新增宏注册 |
| 5 | `src/acl/aclrt_impl/kernel.cpp` | 新增 ACL Impl 实现 |
| 6 | `src/runtime/api/api_c_standard_soc.cc` | 新增 RT 标准实现（透传 grid/block 到 RtArgsWithType，注意须加 `VISIBILITY_DEFAULT`） |
| 7 | `src/runtime/core/src/kernel/args/para_convertor.hpp` | 新增 `ConvertSimtArgsArrayToArgsEx` 声明 |
| 8 | `src/runtime/core/src/kernel/args/para_convertor.cc` | 新增 `ConvertSimtArgsArrayToArgsEx` 实现 |
| 9 | `src/runtime/core/src/api_impl/api_impl.cc` | LaunchKernelV2 新增 `case RT_SIMT_ARGS_ARRAY`（改为 `StreamLaunchKernelV2` 直调 + 传 `simtArgs`）|
| 10 | `src/runtime/core/src/api_impl/api_impl_david.cc` | LaunchKernelV2 新增 `case RT_SIMT_ARGS_ARRAY` |
| 11 | `src/runtime/core/src/api_impl/api_error.cc` | CheckArgsWithType 新增 `case RT_SIMT_ARGS_ARRAY` |
| 12 | `src/runtime/core/inc_c/aix_c.hpp` | `rtStreamLaunchKernelV2ExtendArgs_t` 新增 `simtArgs` 字段 |
| 13 | `src/runtime/core/src/launch/aix_starsv2.cc`（原 `aix_c.cc`） | `StreamLaunchKernelV2` 新增 `simtArgs` 分支；4.10 提取 `LoadArgsForStreamLaunchV2` |
| 14 | `src/runtime/core/src/kernel/arg_loader/stars_arg_manager.hpp`（原 `arg_manage_david.hpp`） | `StarsArgManager` 新增 `LoadSimtArgsFromArray` 纯虚函数 |
| 15 | `src/runtime/core/src/kernel/arg_loader/arg_manage_pcie.cc` | `PcieArgManage` 实现 `LoadSimtArgsFromArray` |
| 16 | `src/runtime/core/src/kernel/arg_loader/arg_manage_ub.cc` | `UbArgManage` 实现 `LoadSimtArgsFromArray` |
| 17 | `src/runtime/feature/xpu/arg_manage_xpu.cc` | `XpuArgManage` 实现 `LoadSimtArgsFromArray`（返回 NOT_SUPPORT）|
| 18 | `src/runtime/core/src/stream/stream_david.hpp` | `DavidStream` 新增 `LoadSimtArgsFromArray` |
| 19 | `src/runtime/api/api_c_tiny_stub.cc` | 新增 tiny stub |
| 20 | `src/acl/common/prof_reporter.h` | 新增 profiling 枚举 |
| 21 | `src/acl/aclrt_impl/toolchain/profiling_manager.cpp` | 新增 profiling 名称映射 |
| 22 | `src/runtime/core/inc/task/task_info_base.hpp` | `AicTaskInfo` 新增 `simtParamOffset` 字段（见 4.11） |
| 23 | `src/runtime/core/src/task/task_info/davinci/davinci_kernel_task.cc` | Stars V1 AICore SQE param_addr 加 `simtParamOffset` 补偿 |
| 24 | `src/runtime/core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc` | David V200 SQE param_addr 加 `simtParamOffset` 补偿（含 AICore/AIV/Mix 三路径）|
| 25 | `src/runtime/core/src/launch/aix_stars.cc` | 标准路径 `StreamLaunchKernelV2` 设 `simtParamOffset`（4.11 Step 2b）|

**不修改 UT 文件。**

## 8. 编码格式规范

- **行宽**：不超过 120 字符。超长时换行，换行后缩进 4 个空格，或按入参对齐。
- **注释**：`//` 后紧跟一个空格再写注释内容，禁止多余空格。
- **空行**：调用函数与判断该函数返回值之间不允许空行；连贯逻辑中间不得随意空行。
- **历史代码**：禁止修改已有代码的格式、缩进、换行等历史问题。仅修改本次新增功能所需的代码行。
- 使用仓库根目录 `.clang-format` 格式化本次修改的代码行。
- 禁止引入与本次需求无关的纯格式化噪声。

## 9. 风险与待确认

无。

## 10. API 参考文档更新

### 10.1 新增接口文档

在 `docs/03_api_ref/14_Kernel加载与执行.md` 中新增 `aclrtLaunchSIMTKernelWithArgsArray` 的 API 参考文档。

**操作内容**：
- 在文件头部 TOC 的函数列表中添加新条目（位于 `aclrtLaunchKernelWithArgsArray` 之后）
- 在文件末尾追加完整的 API 文档段落，包含：产品支持情况、功能说明、参数说明、返回值说明、约束说明

### 10.2 新增数据类型文档

在 `docs/03_api_ref/25_数据类型及其操作接口.md` 中新增 `dim3` 数据类型的参考文档。

**操作内容**：
- 在文件头部 TOC 的类型列表末尾添加 `dim3` 条目
- 在文件末尾追加 `dim3` typedef 结构体定义文档

### 10.3 修改文件清单补充

| 序号 | 文件 | 修改类型 |
|------|------|----------|
| 26 | `docs/03_api_ref/14_Kernel加载与执行.md` | 新增 `aclrtLaunchSIMTKernelWithArgsArray` API 参考文档 |
| 27 | `docs/03_api_ref/25_数据类型及其操作接口.md` | 新增 `dim3` 数据类型参考文档 |
