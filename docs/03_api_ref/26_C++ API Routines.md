# 26. C++ API Routines

本章节介绍 ACL Runtime API 的 C++ 高层封装接口。这些接口使用 C++ 模板和函数重载特性，提供类型安全和更简洁的调用方式。

## 概述

### 功能说明

C++ API Routines 提供以下优势：

- **类型安全**：模板接口避免 `void*` 类型转换错误，编译器自动检查类型一致性
- **简化调用**：函数重载减少参数数量，降低使用复杂度
- **零开销**：`static inline` 函数在编译时展开，无运行时性能开销
- **向后兼容**：仅在 C++ 编译环境下生效，不影响现有 C 代码

### 头文件引用

使用 C++ 封装接口时，只需引用标准头文件：

```cpp
#include "acl/acl_rt.h"  // 自动包含 acl_rt_cxx.h
```

或显式引用 C++ 头文件：

```cpp
#include "acl/acl_rt_cxx.h"
```

### 编译要求

- 使用 C++ 编译器（如 `g++`、`clang++`）
- 启用 C++11 或更高标准（`-std=c++11`）
- 定义 `__cplusplus` 宏（编译器自动定义）

### 与 C API 的关系

C++ 封装接口是底层 C API 的轻量封装，具体对应关系如下：

| C++ 接口 | 底层 C API | 说明 |
| --- | --- | --- |
| `aclrtSynchronizeDevice(timeout)` | `aclrtSynchronizeDeviceWithTimeout` | 设备同步（简化参数） |
| `aclrtSynchronizeStream(stream, timeout)` | `aclrtSynchronizeStreamWithTimeout` | 流同步（简化参数） |
| `aclrtSynchronizeEvent(event, timeout)` | `aclrtSynchronizeEventWithTimeout` | 事件同步（简化参数） |
| `aclrtStreamWaitEvent(stream, event, timeout)` | `aclrtStreamWaitEventWithTimeout` | 流等待事件（简化参数） |
| `aclrtCreateStream(stream, priority, flag)` | `aclrtCreateStreamWithConfig` | 创建流（简化参数） |
| `aclrtCreateEvent(event, flag)` | `aclrtCreateEventExWithFlag` | 创建事件（简化参数） |
| `aclrtSetOpExecuteTimeOut(timeout, actualTimeout)` | `aclrtSetOpExecuteTimeOutV2` | 设置算子超时（简化参数） |
| `aclrtMalloc<T>` | `aclrtMallocWithCfg` | 模板化设备内存分配 |
| `aclrtMallocHost<T>` | `aclrtMallocHostWithCfg` | 模板化主机内存分配 |
| `aclrtMemcpy<T, U>` | `aclrtMemcpy` | 模板化内存拷贝 |
| `aclrtMemcpyAsync<T, U>` | `aclrtMemcpyAsync` | 模板化异步内存拷贝 |
| `aclrtMemcpy2d<T, U>` | `aclrtMemcpy2d` | 模板化2D内存拷贝 |
| `aclrtMemcpy2dAsync<T, U>` | `aclrtMemcpy2dAsync` | 模板化异步2D内存拷贝 |
| `aclrtMemcpyBatch<T, U>` | `aclrtMemcpyBatchV2` | 模板化批量内存拷贝 |
| `aclrtMemcpyBatchAsync<T, U>` | `aclrtMemcpyBatchAsyncV2` | 模板化异步批量内存拷贝 |
| `aclrtPointerGetAttributes<T>` | `aclrtPointerGetAttributes` | 模板化指针属性查询 |
| `aclrtHostRegister<T>` | `aclrtHostRegister` / `aclrtHostRegisterV2` | 模板化主机内存注册 |
| `aclrtHostGetDevicePointer<T>` | `aclrtHostGetDevicePointer` | 模板化获取设备指针 |
| `aclrtHostUnregister<T>` | `aclrtHostUnregister` | 模板化主机内存注销 |
| `aclrtMemAllocManaged<T>` | `aclrtMemAllocManaged` | 模板化统一内存分配 |
| `aclrtMemManagedPrefetchAsync<T>` | `aclrtMemManagedPrefetchAsync` | 模板化统一内存预取 |
| `aclrtMemManagedPrefetchBatchAsync<T>` | `aclrtMemManagedPrefetchBatchAsync` | 模板化批量统一内存预取 |

## 函数重载接口

### 同步等待类

