# 26. C++ API Routines

本章节描述 `acl_rt_api.h` 头文件中提供的 C++ 扩展接口。这些接口在 C++ 编译环境下提供类型安全的内存操作和简化的指针管理功能。

## 概述

`acl_rt_api.h` 是 CANN Runtime 的 C++ 扩展头文件，包含 `acl_rt.h` 头文件（`#include "acl_rt_api.h"` 会自动包含 `acl_rt.h`）。该头文件提供以下两类扩展：

1. **函数重载**：为原有 C 接口提供带额外参数的重载版本，简化调用流程。
2. **模板封装**：通过模板参数实现类型安全的指针操作，避免手动类型转换。

## 使用场景

C++ API 的主要使用场景包括：

- **类型安全的内存操作**：通过模板参数避免 `void**` 的手动类型转换，编译器自动推导指针类型。
- **简化指针管理**：模板封装自动处理指针类型转换，减少代码冗余。
- **提高开发效率**：函数重载简化接口调用，无需显式调用带额外参数的版本。
- **C++ 项目集成**：适合 C++ 开发环境，与现代 C++ 编程风格更契合。

## 接口列表

本章节包含 23 个接口，分为函数重载和模板封装两类。

### 函数重载接口

| 接口名 | 功能说明 | 对应基础接口 |
| --- | --- | --- |
| [`aclrtSynchronizeDevice(int32_t timeout)`](#aclrtSynchronizeDevice-cpp) | 阻塞当前线程直到 Device 上所有任务完成 | aclrtSynchronizeDeviceWithTimeout |
| [`aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)`](#aclrtSynchronizeStream-cpp) | 阻塞当前线程直到指定 Stream 中所有任务完成 | aclrtSynchronizeStreamWithTimeout |
| [`aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)`](#aclrtSynchronizeEvent-cpp) | 阻塞当前线程直到指定 Event 完成 | aclrtSynchronizeEventWithTimeout |
| [`aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)`](#aclrtStreamWaitEvent-cpp) | 指定 Stream 等待 Event 完成 | aclrtStreamWaitEventWithTimeout |
| [`aclrtCreateStream(aclrtStream *stream, uint32_t priority, uint32_t flag)`](#aclrtCreateStream-cpp) | 创建带优先级和标志的 Stream | aclrtCreateStreamWithConfig |
| [`aclrtCreateEvent(aclrtEvent *event, uint32_t flag)`](#aclrtCreateEvent-cpp) | 创建带标志的 Event | aclrtCreateEventExWithFlag |
| [`aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t *actualTimeout)`](#aclrtSetOpExecuteTimeOut-cpp) | 设置算子执行超时时间 | aclrtSetOpExecuteTimeOutV2 |

### 模板封装接口

| 接口名 | 功能说明 | 模板参数 |
| --- | --- | --- |
| [`aclrtMalloc(T **devPtr, size_t size, aclrtMallocConfig *cfg)`](#aclrtMalloc-cpp-1) | 在 Device 上分配内存 | T：指针类型 |
| [`aclrtMalloc(T **devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig *cfg)`](#aclrtMalloc-cpp-2) | 在 Device 上分配内存（指定策略） | T：指针类型 |
| [`aclrtMallocHost(T **hostPtr, size_t size, aclrtMallocConfig *cfg)`](#aclrtMallocHost-cpp) | 在 Host 上分配锁页内存 | T：指针类型 |
| [`aclrtMemcpy(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind)`](#aclrtMemcpy-cpp) | 实现同步内存复制 | T、U：指针类型 |
| [`aclrtMemcpyAsync(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpyAsync-cpp) | 实现异步内存复制 | T、U：指针类型 |
| [`aclrtMemcpy2d(T *dst, size_t dpitch, const U *src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind)`](#aclrtMemcpy2d-cpp) | 实现 2D 同步内存复制 | T、U：指针类型 |
| [`aclrtMemcpy2dAsync(T *dst, size_t dpitch, const U *src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpy2dAsync-cpp) | 实现 2D 异步内存复制 | T、U：指针类型 |
| [`aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex)`](#aclrtMemcpyBatch-cpp-1) | 实现批量同步内存复制（单属性） | T、U：指针类型 |
| [`aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, size_t *failIndex)`](#aclrtMemcpyBatch-cpp-2) | 实现批量同步内存复制（多属性） | T、U：指针类型 |
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-1) | 实现批量异步内存复制（单属性） | T、U：指针类型 |
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-2) | 实现批量异步内存复制（多属性） | T、U：指针类型 |
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-3) | 实现批量异步内存复制（带失败索引） | T、U：指针类型 |
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, size_t *failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-4) | 实现批量异步内存复制（完整参数） | T、U：指针类型 |
| [`aclrtPointerGetAttributes(const T *ptr, aclrtPtrAttributes *attributes)`](#aclrtPointerGetAttributes-cpp) | 获取指针属性 | T：指针类型 |
| [`aclrtHostRegister(T *ptr, uint64_t size, aclrtHostRegisterType type, T **devPtr)`](#aclrtHostRegister-cpp-1) | 注册 Host 内存并获取 Device 指针 | T：指针类型 |
| [`aclrtHostRegister(T *ptr, uint64_t size, uint32_t flag)`](#aclrtHostRegister-cpp-2) | 注册 Host 内存 | T：指针类型 |
| [`aclrtHostGetDevicePointer(T *pHost, T **pDevice, uint32_t flag)`](#aclrtHostGetDevicePointer-cpp) | 获取 Host 内存对应的 Device 指针 | T：指针类型 |
| [`aclrtHostUnregister(T *ptr)`](#aclrtHostUnregister-cpp) | 取消注册 Host 内存 | T：指针类型 |
| [`aclrtMemAllocManaged(T **devPtr, size_t size, uint32_t flags)`](#aclrtMemAllocManaged-cpp) | 分配统一内存 | T：指针类型 |
| [`aclrtMemManagedPrefetchAsync(const T *ptr, size_t size, aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-1) | 预取统一内存到指定位置 | T：指针类型 |
| [`aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count, aclrtMemManagedLocation prefetchLoc, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-2) | 批量预取统一内存到指定位置 | T：指针类型 |
| [`aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count, aclrtMemManagedLocation *prefetchLocs, size_t *prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-3) | 批量预取统一内存到多个位置 | T：指针类型 |

---

## 函数重载接口详细说明

<a id="aclrtSynchronizeDevice-cpp"></a>

### aclrtSynchronizeDevice（C++ 重载）

```cpp
aclError aclrtSynchronizeDevice(int32_t timeout)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

阻塞 Host 侧当前线程，直到 Device 上所有 Stream 中的任务都完成，支持设置超时时间。

本接口是 [`aclrtSynchronizeDeviceWithTimeout`](04_Device管理.md#aclrtSynchronizeDeviceWithTimeout) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| timeout | 输入 | 超时时间，单位毫秒。<br>若 timeout 取值大于 0，当等待时间超过 timeout 时，接口会返回超时错误码；若 timeout 取值小于或等于 0，表示无限等待，直到 Device 上所有任务完成。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

- 本接口只能在 Host 端调用。
- 仅支持在单进程场景下使用。
- 忺须先调用 [`aclrtSetDevice`](04_Device管理.md#aclrtSetDevice) 接口指定用于计算的 Device。

<br>
<br>
<br>

<a id="aclrtSynchronizeStream-cpp"></a>

### aclrtSynchronizeStream（C++ 重载）

```cpp
aclError aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

阻塞 Host 侧当前线程，直到指定 Stream 中的所有任务都完成，支持设置超时时间。

本接口是 [`aclrtSynchronizeStreamWithTimeout`](06_Stream管理.md#aclrtSynchronizeStreamWithTimeout) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输入 | Stream 的指针。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |
| timeout | 输入 | 超时时间，单位毫秒。<br>若 timeout 取值大于 0，当等待时间超过 timeout 时，接口会返回超时错误码；若 timeout 取值小于或等于 0，表示无限等待，直到 Stream 中所有任务完成。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtSynchronizeEvent-cpp"></a>

### aclrtSynchronizeEvent（C++ 重载）

```cpp
aclError aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

阻塞 Host 侧当前线程，直到指定 Event 完成，支持设置超时时间。

本接口是 [`aclrtSynchronizeEventWithTimeout`](07_Event管理.md#aclrtSynchronizeEventWithTimeout) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| event | 输入 | Event 的指针。类型定义请参见 [`aclrtEvent`](25_数据类型及其操作接口.md#aclrtEvent)。 |
| timeout | 输入 | 超时时间，单位毫秒。<br>若 timeout 取值大于 0，当等待时间超过 timeout 时，接口会返回超时错误码；若 timeout 取值小于或等于 0，表示无限等待，直到 Event 完成。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtStreamWaitEvent-cpp"></a>

### aclrtStreamWaitEvent（C++ 重载）

```cpp
aclError aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

指定 Stream 等待 Event 完成，支持设置超时时间。

本接口是 [`aclrtStreamWaitEventWithTimeout`](06_Stream管理.md#aclrtStreamWaitEventWithTimeout) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输入 | Stream 的指针。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |
| event | 输入 | Event 的指针。类型定义请参见 [`aclrtEvent`](25_数据类型及其操作接口.md#aclrtEvent)。 |
| timeout | 输入 | 超时时间，单位毫秒。<br>若 timeout 取值大于 0，当等待时间超过 timeout 时，接口会返回超时错误码；若 timeout 取值小于或等于 0，表示无限等待。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtCreateStream-cpp"></a>

### aclrtCreateStream（C++ 重载）

```cpp
aclError aclrtCreateStream(aclrtStream *stream, uint32_t priority, uint32_t flag)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

在当前进程或线程中创建 Stream，支持设置优先级和标志。

本接口是 [`aclrtCreateStreamWithConfig`](06_Stream管理.md#aclrtCreateStreamWithConfig) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输出 | Stream 的指针。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |
| priority | 输入 | Stream 优先级。<br>取值范围：[0, 7]，数值越大优先级越高。 |
| flag | 输入 | Stream 创建标志。当前支持：<br>- 0：默认值，创建普通 Stream<br>- 其他值：预留，暂不支持 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

- 不同型号的硬件支持的 Stream 最大数不同，请参见 [`aclrtCreateStream`](06_Stream管理.md#aclrtCreateStream) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtCreateEvent-cpp"></a>

### aclrtCreateEvent（C++ 重载）

```cpp
aclError aclrtCreateEvent(aclrtEvent *event, uint32_t flag)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

创建 Event，支持设置标志。

本接口是 [`aclrtCreateEventExWithFlag`](07_Event管理.md#aclrtCreateEventExWithFlag) 接口的 C++ 重载版本，简化了接口调用。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| event | 输出 | Event 的指针。类型定义请参见 [`aclrtEvent`](25_数据类型及其操作接口.md#aclrtEvent)。 |
| flag | 输入 | Event 创建标志。当前支持：<br>- 0：默认值，创建普通 Event<br>- 其他值：预留，暂不支持 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtSetOpExecuteTimeOut-cpp"></a>

### aclrtSetOpExecuteTimeOut（C++ 重载）

```cpp
aclError aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t *actualTimeout)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

设置算子执行超时时间，并返回实际设置的超时时间。

本接口是 [`aclrtSetOpExecuteTimeOutV2`](24_其他接口.md#aclrtSetOpExecuteTimeOutV2) 接口的 C++ 重载版本。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| timeout | 输入 | 算子执行超时时间，单位毫秒。 |
| actualTimeout | 输出 | 实际设置的超时时间，单位毫秒。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

---

## 模板封装接口详细说明

<a id="aclrtMalloc-cpp-1"></a>

### aclrtMalloc（C++ 模板，默认策略）

```cpp
template <typename T>
aclError aclrtMalloc(T **devPtr, size_t size, aclrtMallocConfig *cfg = nullptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

在 Device 上分配内存，使用默认内存分配策略（`ACL_MEM_MALLOC_HUGE_FIRST`）。

本接口是 [`aclrtMallocWithCfg`](11-01_设备内存分配与释放.md#aclrtMallocWithCfg) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| devPtr | 输出 | Device 上已分配内存的指针。模板参数 `T` 指定指针指向的数据类型，编译器自动推导类型。 |
| size | 输入 | 申请内存的大小，单位 Byte。<br>size 不能为 0。 |
| cfg | 输入 | 内存配置信息。类型定义请参见 [`aclrtMallocConfig`](25_数据类型及其操作接口.md#aclrtMallocConfig)。<br>默认值为 nullptr，不指定配置。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

- 内存分配策略为 `ACL_MEM_MALLOC_HUGE_FIRST`，优先使用大页内存。
- 其他约束请参见 [`aclrtMallocWithCfg`](11-01_设备内存分配与释放.md#aclrtMallocWithCfg) 接口。

<br>
<br>
<br>

<a id="aclrtMalloc-cpp-2"></a>

### aclrtMalloc（C++ 模板，指定策略）

```cpp
template <typename T>
aclError aclrtMalloc(T **devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig *cfg = nullptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

在 Device 上分配内存，支持指定内存分配策略。

本接口是 [`aclrtMallocWithCfg`](11-01_设备内存分配与释放.md#aclrtMallocWithCfg) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| devPtr | 输出 | Device 上已分配内存的指针。模板参数 `T` 指定指针指向的数据类型，编译器自动推导类型。 |
| size | 输入 | 申请内存的大小，单位 Byte。<br>size 不能为 0。 |
| policy | 输入 | 内存分配规则。类型定义请参见 [`aclrtMemMallocPolicy`](25_数据类型及其操作接口.md#aclrtMemMallocPolicy)。 |
| cfg | 输入 | 内存配置信息。类型定义请参见 [`aclrtMallocConfig`](25_数据类型及其操作接口.md#aclrtMallocConfig)。<br>默认值为 nullptr，不指定配置。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMallocWithCfg`](11-01_设备内存分配与释放.md#aclrtMallocWithCfg) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMallocHost-cpp"></a>

### aclrtMallocHost（C++ 模板）

```cpp
template <typename T>
aclError aclrtMallocHost(T **hostPtr, size_t size, aclrtMallocConfig *cfg = nullptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

在 Host 上分配锁页内存。

本接口是 [`aclrtMallocHostWithCfg`](11-02_主机内存管理.md#aclrtMallocHostWithCfg) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| hostPtr | 输出 | Host 上已分配内存的指针。模板参数 `T` 指定指针指向的数据类型，编译器自动推导类型。 |
| size | 输入 | 申请内存的大小，单位 Byte。 |
| cfg | 输入 | 内存配置信息。类型定义请参见 [`aclrtMallocConfig`](25_数据类型及其操作接口.md#aclrtMallocConfig)。<br>默认值为 nullptr，不指定配置。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtMemcpy-cpp"></a>

### aclrtMemcpy（C++ 模板）

```cpp
template <typename T, typename U>
aclError aclrtMemcpy(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现同步内存复制。

本接口是 [`aclrtMemcpy`](11-03_内存拷贝与设置.md#aclrtMemcpy) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目的内存地址指针。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMax | 输入 | 目的内存地址的最大内存长度，单位 Byte。 |
| src | 输入 | 源内存地址指针。模板参数 `U` 指定源指针指向的数据类型。 |
| count | 输入 | 内存复制的长度，单位 Byte。 |
| kind | 输入 | 内存复制的类型。类型定义请参见 [`aclrtMemcpyKind`](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpy`](11-03_内存拷贝与设置.md#aclrtMemcpy) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyAsync-cpp"></a>

### aclrtMemcpyAsync（C++ 模板）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyAsync(T *dst, size_t destMax, const U *src, size_t count,
                          aclrtMemcpyKind kind, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现异步内存复制。

本接口是 [`aclrtMemcpyAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyAsync) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目的内存地址指针。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMax | 输入 | 目的内存地址的最大内存长度，单位 Byte。 |
| src | 输入 | 源内存地址指针。模板参数 `U` 指定源指针指向的数据类型。 |
| count | 输入 | 内存复制的长度，单位 Byte。 |
| kind | 输入 | 内存复制的类型。类型定义请参见 [`aclrtMemcpyKind`](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyAsync) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpy2d-cpp"></a>

### aclrtMemcpy2d（C++ 模板）

```cpp
template <typename T, typename U>
aclError aclrtMemcpy2d(T *dst, size_t dpitch, const U *src, size_t spitch,
                       size_t width, size_t height, aclrtMemcpyKind kind)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现同步 2D 内存复制，主要用于矩阵数据的复制。

本接口是 [`aclrtMemcpy2d`](11-03_内存拷贝与设置.md#aclrtMemcpy2d) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目的内存地址指针。模板参数 `T` 指定目的指针指向的数据类型。 |
| dpitch | 输入 | 目的内存中相邻两列向量的地址距离。 |
| src | 输入 | 源内存地址指针。模板参数 `U` 指定源指针指向的数据类型。 |
| spitch | 输入 | 源内存中相邻两列向量的地址距离。 |
| width | 输入 | 待复制的数据宽度。 |
| height | 输入 | 待复制的数据高度。 |
| kind | 输入 | 内存复制的类型。类型定义请参见 [`aclrtMemcpyKind`](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpy2d`](11-03_内存拷贝与设置.md#aclrtMemcpy2d) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpy2dAsync-cpp"></a>

### aclrtMemcpy2dAsync（C++ 模板）

```cpp
template <typename T, typename U>
aclError aclrtMemcpy2dAsync(T *dst, size_t dpitch, const U *src, size_t spitch,
                            size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现异步 2D 内存复制，主要用于矩阵数据的复制。

本接口是 [`aclrtMemcpy2dAsync`](11-03_内存拷贝与设置.md#aclrtMemcpy2dAsync) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目的内存地址指针。模板参数 `T` 指定目的指针指向的数据类型。 |
| dpitch | 输入 | 目的内存中相邻两列向量的地址距离。 |
| src | 输入 | 源内存地址指针。模板参数 `U` 指定源指针指向的数据类型。 |
| spitch | 输入 | 源内存中相邻两列向量的地址距离。 |
| width | 输入 | 待复制的数据宽度。 |
| height | 输入 | 待复制的数据高度。 |
| kind | 输入 | 内存复制的类型。类型定义请参见 [`aclrtMemcpyKind`](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpy2dAsync`](11-03_内存拷贝与设置.md#aclrtMemcpy2dAsync) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatch-cpp-1"></a>

### aclrtMemcpyBatch（C++ 模板，单属性）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                          size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex = nullptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量同步内存复制，使用单一内存复制属性。

本接口是 [`aclrtMemcpyBatchV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。适用于所有复制操作使用相同属性的场景。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attr | 输入 | 内存复制属性。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| failIndex | 输出 | 预留参数，默认值为 nullptr。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatch-cpp-2"></a>

### aclrtMemcpyBatch（C++ 模板，多属性）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                          size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                          size_t *attrsIndexes, size_t numAttrs, size_t *failIndex = nullptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量同步内存复制，支持为不同复制操作指定不同的属性。

本接口是 [`aclrtMemcpyBatchV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attrs | 输入 | 内存复制属性数组。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| attrsIndexes | 输入 | 内存复制属性索引数组，用于指定 attrs 数组中每个条目适用的复制范围。 |
| numAttrs | 输入 | attrs 和 attrsIndexes 数组的长度。 |
| failIndex | 输出 | 预留参数，默认值为 nullptr。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-1"></a>

### aclrtMemcpyBatchAsync（C++ 模板，单属性）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量异步内存复制，使用单一内存复制属性。

本接口是 [`aclrtMemcpyBatchAsyncV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attr | 输入 | 内存复制属性。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchAsyncV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-2"></a>

### aclrtMemcpyBatchAsync（C++ 模板，多属性）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                               size_t *attrsIndexes, size_t numAttrs, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量异步内存复制，支持为不同复制操作指定不同的属性。

本接口是 [`aclrtMemcpyBatchAsyncV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2) 接口的 C++ 模板封装，通过模板参数 `T` 和 `U` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attrs | 输入 | 内存复制属性数组。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| attrsIndexes | 输入 | 内存复制属性索引数组，用于指定 attrs 数组中每个条目适用的复制范围。 |
| numAttrs | 输入 | attrs 和 attrsIndexes 数组的长度。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchAsyncV2`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-3"></a>

### aclrtMemcpyBatchAsync（C++ 模板，单属性带失败索引）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr attr,
                               size_t *failIndex, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量异步内存复制，使用单一内存复制属性，支持获取失败索引。

本接口是 [`aclrtMemcpyBatchAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsync) 接口的 C++ 模板封装。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attr | 输入 | 内存复制属性。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| failIndex | 输出 | 用于发生错误时指示出错的复制项下标。若错误不涉及特定复制操作，该值将为 SIZE_MAX。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsync) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-4"></a>

### aclrtMemcpyBatchAsync（C++ 模板，多属性带失败索引）

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                               size_t *attrsIndexes, size_t numAttrs, size_t *failIndex,
                               aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

实现批量异步内存复制，支持为不同复制操作指定不同的属性，并获取失败索引。

本接口是 [`aclrtMemcpyBatchAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsync) 接口的 C++ 模板封装，提供完整参数支持。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目的内存地址数组。模板参数 `T` 指定目的指针指向的数据类型。 |
| destMaxs | 输入 | 内存复制最大长度数组，用于存放每一段要复制的内存的最大长度，单位 Byte。 |
| srcs | 输入 | 源内存地址数组。模板参数 `U` 指定源指针指向的数据类型。 |
| sizes | 输入 | 内存复制长度数组，用于存放每一段要复制的内存大小，单位 Byte。 |
| numBatches | 输入 | dsts、srcs 和 sizes 数组的长度。 |
| attrs | 输入 | 内存复制属性数组。类型定义请参见 [`aclrtMemcpyBatchAttr`](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| attrsIndexes | 输入 | 内存复制属性索引数组，用于指定 attrs 数组中每个条目适用的复制范围。 |
| numAttrs | 输入 | attrs 和 attrsIndexes 数组的长度。 |
| failIndex | 输出 | 用于发生错误时指示出错的复制项下标。若错误不涉及特定复制操作，该值将为 SIZE_MAX。 |
| stream | 输入 | 指定执行内存复制任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

#### 约束说明

请参见 [`aclrtMemcpyBatchAsync`](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsync) 接口的约束说明。

<br>
<br>
<br>

<a id="aclrtPointerGetAttributes-cpp"></a>

### aclrtPointerGetAttributes（C++ 模板）

```cpp
template <typename T>
aclError aclrtPointerGetAttributes(const T *ptr, aclrtPtrAttributes *attributes)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

获取指针属性信息。

本接口是 [`aclrtPointerGetAttributes`](11-05_统一寻址.md#aclrtPointerGetAttributes) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 指针地址。模板参数 `T` 指定指针指向的数据类型。 |
| attributes | 输出 | 指针属性信息。类型定义请参见 [`aclrtPtrAttributes`](25_数据类型及其操作接口.md#aclrtPtrAttributes)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtHostRegister-cpp-1"></a>

### aclrtHostRegister（C++ 模板，返回 Device 指针）

```cpp
template <typename T>
aclError aclrtHostRegister(T *ptr, uint64_t size, aclrtHostRegisterType type, T **devPtr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

注册 Host 内存并返回对应的 Device 指针。

本接口是 [`aclrtHostRegister`](11-05_统一寻址.md#aclrtHostRegister) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | Host 内存地址指针。模板参数 `T` 指定指针指向的数据类型。 |
| size | 输入 | 注册内存的大小，单位 Byte。 |
| type | 输入 | 注册类型。类型定义请参见 [`aclrtHostRegisterType`](25_数据类型及其操作接口.md#aclrtHostRegisterType)。 |
| devPtr | 输出 | 返回的 Device 内存地址指针。类型与输入指针类型相同。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtHostRegister-cpp-2"></a>

### aclrtHostRegister（C++ 模板，使用标志）

```cpp
template <typename T>
aclError aclrtHostRegister(T *ptr, uint64_t size, uint32_t flag)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

注册 Host 内存，使用标志参数。

本接口是 [`aclrtHostRegisterV2`](11-05_统一寻址.md#aclrtHostRegisterV2) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | Host 内存地址指针。模板参数 `T` 指定指针指向的数据类型。 |
| size | 输入 | 注册内存的大小，单位 Byte。 |
| flag | 输入 | 注册标志。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtHostGetDevicePointer-cpp"></a>

### aclrtHostGetDevicePointer（C++ 模板）

```cpp
template <typename T>
aclError aclrtHostGetDevicePointer(T *pHost, T **pDevice, uint32_t flag)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

获取 Host 内存对应的 Device 指针。

本接口是 [`aclrtHostGetDevicePointer`](11-05_统一寻址.md#aclrtHostGetDevicePointer) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| pHost | 输入 | Host 内存地址指针。模板参数 `T` 指定指针指向的数据类型。 |
| pDevice | 输出 | 返回的 Device 内存地址指针。类型与输入指针类型相同。 |
| flag | 输入 | 预留参数，当前固定配置为 0。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtHostUnregister-cpp"></a>

### aclrtHostUnregister（C++ 模板）

```cpp
template <typename T>
aclError aclrtHostUnregister(T *ptr)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

取消注册 Host 内存。

本接口是 [`aclrtHostUnregister`](11-05_统一寻址.md#aclrtHostUnregister) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | Host 内存地址指针。模板参数 `T` 指定指针指向的数据类型。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtMemAllocManaged-cpp"></a>

### aclrtMemAllocManaged（C++ 模板）

```cpp
template <typename T>
aclError aclrtMemAllocManaged(T **devPtr, size_t size, uint32_t flags = ACL_RT_MEM_ATTACH_GLOBAL)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

分配统一内存，支持 Host 和 Device 统一访问。

本接口是 [`aclrtMemAllocManaged`](11-05_统一寻址.md#aclrtMemAllocManaged) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| devPtr | 输出 | 分配的统一内存指针。模板参数 `T` 指定指针指向的数据类型。 |
| size | 输入 | 申请内存的大小，单位 Byte。 |
| flags | 输入 | 内存附加标志。默认值为 `ACL_RT_MEM_ATTACH_GLOBAL`。<br>类型定义请参见统一内存相关枚举值。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-1"></a>

### aclrtMemManagedPrefetchAsync（C++ 模板，单指针）

```cpp
template <typename T>
aclError aclrtMemManagedPrefetchAsync(const T *ptr, size_t size,
                                      aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

预取统一内存到指定位置。

本接口是 [`aclrtMemManagedPrefetchAsync`](11-05_统一寻址.md#aclrtMemManagedPrefetchAsync) 接口的 C++ 模板封装，通过模板参数 `T` 实现类型安全的指针操作。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 统一内存地址指针。模板参数 `T` 指定指针指向的数据类型。 |
| size | 输入 | 预取内存的大小，单位 Byte。 |
| location | 输入 | 预取目标位置。类型定义请参见 [`aclrtMemManagedLocation`](25_数据类型及其操作接口.md#aclrtMemManagedLocation)。 |
| flags | 输入 | 预取标志，预留参数，当前固定配置为 0。 |
| stream | 输入 | 指定执行预取任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-2"></a>

### aclrtMemManagedPrefetchBatchAsync（C++ 模板，单位置）

```cpp
template <typename T>
aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                           aclrtMemManagedLocation prefetchLoc,
                                           uint64_t flags, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

批量预取统一内存到同一位置。

本接口是 [`aclrtMemManagedPrefetchBatchAsync`](11-05_统一寻址.md#aclrtMemManagedPrefetchBatchAsync) 接口的 C++ 模板封装，适用于所有预取操作目标相同位置的场景。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptrs | 输入 | 统一内存地址指针数组。模板参数 `T` 指定指针指向的数据类型。 |
| sizes | 输入 | 预取内存大小数组，单位 Byte。 |
| count | 输入 | ptrs 和 sizes 数组的长度。 |
| prefetchLoc | 输入 | 预取目标位置。类型定义请参见 [`aclrtMemManagedLocation`](25_数据类型及其操作接口.md#aclrtMemManagedLocation)。 |
| flags | 输入 | 预取标志，预留参数，当前固定配置为 0。 |
| stream | 输入 | 指定执行预取任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-3"></a>

### aclrtMemManagedPrefetchBatchAsync（C++ 模板，多位置）

```cpp
template <typename T>
aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                           aclrtMemManagedLocation *prefetchLocs,
                                           size_t *prefetchLocIdxs, size_t numPrefetchLocs,
                                           uint64_t flags, aclrtStream stream)
```

#### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

#### 功能说明

批量预取统一内存到多个不同位置。

本接口是 [`aclrtMemManagedPrefetchBatchAsync`](11-05_统一寻址.md#aclrtMemManagedPrefetchBatchAsync) 接口的 C++ 模板封装，支持为不同预取操作指定不同的目标位置。

#### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptrs | 输入 | 统一内存地址指针数组。模板参数 `T` 指定指针指向的数据类型。 |
| sizes | 输入 | 预取内存大小数组，单位 Byte。 |
| count | 输入 | ptrs 和 sizes 数组的长度。 |
| prefetchLocs | 输入 | 预取目标位置数组。类型定义请参见 [`aclrtMemManagedLocation`](25_数据类型及其操作接口.md#aclrtMemManagedLocation)。 |
| prefetchLocIdxs | 输入 | 预取位置索引数组，用于指定 prefetchLocs 数组中每个条目适用的预取范围。 |
| numPrefetchLocs | 输入 | prefetchLocs 和 prefetchLocIdxs 数组的长度。 |
| flags | 输入 | 预取标志，预留参数，当前固定配置为 0。 |
| stream | 输入 | 指定执行预取任务的 Stream。类型定义请参见 [`aclrtStream`](25_数据类型及其操作接口.md#aclrtStream)。 |

#### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [`aclError`](25_数据类型及其操作接口.md#aclError)。

<br>
<br>
<br>

---

## 使用示例

### 示例 1：使用模板分配类型安全的 Device 内存

```cpp
#include "acl_rt_api.h"

// C++ 模板方式：自动类型推导
float *devPtr = nullptr;
aclError ret = aclrtMalloc(&devPtr, 1024 * sizeof(float));  // 自动推导为 float**
if (ret != ACL_SUCCESS) {
    // 错误处理
}

// 使用内存
// ...

// 释放内存
aclrtFree(devPtr);
```

### 示例 2：使用模板进行类型安全的内存复制

```cpp
#include "acl_rt_api.h"

// Host 侧数据
float hostData[100];
// Device 侧数据
float *devData = nullptr;

aclrtMalloc(&devData, 100 * sizeof(float));

// C++ 模板方式：类型安全的内存复制
aclError ret = aclrtMemcpy(devData, 100 * sizeof(float),
                           hostData, 100 * sizeof(float),
                           ACL_MEMCPY_HOST_TO_DEVICE);
if (ret != ACL_SUCCESS) {
    // 错误处理
}
```

### 示例 3：使用函数重载简化同步等待

```cpp
#include "acl_rt_api.h"

aclrtStream stream;
aclrtCreateStream(&stream);

// 下发任务到 stream
// ...

// C++ 重载方式：直接传入超时参数
aclError ret = aclrtSynchronizeStream(stream, 5000);  // 5秒超时
if (ret != ACL_SUCCESS) {
    if (ret == ACL_ERROR_RT_TIMEOUT) {
        // 超时处理
    } else {
        // 其他错误处理
    }
}

aclrtDestroyStream(stream);
```

### 示例 4：使用模板批量内存复制

```cpp
#include "acl_rt_api.h"

// 批量复制：从 Host 到 Device
float *devPtrs[3];
float *hostPtrs[3];
size_t sizes[3] = {1024, 2048, 512};

// 分配 Device 内存
for (int i = 0; i < 3; i++) {
    aclrtMalloc(&devPtrs[i], sizes[i]);
}

// 准备 Host 数据
for (int i = 0; i < 3; i++) {
    hostPtrs[i] = new float[sizes[i] / sizeof(float)];
}

// C++ 模板方式：批量复制
aclrtMemcpyBatchAttr attr;
attr.copyKind = ACL_MEMCPY_HOST_TO_DEVICE;

aclError ret = aclrtMemcpyBatch(devPtrs, sizes, hostPtrs, sizes, 3, attr);
if (ret != ACL_SUCCESS) {
    // 错误处理
}
```

### 示例 5：使用模板注册 Host 内存

```cpp
#include "acl_rt_api.h"

// Host 侧分配内存
float *hostPtr = new float[1000];

// C++ 模板方式：注册并获取 Device 指针
float *devPtr = nullptr;
aclError ret = aclrtHostRegister(hostPtr, 1000 * sizeof(float),
                                 ACL_HOST_REGISTER_TYPE_DEV, &devPtr);
if (ret != ACL_SUCCESS) {
    // 错误处理
}

// 现在可以通过 devPtr 在 Device 侧访问该内存
// ...

// 取消注册
aclrtHostUnregister(hostPtr);
delete[] hostPtr;
```

### 示例 6：使用统一内存模板接口

```cpp
#include "acl_rt_api.h"

// C++ 模板方式：分配统一内存
float *managedPtr = nullptr;
aclError ret = aclrtMemAllocManaged(&managedPtr, 1024 * sizeof(float));
if (ret != ACL_SUCCESS) {
    // 错误处理
}

// 可以在 Host 和 Device 侧统一访问
// Host 侧初始化
for (int i = 0; i < 1024; i++) {
    managedPtr[i] = static_cast<float>(i);
}

// 预取到 Device
aclrtStream stream;
aclrtCreateStream(&stream);
aclrtMemManagedPrefetchAsync(managedPtr, 1024 * sizeof(float),
                             ACL_MEM_MANAGED_LOCATION_DEVICE, 0, stream);
aclrtSynchronizeStream(stream);

// Device 侧处理
// ...

// 释放内存
aclrtFree(managedPtr);
aclrtDestroyStream(stream);
```

---

## 使用约束

### 编译环境要求

- 仅在 C++ 编译环境下可用（`__cplusplus` 宏定义存在时）。
- C 编译环境下，该头文件仅包含 `acl_rt.h`，不提供上述扩展接口。

### 模板参数约束

- 模板参数 `T` 和 `U` 必须是有效类型，不能是 `void`（需显式指定具体类型）。
- 编译器会自动进行类型推导，确保指针类型匹配。

### 接口兼容性

- 所有 C++ 模板接口和函数重载接口在功能上与对应的 C 接口完全等价。
- 可以在同一项目中混用 C 接口和 C++ 接口。
- C++ 接口不引入额外的性能开销，仅提供类型安全和调用便捷性。