- [`aclError aclrtSynchronizeDevice(int32_t timeout)`](#aclrtSynchronizeDevice)：设备同步（带超时参数）。
- [`aclError aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)`](#aclrtSynchronizeStream)：流同步（带超时参数）。
- [`aclError aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)`](#aclrtSynchronizeEvent)：事件同步（带超时参数）。
- [`aclError aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)`](#aclrtStreamWaitEvent)：流等待事件（带超时参数）。

### 创建类

- [`aclError aclrtCreateStream(aclrtStream \*stream, uint32_t priority, uint32_t flag)`](#aclrtCreateStream)：创建流（带配置参数）。
- [`aclError aclrtCreateEvent(aclrtEvent \*event, uint32_t flag)`](#aclrtCreateEvent)：创建事件（带标志参数）。

### 配置类

- [`aclError aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t \*actualTimeout)`](#aclrtSetOpExecuteTimeOut)：设置算子执行超时。

## 模板封装接口

### 内存分配模板

- [`template <typename T> aclError aclrtMalloc(T \*\*devPtr, size_t size, aclrtMallocConfig \*cfg = nullptr)`](#aclrtMalloc)：模板化设备内存分配（默认分配策略）。
- [`template <typename T> aclError aclrtMalloc(T \*\*devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig \*cfg = nullptr)`](#aclrtMalloc-policy)：模板化设备内存分配（指定分配策略）。
- [`template <typename T> aclError aclrtMallocHost(T \*\*hostPtr, size_t size, aclrtMallocConfig \*cfg = nullptr)`](#aclrtMallocHost)：模板化主机内存分配。
- [`template <typename T> aclError aclrtMemAllocManaged(T \*\*devPtr, size_t size, uint32_t flags = ACL_RT_MEM_ATTACH_GLOBAL)`](#aclrtMemAllocManaged)：模板化统一内存分配。

### 内存拷贝模板

- [`template <typename T, typename U> aclError aclrtMemcpy(T \*dst, size_t destMax, const U \*src, size_t count, aclrtMemcpyKind kind)`](#aclrtMemcpy)：模板化内存拷贝。
- [`template <typename T, typename U> aclError aclrtMemcpyAsync(T \*dst, size_t destMax, const U \*src, size_t count, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpyAsync)：模板化异步内存拷贝。
- [`template <typename T, typename U> aclError aclrtMemcpy2d(T \*dst, size_t dpitch, const U \*src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind)`](#aclrtMemcpy2d)：模板化2D内存拷贝。
- [`template <typename T, typename U> aclError aclrtMemcpy2dAsync(T \*dst, size_t dpitch, const U \*src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpy2dAsync)：模板化异步2D内存拷贝。
- [`template <typename T, typename U> aclError aclrtMemcpyBatch(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t \*failIndex = nullptr)`](#aclrtMemcpyBatch)：模板化批量内存拷贝（单一属性）。
- [`template <typename T, typename U> aclError aclrtMemcpyBatch(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr \*attrs, size_t \*attrsIndexes, size_t numAttrs, size_t \*failIndex = nullptr)`](#aclrtMemcpyBatch-multi)：模板化批量内存拷贝（多属性）。
- [`template <typename T, typename U> aclError aclrtMemcpyBatchAsync(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)`](#aclrtMemcpyBatchAsync)：模板化异步批量内存拷贝（单一属性）。
- [`template <typename T, typename U> aclError aclrtMemcpyBatchAsync(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr \*attrs, size_t \*attrsIndexes, size_t numAttrs, aclrtStream stream)`](#aclrtMemcpyBatchAsync-multi)：模板化异步批量内存拷贝（多属性）。
- [`template <typename T, typename U> aclError aclrtMemcpyBatchAsync(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t \*failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-fail)：模板化异步批量内存拷贝（带失败索引）。
- [`template <typename T, typename U> aclError aclrtMemcpyBatchAsync(T \*\*dsts, size_t \*destMaxs, U \*\*srcs, size_t \*sizes, size_t numBatches, aclrtMemcpyBatchAttr \*attrs, size_t \*attrsIndexes, size_t numAttrs, size_t \*failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-multi-fail)：模板化异步批量内存拷贝（多属性带失败索引）。

### 主机内存管理模板

- [`template <typename T> aclError aclrtHostRegister(T \*ptr, uint64_t size, aclrtHostRegisterType type, T \*\*devPtr)`](#aclrtHostRegister)：模板化主机内存注册（获取设备指针）。
- [`template <typename T> aclError aclrtHostRegister(T \*ptr, uint64_t size, uint32_t flag)`](#aclrtHostRegister-flag)：模板化主机内存注册（标志方式）。
- [`template <typename T> aclError aclrtHostGetDevicePointer(T \*pHost, T \*\*pDevice, uint32_t flag)`](#aclrtHostGetDevicePointer)：模板化获取设备指针。
- [`template <typename T> aclError aclrtHostUnregister(T \*ptr)`](#aclrtHostUnregister)：模板化主机内存注销。

### 指针属性模板

- [`template <typename T> aclError aclrtPointerGetAttributes(const T \*ptr, aclrtPtrAttributes \*attributes)`](#aclrtPointerGetAttributes)：模板化指针属性查询。

### 统一内存预取模板

- [`template <typename T> aclError aclrtMemManagedPrefetchAsync(const T \*ptr, size_t size, aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync)：模板化统一内存异步预取。
- [`template <typename T> aclError aclrtMemManagedPrefetchBatchAsync(const T \*\*ptrs, size_t \*sizes, size_t count, aclrtMemManagedLocation prefetchLoc, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchBatchAsync)：模板化批量统一内存异步预取（单一位置）。
- [`template <typename T> aclError aclrtMemManagedPrefetchBatchAsync(const T \*\*ptrs, size_t \*sizes, size_t count, aclrtMemManagedLocation \*prefetchLocs, size_t \*prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchBatchAsync-multi)：模板化批量统一内存异步预取（多位置）。

---

<br>
<br>
<br>

<a id="aclrtSynchronizeDevice"></a>

## aclrtSynchronizeDevice

```cpp
static inline aclError aclrtSynchronizeDevice(int32_t timeout)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

阻塞当前主机线程，等待 Device 上所有 Stream 完成任务，支持设置超时时间。

这是 [aclrtSynchronizeDeviceWithTimeout](04_Device管理.md#aclrtSynchronizeDeviceWithTimeout) 的 C++ 重载版本，简化了调用方式，仅需提供超时参数。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| timeout | 输入 | 超时时间（毫秒）。取值范围：<br>- `-1`：无限等待，直到 Device 上所有任务完成<br>- `0`：立即返回，仅检查任务状态<br>- `> 0`：等待指定毫秒数，超时后返回 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

可能的返回值：

- **ACL_SUCCESS**：Device 上所有任务已完成
- **ACL_ERROR_RT_DEVICE_SYNC_TIMEOUT**：等待超时
- **ACL_ERROR_INVALID_PARAM**：参数无效

### 约束说明

- 仅在 C++ 编译环境下可用（需定义 `__cplusplus`）
- 建议设置合理的超时值，避免无限等待导致程序卡死
- 应尽量少使用设备同步，以免阻塞主机线程

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 初始化 ACL
    aclInit(nullptr);
    
    // 设置 Device
    aclrtSetDevice(0);
    
    // 执行一些异步任务...
    
    // 等待 Device 任务完成，超时 5000ms
    aclError ret = aclrtSynchronizeDevice(5000);
    if (ret == ACL_SUCCESS) {
        printf("Device tasks completed\n");
    } else if (ret == ACL_ERROR_RT_DEVICE_SYNC_TIMEOUT) {
        printf("Timeout: Device tasks not completed in 5000ms\n");
    }
    
    return 0;
}
```

### 参见

[aclrtSynchronizeDeviceWithTimeout](04_Device管理.md#aclrtSynchronizeDeviceWithTimeout)

---

<br>
<br>
<br>

<a id="aclrtSynchronizeStream"></a>

## aclrtSynchronizeStream

```cpp
static inline aclError aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

阻塞当前主机线程，等待指定 Stream 中所有任务完成，支持设置超时时间。

这是 [aclrtSynchronizeStreamWithTimeout](06_Stream管理.md#aclrtSynchronizeStreamWithTimeout) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输入 | 待同步的 Stream 指针。 |
| timeout | 输入 | 超时时间（毫秒）。取值范围：<br>- `-1`：无限等待<br>- `0`：立即返回<br>- `> 0`：等待指定毫秒数 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

可能的返回值：

- **ACL_SUCCESS**：Stream 任务已完成
- **ACL_ERROR_RT_STREAM_SYNC_TIMEOUT**：等待超时
- **ACL_ERROR_INVALID_PARAM**：参数无效

### 约束说明

- 仅在 C++ 编译环境下可用
- 流同步比设备同步粒度更细，推荐使用

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    // 在 Stream 上执行异步任务...
    aclrtMemcpyAsync(dst, size, src, size, ACL_MEMCPY_HOST_TO_DEVICE, stream);
    
    // 等待 Stream 任务完成，超时 3000ms
    aclError ret = aclrtSynchronizeStream(stream, 3000);
    if (ret == ACL_SUCCESS) {
        printf("Stream tasks completed\n");
    }
    
    aclrtDestroyStream(stream);
    return 0;
}
```

### 参见

[aclrtSynchronizeStreamWithTimeout](06_Stream管理.md#aclrtSynchronizeStreamWithTimeout)

---

<br>
<br>
<br>

<a id="aclrtSynchronizeEvent"></a>

## aclrtSynchronizeEvent

```cpp
static inline aclError aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

阻塞当前主机线程，等待指定 Event 完成，支持设置超时时间。

这是 [aclrtSynchronizeEventWithTimeout](07_Event管理.md#aclrtSynchronizeEventWithTimeout) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| event | 输入 | 待同步的 Event 指针。 |
| timeout | 输入 | 超时时间（毫秒）。取值范围：<br>- `-1`：无限等待<br>- `0`：立即返回<br>- `> 0`：等待指定毫秒数 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

可能的返回值：

- **ACL_SUCCESS**：Event 已完成
- **ACL_ERROR_RT_EVENT_SYNC_TIMEOUT**：等待超时
- **ACL_ERROR_INVALID_PARAM**：参数无效

### 约束说明

- 仅在 C++ 编译环境下可用
- Event 同步是粒度最细的同步方式，适合精细控制

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtEvent event;
    aclrtCreateStream(&stream);
    aclrtCreateEvent(&event);
    
    // 在 Stream 上执行任务并记录 Event
    aclrtMemcpyAsync(dst, size, src, size, ACL_MEMCPY_HOST_TO_DEVICE, stream);
    aclrtRecordEvent(event, stream);
    
    // 等待 Event 完成，超时 2000ms
    aclError ret = aclrtSynchronizeEvent(event, 2000);
    if (ret == ACL_SUCCESS) {
        printf("Event completed\n");
    }
    
    aclrtDestroyEvent(event);
    aclrtDestroyStream(stream);
    return 0;
}
```

### 参见

[aclrtSynchronizeEventWithTimeout](07_Event管理.md#aclrtSynchronizeEventWithTimeout)

---

<br>
<br>
<br>

<a id="aclrtStreamWaitEvent"></a>

## aclrtStreamWaitEvent

```cpp
static inline aclError aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

使指定 Stream 等待 Event 完成，支持设置超时时间。

这是 [aclrtStreamWaitEventWithTimeout](06_Stream管理.md#aclrtStreamWaitEventWithTimeout) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输入 | 需要等待 Event 的 Stream 指针。 |
| event | 输入 | 被等待的 Event 指针。 |
| timeout | 输入 | 超时时间（毫秒）。取值范围：<br>- `-1`：无限等待<br>- `0`：立即返回<br>- `> 0`：等待指定毫秒数 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 用于实现 Stream 间的同步

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream1, stream2;
    aclrtEvent event;
    
    aclrtCreateStream(&stream1);
    aclrtCreateStream(&stream2);
    aclrtCreateEvent(&event);
    
    // Stream1 执行任务并记录 Event
    aclrtMemcpyAsync(dst1, size, src1, size, ACL_MEMCPY_HOST_TO_DEVICE, stream1);
    aclrtRecordEvent(event, stream1);
    
    // Stream2 等待 Event，实现 Stream 间同步
    aclError ret = aclrtStreamWaitEvent(stream2, event, -1);
    if (ret == ACL_SUCCESS) {
        // Stream2 的后续任务会在 Stream1 完成后执行
        aclrtMemcpyAsync(dst2, size, src2, size, ACL_MEMCPY_HOST_TO_DEVICE, stream2);
    }
    
    return 0;
}
```

### 参见

[aclrtStreamWaitEventWithTimeout](06_Stream管理.md#aclrtStreamWaitEventWithTimeout)

---

<br>
<br>
<br>

<a id="aclrtCreateStream"></a>

## aclrtCreateStream

```cpp
static inline aclError aclrtCreateStream(aclrtStream *stream, uint32_t priority, uint32_t flag)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

创建 Stream，支持设置优先级和配置标志。

这是 [aclrtCreateStreamWithConfig](06_Stream管理.md#aclrtCreateStreamWithConfig) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| stream | 输出 | 创建的 Stream 指针。 |
| priority | 输入 | Stream 优先级。取值范围：0-7，数值越大优先级越高。 |
| flag | 输入 | Stream 配置标志。参见 [aclrtCreateStreamWithConfig](06_Stream管理.md#aclrtCreateStreamWithConfig) 的参数说明。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 可创建不同优先级的 Stream，用于任务调度

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream highPriorityStream;
    
    // 创建高优先级 Stream
    aclError ret = aclrtCreateStream(&highPriorityStream, 7, 0);
    if (ret == ACL_SUCCESS) {
        printf("High priority stream created\n");
        // 使用高优先级 Stream 执行关键任务
    }
    
    aclrtDestroyStream(highPriorityStream);
    return 0;
}
```

### 参见

[aclrtCreateStreamWithConfig](06_Stream管理.md#aclrtCreateStreamWithConfig)

---

<br>
<br>
<br>

<a id="aclrtCreateEvent"></a>

## aclrtCreateEvent

```cpp
static inline aclError aclrtCreateEvent(aclrtEvent *event, uint32_t flag)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

创建 Event，支持设置配置标志。

这是 [aclrtCreateEventExWithFlag](07_Event管理.md#aclrtCreateEventExWithFlag) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| event | 输出 | 创建的 Event 指针。 |
| flag | 输入 | Event 配置标志。取值：<br>- `ACL_EVENT_SYNC`：创建同步 Event |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtEvent syncEvent;
    
    // 创建同步 Event
    aclError ret = aclrtCreateEvent(&syncEvent, ACL_EVENT_SYNC);
    if (ret == ACL_SUCCESS) {
        printf("Sync event created\n");
        // 用于 Stream 同步
    }
    
    aclrtDestroyEvent(syncEvent);
    return 0;
}
```

### 参见

[aclrtCreateEventExWithFlag](07_Event管理.md#aclrtCreateEventExWithFlag)

---

<br>
<br>
<br>

<a id="aclrtSetOpExecuteTimeOut"></a>

## aclrtSetOpExecuteTimeOut

```cpp
static inline aclError aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t *actualTimeout)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

设置算子执行超时时间。

这是 [aclrtSetOpExecuteTimeOutV2](12_执行控制.md#aclrtSetOpExecuteTimeOutV2) 的 C++ 重载版本，简化了调用方式。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| timeout | 输入 | 设置的超时时间（毫秒）。 |
| actualTimeout | 输出 | 实际生效的超时时间（毫秒）。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    uint64_t actualTimeout;
    
    // 设置算子执行超时为 10000ms
    aclError ret = aclrtSetOpExecuteTimeOut(10000, &actualTimeout);
    if (ret == ACL_SUCCESS) {
        printf("Timeout set: %llu ms\n", actualTimeout);
    }
    
    return 0;
}
```

### 参见

[aclrtSetOpExecuteTimeOutV2](12_执行控制.md#aclrtSetOpExecuteTimeOutV2)

---

<br>
<br>
<br>

<a id="aclrtMalloc"></a>

## aclrtMalloc (模板)

```cpp
template <typename T>
static inline aclError aclrtMalloc(T **devPtr, size_t size, aclrtMallocConfig *cfg = nullptr)

template <typename T>
static inline aclError aclrtMalloc(T **devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig *cfg = nullptr)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

在 Device 上分配类型安全的内存，避免 `void*` 类型转换错误。这是 [aclrtMallocWithCfg](11-01_设备内存分配与释放.md#aclrtMallocWithCfg) 的 C++ 模板封装版本。

模板参数 `T` 决定返回指针的类型，编译器会自动检查类型一致性，减少运行时错误。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| devPtr | 输出 | 指向类型 `T` 的设备内存指针。编译器会检查类型一致性。 |
| size | 输入 | 内存大小（字节）。 |
| policy | 输入 | 内存分配策略，默认为 `ACL_MEM_MALLOC_HUGE_FIRST`。参见 [aclrtMemMallocPolicy](25_数据类型及其操作接口.md#aclrtMemMallocPolicy)。 |
| cfg | 输入 | 内存分配配置，默认为 `nullptr`。参见 [aclrtMallocConfig](25_数据类型及其操作接口.md#aclrtMallocConfig)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- `T` 必须是有效的 C++ 类型
- 返回的指针类型由模板参数 `T` 决定
- 需启用 C++11 或更高标准

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 示例 1: 分配 int 类型数组（默认分配策略）
    int *intArray = nullptr;
    aclError ret = aclrtMalloc(&intArray, sizeof(int) * 100);
    if (ret == ACL_SUCCESS) {
        printf("Allocated int array: %p\n", intArray);
        // 类型安全使用，编译器检查类型
        intArray[0] = 42;
    }
    
    // 示例 2: 分配 float 类型数组，指定分配策略
    float *floatArray = nullptr;
    ret = aclrtMalloc(&floatArray, sizeof(float) * 1000, ACL_MEM_MALLOC_NORMAL_ONLY);
    if (ret == ACL_SUCCESS) {
        printf("Allocated float array: %p\n", floatArray);
        floatArray[0] = 3.14f;
    }
    
    // 示例 3: 分配结构体数组
    struct DataStruct {
        int id;
        float value;
    };
    DataStruct *structArray = nullptr;
    ret = aclrtMalloc(&structArray, sizeof(DataStruct) * 50);
    if (ret == ACL_SUCCESS) {
        structArray[0].id = 1;
        structArray[0].value = 1.0f;
    }
    
    // 释放内存
    aclrtFree(intArray);
    aclrtFree(floatArray);
    aclrtFree(structArray);
    
    return 0;
}
```

### 类型安全优势

对比 C API：

```cpp
// C API - 容易出错
void *devPtr;
aclrtMallocWithCfg(&devPtr, 1024, ACL_MEM_MALLOC_HUGE_FIRST, nullptr);
int *intPtr = (int *)devPtr;  // 手动类型转换，可能出错

// C++ API - 类型安全
int *devPtr;
aclrtMalloc(&devPtr, 1024);  // 编译器自动检查类型
// 无需手动类型转换
```

### 参见

[aclrtMallocWithCfg](11-01_设备内存分配与释放.md#aclrtMallocWithCfg)

---

<br>
<br>
<br>

<a id="aclrtMallocHost"></a>

## aclrtMallocHost (模板)

```cpp
template <typename T>
static inline aclError aclrtMallocHost(T **hostPtr, size_t size, aclrtMallocConfig *cfg = nullptr)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

在 Host 上分配类型安全的锁页内存（Pinned Memory），避免 `void*` 类型转换错误。这是 [aclrtMallocHostWithCfg](11-02_主机内存管理.md#aclrtMallocHostWithCfg) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| hostPtr | 输出 | 指向类型 `T` 的主机内存指针。编译器会检查类型一致性。 |
| size | 输入 | 内存大小（字节）。 |
| cfg | 输入 | 内存分配配置，默认为 `nullptr`。参见 [aclrtMallocConfig](25_数据类型及其操作接口.md#aclrtMallocConfig)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 分配的是锁页内存，DMA 传输效率更高
- 使用后需调用 `aclrtFreeHost` 释放

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 分配 int 类型主机锁页内存
    int *hostIntArray = nullptr;
    aclError ret = aclrtMallocHost(&hostIntArray, sizeof(int) * 100);
    if (ret == ACL_SUCCESS) {
        printf("Host memory allocated: %p\n", hostIntArray);
        // 直接在 Host 上操作
        hostIntArray[0] = 42;
        
        // 传输到 Device
        int *devIntArray = nullptr;
        aclrtMalloc(&devIntArray, sizeof(int) * 100);
        aclrtMemcpy(devIntArray, sizeof(int) * 100, hostIntArray, sizeof(int) * 100, ACL_MEMCPY_HOST_TO_DEVICE);
        
        aclrtFree(devIntArray);
    }
    
    aclrtFreeHost(hostIntArray);
    return 0;
}
```

### 参见

[aclrtMallocHostWithCfg](11-02_主机内存管理.md#aclrtMallocHostWithCfg)

---

<br>
<br>
<br>

<a id="aclrtMemAllocManaged"></a>

## aclrtMemAllocManaged (模板)

```cpp
template <typename T>
static inline aclError aclrtMemAllocManaged(T **devPtr, size_t size, uint32_t flags = ACL_RT_MEM_ATTACH_GLOBAL)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

分配统一内存（Managed Memory），Host 和 Device 都可以访问，由系统自动管理数据迁移。这是 [aclrtMemAllocManaged](11-05_统一寻址.md#aclrtMemAllocManaged) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| devPtr | 输出 | 指向类型 `T` 的统一内存指针。Host 和 Device 都可访问。 |
| size | 输入 | 内存大小（字节）。 |
| flags | 输入 | 内存附加标志，默认为 `ACL_RT_MEM_ATTACH_GLOBAL`。参见 [aclrtMemAllocManaged](11-05_统一寻址.md#aclrtMemAllocManaged) 的参数说明。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 统一内存简化内存管理，但可能有性能开销
- 使用后需调用 `aclrtFree` 释放

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 分配统一内存
    int *managedArray = nullptr;
    aclError ret = aclrtMemAllocManaged(&managedArray, sizeof(int) * 100);
    if (ret == ACL_SUCCESS) {
        // Host 上直接访问
        managedArray[0] = 42;
        
        // Device 上也可以访问（系统自动迁移数据）
        // 在 Device 上执行的核函数可以直接使用 managedArray
        
        aclrtFree(managedArray);
    }
    
    return 0;
}
```

### 参见

[aclrtMemAllocManaged](11-05_统一寻址.md#aclrtMemAllocManaged)

---

<br>
<br>
<br>

<a id="aclrtMemcpy"></a>

## aclrtMemcpy (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpy(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

同步内存拷贝，支持不同类型的源和目标指针。这是 [aclrtMemcpy](11-03_内存拷贝与设置.md#aclrtMemcpy) 的 C++ 模板封装版本。

模板参数 `T` 和 `U` 分别指定目标和源指针的类型，编译器自动处理类型转换。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目标内存指针，类型为 `T*`。 |
| destMax | 输入 | 目标内存最大长度（字节）。 |
| src | 输入 | 源内存指针，类型为 `const U*`。 |
| count | 输入 | 拷贝字节数。 |
| kind | 输入 | 拷贝方向。参见 [aclrtMemcpyKind](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 源和目标类型可以不同（编译器自动转换）

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 示例 1: Host to Device，不同类型指针
    int *hostIntArray = new int[100];
    float *devFloatArray = nullptr;
    
    aclrtMallocHost(&hostIntArray, sizeof(int) * 100);
    aclrtMalloc(&devFloatArray, sizeof(float) * 100);
    
    // 类型安全的拷贝（int* -> float*）
    aclError ret = aclrtMemcpy(devFloatArray, sizeof(float) * 100, 
                               hostIntArray, sizeof(int) * 100, 
                               ACL_MEMCPY_HOST_TO_DEVICE);
    
    // 示例 2: Device to Host
    float *hostResultArray = nullptr;
    aclrtMallocHost(&hostResultArray, sizeof(float) * 100);
    
    ret = aclrtMemcpy(hostResultArray, sizeof(float) * 100,
                      devFloatArray, sizeof(float) * 100,
                      ACL_MEMCPY_DEVICE_TO_HOST);
    
    aclrtFree(devFloatArray);
    aclrtFreeHost(hostIntArray);
    aclrtFreeHost(hostResultArray);
    
    return 0;
}
```

### 参见

[aclrtMemcpy](11-03_内存拷贝与设置.md#aclrtMemcpy)

---

<br>
<br>
<br>

<a id="aclrtMemcpyAsync"></a>

## aclrtMemcpyAsync (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpyAsync(T *dst, size_t destMax, const U *src, size_t count,
                                        aclrtMemcpyKind kind, aclrtStream stream)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

异步内存拷贝，支持不同类型的源和目标指针。这是 [aclrtMemcpyAsync](11-03_内存拷贝与设置.md#aclrtMemcpyAsync) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目标内存指针，类型为 `T*`。 |
| destMax | 输入 | 目标内存最大长度（字节）。 |
| src | 输入 | 源内存指针，类型为 `const U*`。 |
| count | 输入 | 拷贝字节数。 |
| kind | 输入 | 拷贝方向。参见 [aclrtMemcpyKind](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |
| stream | 输入 | 异步 Stream。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 异步接口，需调用同步接口等待完成

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    int *hostData = nullptr;
    float *devData = nullptr;
    
    aclrtMallocHost(&hostData, sizeof(int) * 100);
    aclrtMalloc(&devData, sizeof(float) * 100);
    
    // 异步拷贝（类型安全）
    aclError ret = aclrtMemcpyAsync(devData, sizeof(float) * 100,
                                     hostData, sizeof(int) * 100,
                                     ACL_MEMCPY_HOST_TO_DEVICE, stream);
    
    // 等待完成
    aclrtSynchronizeStream(stream, -1);
    
    aclrtFree(devData);
    aclrtFreeHost(hostData);
    aclrtDestroyStream(stream);
    
    return 0;
}
```

### 参见

[aclrtMemcpyAsync](11-03_内存拷贝与设置.md#aclrtMemcpyAsync)

---

<br>
<br>
<br>

<a id="aclrtMemcpy2d"></a>

## aclrtMemcpy2d (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpy2d(T *dst, size_t dpitch, const U *src, size_t spitch,
                                     size_t width, size_t height, aclrtMemcpyKind kind)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

同步 2D 内存拷贝，支持不同类型的源和目标指针。这是 [aclrtMemcpy2d](11-03_内存拷贝与设置.md#aclrtMemcpy2d) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目标内存起始地址，类型为 `T*`。 |
| dpitch | 输入 | 目标内存每行的字节数（包含 padding）。 |
| src | 输入 | 源内存起始地址，类型为 `const U*`。 |
| spitch | 输入 | 源内存每行的字节数（包含 padding）。 |
| width | 输入 | 拷贝宽度（字节）。 |
| height | 输入 | 拷贝高度（行数）。 |
| kind | 输入 | 拷贝方向。参见 [aclrtMemcpyKind](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 适用于 2D 数组或图像数据的拷贝

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 分配 2D 数组（10x20 的 int 数组）
    int *host2DArray = nullptr;
    float *dev2DArray = nullptr;
    
    size_t hostPitch = sizeof(int) * 20;  // 每行 20 个 int
    size_t devPitch = sizeof(float) * 20; // 每行 20 个 float
    
    aclrtMallocHost(&host2DArray, hostPitch * 10);
    aclrtMalloc(&dev2DArray, devPitch * 10);
    
    // 2D 拷贝（类型安全）
    aclError ret = aclrtMemcpy2d(dev2DArray, devPitch,
                                  host2DArray, hostPitch,
                                  sizeof(int) * 20, 10,
                                  ACL_MEMCPY_HOST_TO_DEVICE);
    
    aclrtFree(dev2DArray);
    aclrtFreeHost(host2DArray);
    
    return 0;
}
```

### 参见

[aclrtMemcpy2d](11-03_内存拷贝与设置.md#aclrtMemcpy2d)

---

<br>
<br>
<br>

<a id="aclrtMemcpy2dAsync"></a>

## aclrtMemcpy2dAsync (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpy2dAsync(T *dst, size_t dpitch, const U *src, size_t spitch,
                                          size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

异步 2D 内存拷贝，支持不同类型的源和目标指针。这是 [aclrtMemcpy2dAsync](11-03_内存拷贝与设置.md#aclrtMemcpy2dAsync) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dst | 输入 | 目标内存起始地址，类型为 `T*`。 |
| dpitch | 输入 | 目标内存每行的字节数。 |
| src | 输入 | 源内存起始地址，类型为 `const U*`。 |
| spitch | 输入 | 源内存每行的字节数。 |
| width | 输入 | 拷贝宽度（字节）。 |
| height | 输入 | 拷贝高度（行数）。 |
| kind | 输入 | 拷贝方向。参见 [aclrtMemcpyKind](25_数据类型及其操作接口.md#aclrtMemcpyKind)。 |
| stream | 输入 | 异步 Stream。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 异步接口，需调用同步接口等待完成

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    int *host2DArray = nullptr;
    float *dev2DArray = nullptr;
    
    aclrtMallocHost(&host2DArray, sizeof(int) * 20 * 10);
    aclrtMalloc(&dev2DArray, sizeof(float) * 20 * 10);
    
    // 异步 2D 拷贝
    aclError ret = aclrtMemcpy2dAsync(dev2DArray, sizeof(float) * 20,
                                       host2DArray, sizeof(int) * 20,
                                       sizeof(int) * 20, 10,
                                       ACL_MEMCPY_HOST_TO_DEVICE, stream);
    
    aclrtSynchronizeStream(stream, -1);
    
    aclrtFree(dev2DArray);
    aclrtFreeHost(host2DArray);
    aclrtDestroyStream(stream);
    
    return 0;
}
```

### 参见

[aclrtMemcpy2dAsync](11-03_内存拷贝与设置.md#aclrtMemcpy2dAsync)

---

<br>
<br>
<br>

<a id="aclrtMemcpyBatch"></a>

## aclrtMemcpyBatch (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                        size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex = nullptr)

template <typename T, typename U>
static inline aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                        size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                                        size_t *attrsIndexes, size_t numAttrs, size_t *failIndex = nullptr)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

批量同步内存拷贝，一次执行多组内存拷贝操作。这是 [aclrtMemcpyBatchV2](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目标内存指针数组，类型为 `T**`。 |
| destMaxs | 输入 | 每个目标内存最大长度数组。 |
| srcs | 输入 | 源内存指针数组，类型为 `U**`。 |
| sizes | 输入 | 每组拷贝的字节数数组。 |
| numBatches | 输入 | 批量拷贝组数。 |
| attr | 输入 | 单一拷贝属性（用于所有组）。参见 [aclrtMemcpyBatchAttr](25_数据类型及其操作接口.md#aclrtMemcpyBatchAttr)。 |
| attrs | 输入 | 多个拷贝属性数组。 |
| attrsIndexes | 输入 | 属性索引数组。 |
| numAttrs | 输入 | 属性数量。 |
| failIndex | 输入 | 失败组索引（可选）。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 适用于需要同时拷贝多组数据的场景

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 示例 1: 批量拷贝 3 组数据（单一属性）
    int *dstInt[3];
    float *srcFloat[3];
    size_t sizes[3] = {100, 200, 300};
    size_t destMaxs[3] = {100, 200, 300};
    
    for (int i = 0; i < 3; i++) {
        aclrtMalloc(&dstInt[i], sizes[i]);
        aclrtMallocHost(&srcFloat[i], sizes[i]);
    }
    
    aclrtMemcpyBatchAttr attr = ACL_MEMCPY_BATCH_ATTR_DEFAULT;
    aclError ret = aclrtMemcpyBatch(dstInt, destMaxs, srcFloat, sizes, 3, attr);
    
    // 示例 2: 批量拷贝（多属性）
    aclrtMemcpyBatchAttr attrs[3];
    size_t attrIndexes[3] = {0, 1, 2};
    for (int i = 0; i < 3; i++) {
        attrs[i] = ACL_MEMCPY_BATCH_ATTR_DEFAULT;
    }
    
    ret = aclrtMemcpyBatch(dstInt, destMaxs, srcFloat, sizes, 3, attrs, attrIndexes, 3);
    
    for (int i = 0; i < 3; i++) {
        aclrtFree(dstInt[i]);
        aclrtFreeHost(srcFloat[i]);
    }
    
    return 0;
}
```

### 参见

[aclrtMemcpyBatchV2](11-03_内存拷贝与设置.md#aclrtMemcpyBatchV2)

---

<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync"></a>

## aclrtMemcpyBatchAsync (模板)

```cpp
template <typename T, typename U>
static inline aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                             size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)

template <typename T, typename U>
static inline aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                             size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                                             size_t *attrsIndexes, size_t numAttrs, aclrtStream stream)

template <typename T, typename U>
static inline aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                             size_t numBatches, aclrtMemcpyBatchAttr attr,
                                             size_t *failIndex, aclrtStream stream)

template <typename T, typename U>
static inline aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                                             size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                                             size_t *attrsIndexes, size_t numAttrs, size_t *failIndex, aclrtStream stream)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

批量异步内存拷贝，一次执行多组内存拷贝操作。这是 [aclrtMemcpyBatchAsyncV2](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| dsts | 输入 | 目标内存指针数组，类型为 `T**`。 |
| destMaxs | 输入 | 每个目标内存最大长度数组。 |
| srcs | 输入 | 源内存指针数组，类型为 `U**`。 |
| sizes | 输入 | 每组拷贝的字节数数组。 |
| numBatches | 输入 | 批量拷贝组数。 |
| attr | 输入 | 单一拷贝属性。 |
| attrs | 输入 | 多个拷贝属性数组。 |
| attrsIndexes | 输入 | 属性索引数组。 |
| numAttrs | 输入 | 属性数量。 |
| failIndex | 输入 | 失败组索引（可选）。 |
| stream | 输入 | 异步 Stream。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 异步接口，需调用同步接口等待完成

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    int *dstInt[3];
    float *srcFloat[3];
    size_t sizes[3] = {100, 200, 300};
    size_t destMaxs[3] = {100, 200, 300};
    
    for (int i = 0; i < 3; i++) {
        aclrtMalloc(&dstInt[i], sizes[i]);
        aclrtMallocHost(&srcFloat[i], sizes[i]);
    }
    
    // 异步批量拷贝
    aclrtMemcpyBatchAttr attr = ACL_MEMCPY_BATCH_ATTR_DEFAULT;
    aclError ret = aclrtMemcpyBatchAsync(dstInt, destMaxs, srcFloat, sizes, 3, attr, stream);
    
    aclrtSynchronizeStream(stream, -1);
    
    for (int i = 0; i < 3; i++) {
        aclrtFree(dstInt[i]);
        aclrtFreeHost(srcFloat[i]);
    }
    aclrtDestroyStream(stream);
    
    return 0;
}
```

### 参见

[aclrtMemcpyBatchAsyncV2](11-03_内存拷贝与设置.md#aclrtMemcpyBatchAsyncV2)

---

<br>
<br>
<br>

<a id="aclrtPointerGetAttributes"></a>

## aclrtPointerGetAttributes (模板)

```cpp
template <typename T>
static inline aclError aclrtPointerGetAttributes(const T *ptr, aclrtPtrAttributes *attributes)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

查询指针属性，判断指针指向的内存类型。这是 [aclrtPointerGetAttributes](11-03_内存拷贝与设置.md#aclrtPointerGetAttributes) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 待查询的指针，类型为 `const T*`。 |
| attributes | 输出 | 指针属性结构体。参见 [aclrtPtrAttributes](25_数据类型及其操作接口.md#aclrtPtrAttributes)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    int *devPtr = nullptr;
    aclrtMalloc(&devPtr, 1024);
    
    aclrtPtrAttributes attrs;
    aclError ret = aclrtPointerGetAttributes(devPtr, &attrs);
    if (ret == ACL_SUCCESS) {
        printf("Memory type: %d\n", attrs.type);
        printf("Device ID: %d\n", attrs.deviceId);
    }
    
    aclrtFree(devPtr);
    return 0;
}
```

### 参见

[aclrtPointerGetAttributes](11-03_内存拷贝与设置.md#aclrtPointerGetAttributes)

---

<br>
<br>
<br>

<a id="aclrtHostRegister"></a>

## aclrtHostRegister (模板)

```cpp
template <typename T>
static inline aclError aclrtHostRegister(T *ptr, uint64_t size, aclrtHostRegisterType type, T **devPtr)

template <typename T>
static inline aclError aclrtHostRegister(T *ptr, uint64_t size, uint32_t flag)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

注册主机内存，使其可被 Device 访问。这是 [aclrtHostRegister](11-02_主机内存管理.md#aclrtHostRegister) 和 [aclrtHostRegisterV2](11-02_主机内存管理.md#aclrtHostRegisterV2) 的 C++ 模板封装版本。

### 参数说明

**重载 1（获取设备指针）：**

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 主机内存指针，类型为 `T*`。 |
| size | 输入 | 内存大小（字节）。 |
| type | 输入 | 注册类型。参见 [aclrtHostRegisterType](25_数据类型及其操作接口.md#aclrtHostRegisterType)。 |
| devPtr | 输出 | 映射后的设备指针，类型为 `T**`。 |

**重载 2（标志方式）：**

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 主机内存指针，类型为 `T*`。 |
| size | 输入 | 内存大小（字节）。 |
| flag | 输入 | 注册标志。参见 [aclrtHostRegisterV2](11-02_主机内存管理.md#aclrtHostRegisterV2)。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 注册后需调用 `aclrtHostUnregister` 注销

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    // 示例 1: 注册主机内存并获取设备指针
    int *hostIntArray = new int[100];
    int *devIntPtr = nullptr;
    
    aclError ret = aclrtHostRegister(hostIntArray, sizeof(int) * 100, ACL_HOST_REGISTER_MAPPED, &devIntPtr);
    if (ret == ACL_SUCCESS) {
        printf("Device pointer: %p\n", devIntPtr);
        // Device 可以直接访问 hostIntArray
    }
    
    aclrtHostUnregister(hostIntArray);
    delete[] hostIntArray;
    
    // 示例 2: 使用标志方式注册
    float *hostFloatArray = new float[200];
    ret = aclrtHostRegister(hostFloatArray, sizeof(float) * 200, ACL_HOST_REG_MAPPED);
    
    aclrtHostUnregister(hostFloatArray);
    delete[] hostFloatArray;
    
    return 0;
}
```

### 参见

[aclrtHostRegister](11-02_主机内存管理.md#aclrtHostRegister)、[aclrtHostRegisterV2](11-02_主机内存管理.md#aclrtHostRegisterV2)

---

<br>
<br>
<br>

<a id="aclrtHostGetDevicePointer"></a>

## aclrtHostGetDevicePointer (模板)

```cpp
template <typename T>
static inline aclError aclrtHostGetDevicePointer(T *pHost, T **pDevice, uint32_t flag)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

获取已注册主机内存对应的设备指针。这是 [aclrtHostGetDevicePointer](11-02_主机内存管理.md#aclrtHostGetDevicePointer) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| pHost | 输入 | 主机内存指针，类型为 `T*`。 |
| pDevice | 输出 | 设备指针，类型为 `T**`。 |
| flag | 输入 | 标志位，当前为 0。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 主机内存需先通过 `aclrtHostRegister` 注册

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    int *hostPtr = new int[100];
    int *devPtr = nullptr;
    
    // 注册主机内存
    aclrtHostRegister(hostPtr, sizeof(int) * 100, ACL_HOST_REG_MAPPED);
    
    // 获取设备指针
    aclError ret = aclrtHostGetDevicePointer(hostPtr, &devPtr, 0);
    if (ret == ACL_SUCCESS) {
        printf("Device pointer: %p\n", devPtr);
    }
    
    aclrtHostUnregister(hostPtr);
    delete[] hostPtr;
    
    return 0;
}
```

### 参见

[aclrtHostGetDevicePointer](11-02_主机内存管理.md#aclrtHostGetDevicePointer)

---

<br>
<br>
<br>

<a id="aclrtHostUnregister"></a>

## aclrtHostUnregister (模板)

```cpp
template <typename T>
static inline aclError aclrtHostUnregister(T *ptr)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

注销已注册的主机内存。这是 [aclrtHostUnregister](11-02_主机内存管理.md#aclrtHostUnregister) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 主机内存指针，类型为 `T*`。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 需先通过 `aclrtHostRegister` 注册

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    int *hostPtr = new int[100];
    
    aclrtHostRegister(hostPtr, sizeof(int) * 100, ACL_HOST_REG_MAPPED);
    
    // 使用完成后注销
    aclError ret = aclrtHostUnregister(hostPtr);
    if (ret == ACL_SUCCESS) {
        printf("Host memory unregistered\n");
    }
    
    delete[] hostPtr;
    return 0;
}
```

### 参见

[aclrtHostUnregister](11-02_主机内存管理.md#aclrtHostUnregister)

---

<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync"></a>

## aclrtMemManagedPrefetchAsync (模板)

```cpp
template <typename T>
static inline aclError aclrtMemManagedPrefetchAsync(const T *ptr, size_t size,
                                                    aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

异步预取统一内存到指定位置。这是 [aclrtMemManagedPrefetchAsync](11-05_统一寻址.md#aclrtMemManagedPrefetchAsync) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptr | 输入 | 统一内存指针，类型为 `const T*`。 |
| size | 输入 | 预取大小（字节）。 |
| location | 输入 | 预取目标位置。参见 [aclrtMemManagedLocation](25_数据类型及其操作接口.md#aclrtMemManagedLocation)。 |
| flags | 输入 | 预取标志，当前为 0。 |
| stream | 输入 | 异步 Stream。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 仅适用于统一内存

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    int *managedPtr = nullptr;
    aclrtMemAllocManaged(&managedPtr, sizeof(int) * 1000);
    
    // 预取到 Device
    aclrtMemManagedLocation location = {ACL_MEM_LOCATIONTYPE_DEVICE, 0};
    aclError ret = aclrtMemManagedPrefetchAsync(managedPtr, sizeof(int) * 1000, location, 0, stream);
    
    aclrtSynchronizeStream(stream, -1);
    
    aclrtFree(managedPtr);
    aclrtDestroyStream(stream);
    
    return 0;
}
```

### 参见

[aclrtMemManagedPrefetchAsync](11-05_统一寻址.md#aclrtMemManagedPrefetchAsync)

---

<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchBatchAsync"></a>

## aclrtMemManagedPrefetchBatchAsync (模板)

```cpp
template <typename T>
static inline aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                                         aclrtMemManagedLocation prefetchLoc,
                                                         uint64_t flags, aclrtStream stream)

template <typename T>
static inline aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                                         aclrtMemManagedLocation *prefetchLocs,
                                                         size_t *prefetchLocIdxs, size_t numPrefetchLocs,
                                                         uint64_t flags, aclrtStream stream)
```

### 产品支持情况

| 产品 | 是否支持 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

### 功能说明

批量异步预取统一内存到指定位置。这是 [aclrtMemManagedPrefetchBatchAsync](11-05_统一寻址.md#aclrtMemManagedPrefetchBatchAsync) 的 C++ 模板封装版本。

### 参数说明

| 参数名 | 输入/输出 | 说明 |
| --- | :---: | --- |
| ptrs | 输入 | 统一内存指针数组，类型为 `const T**`。 |
| sizes | 输入 | 每组预取大小数组。 |
| count | 输入 | 批量预取组数。 |
| prefetchLoc | 输入 | 单一预取目标位置。 |
| prefetchLocs | 输入 | 多个预取目标位置数组。 |
| prefetchLocIdxs | 输入 | 位置索引数组。 |
| numPrefetchLocs | 输入 | 位置数量。 |
| flags | 输入 | 预取标志，当前为 0。 |
| stream | 输入 | 异步 Stream。 |

### 返回值说明

返回 0 表示成功，返回其他值表示失败，请参见 [aclError](25_数据类型及其操作接口.md#aclError)。

### 约束说明

- 仅在 C++ 编译环境下可用
- 仅适用于统一内存

### 示例代码

```cpp
#include "acl/acl_rt.h"

int main() {
    aclrtStream stream;
    aclrtCreateStream(&stream);
    
    int *managedPtr1 = nullptr;
    int *managedPtr2 = nullptr;
    const int *ptrs[2] = {managedPtr1, managedPtr2};
    size_t sizes[2] = {sizeof(int) * 100, sizeof(int) * 200};
    
    aclrtMemAllocManaged(&managedPtr1, sizeof(int) * 100);
    aclrtMemAllocManaged(&managedPtr2, sizeof(int) * 200);
    
    ptrs[0] = managedPtr1;
    ptrs[1] = managedPtr2;
    
    // 批量预取到 Device
    aclrtMemManagedLocation location = {ACL_MEM_LOCATIONTYPE_DEVICE, 0};
    aclError ret = aclrtMemManagedPrefetchBatchAsync(ptrs, sizes, 2, location, 0, stream);
    
    aclrtSynchronizeStream(stream, -1);
    
    aclrtFree(managedPtr1);
    aclrtFree(managedPtr2);
    aclrtDestroyStream(stream);
    
    return 0;
}
```

### 参见

[aclrtMemManagedPrefetchBatchAsync](11-05_统一寻址.md#aclrtMemManagedPrefetchBatchAsync)

---

## 使用示例

### 完整示例：类型安全的内存分配与拷贝

```cpp
#include "acl/acl_rt.h"
#include <iostream>

int main() {
    // 初始化 ACL
    aclError ret = aclInit(nullptr);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclInit failed" << std::endl;
        return -1;
    }
    
    // 设置 Device
    ret = aclrtSetDevice(0);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtSetDevice failed" << std::endl;
        aclFinalize();
        return -1;
    }
    
    // 创建 Stream
    aclrtStream stream;
    ret = aclrtCreateStream(&stream);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtCreateStream failed" << std::endl;
        aclrtResetDevice(0);
        aclFinalize();
        return -1;
    }
    
    // 分配 Host 锁页内存（类型安全）
    int *hostData = nullptr;
    ret = aclrtMallocHost(&hostData, sizeof(int) * 1000);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtMallocHost failed" << std::endl;
        aclrtDestroyStream(stream);
        aclrtResetDevice(0);
        aclFinalize();
        return -1;
    }
    
    // 初始化 Host 数据
    for (int i = 0; i < 1000; i++) {
        hostData[i] = i;
    }
    
    // 分配 Device 内存（类型安全）
    int *devData = nullptr;
    ret = aclrtMalloc(&devData, sizeof(int) * 1000);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtMalloc failed" << std::endl;
        aclrtFreeHost(hostData);
        aclrtDestroyStream(stream);
        aclrtResetDevice(0);
        aclFinalize();
        return -1;
    }
    
    // 异步拷贝 Host -> Device（类型安全）
    ret = aclrtMemcpyAsync(devData, sizeof(int) * 1000,
                           hostData, sizeof(int) * 1000,
                           ACL_MEMCPY_HOST_TO_DEVICE, stream);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtMemcpyAsync failed" << std::endl;
    }
    
    // 等待 Stream 完成（简化参数）
    ret = aclrtSynchronizeStream(stream, -1);
    if (ret != ACL_SUCCESS) {
        std::cerr << "aclrtSynchronizeStream failed" << std::endl;
    } else {
        std::cout << "Data transfer completed successfully" << std::endl;
    }
    
    // 清理资源
    aclrtFree(devData);
    aclrtFreeHost(hostData);
    aclrtDestroyStream(stream);
    aclrtResetDevice(0);
    aclFinalize();
    
    return 0;
}
```

### 最佳实践

#### 何时使用 C++ API

推荐使用 C++ 封装接口的场景：

1. **类型安全需求高**：需要避免 `void*` 类型转换错误
2. **代码可维护性**：希望代码更清晰、易读
3. **频繁内存操作**：大量内存分配和拷贝操作

继续使用 C API 的场景：

1. **C 项目**：纯 C 语言项目
2. **跨语言调用**：需要与其他语言（如 Python）交互
3. **旧代码维护**：维护现有 C 代码库

#### 性能考虑

- C++ 模板接口在编译时展开，无运行时开销
- 类型检查发生在编译期，不影响运行时性能
- 内联函数优化后与 C API 性能一致

#### 错误处理建议

```cpp
// 推荐使用 RAII 模式管理资源
class DeviceBuffer {
public:
    DeviceBuffer(size_t size) {
        aclrtMalloc(&m_ptr, size);
        m_size = size;
    }
    
    ~DeviceBuffer() {
        if (m_ptr) {
            aclrtFree(m_ptr);
        }
    }
    
    // 禁止拷贝
    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;
    
private:
    void *m_ptr = nullptr;
    size_t m_size = 0;
};
```