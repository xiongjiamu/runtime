# `api_c_xpu.cc` 函数调用关系分析

## 1. 分析范围

本文分析 [src/runtime/api/api/api_c_xpu.cc](/root/runtime/src/runtime/api/api/api_c_xpu.cc) 中 4 个对外 C 接口：

1. `rtGetXpuDevCount`
2. `rtSetXpuDevice`
3. `rtResetXpuDevice`
4. `rtXpuSetTaskFailCallback`

重点包括：

- 调用链路
- 主要数据类型
- 参数与返回值如何逐层传递
- 平台实现差异

---

## 2. 总体分层

这 4 个接口都遵循同一套分层：

```text
C 导出函数(api_c_xpu.cc)
  -> Api::Instance()
  -> Runtime::Api_()
  -> ApiErrorDecorator
  -> ApiDecorator
  -> 具体实现类(ApiImplDavid / ApiImpl)
  -> Runtime / 回调管理器等底层对象
```

对应源码位置：

- C 接口定义：`api_c_xpu.cc` [18-55](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L18)
- `Api::Instance()`：`api.cc` [16-25](/root/runtime/src/runtime/api/api/api.cc#L16)
- 错误检查层：`api_error_xpu.cc` [18-79](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L18)
- 透传装饰层：`api_decorator_xpu.cc` [14-36](/root/runtime/src/runtime/api/api_impl/api_decorator_xpu.cc#L14)
- `v200` 实现：`api_impl_v200.cc` [70-164](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L70)
- `v201` 适配实现：`api_impl_v200_adapt.cc` [20-78](/root/runtime/src/runtime/api/api_impl/v201/api_impl_v200_adapt.cc#L20)

---

## 3. 主要数据类型

### 3.1 `rtError_t`

- 含义：Runtime 返回码类型。
- 用途：每一层都使用它表示成功/失败。
- 在 C 导出层中，如果内部返回 `RT_ERROR_NONE`，最终会转换成 `ACL_RT_SUCCESS` 返回给外部；否则通过 `ERROR_RETURN_WITH_EXT_ERRCODE` 转成扩展错误码返回。

相关位置：

- 返回码转换宏：`api_c.h` [18-47](/root/runtime/src/runtime/api/api/api_c.h#L18)

### 3.2 `rtXpuDevType`

- 含义：XPU 设备类型枚举。
- 定义：

```c
typedef enum tagRtXpuDevType {
    RT_DEV_TYPE_DPU = 0,
    RT_DEV_TYPE_REV
} rtXpuDevType;
```

- 当前代码路径里只接受 `RT_DEV_TYPE_DPU`。

相关位置：

- 定义：`pkg_inc/runtime/runtime/dev.h` [51-54](/root/runtime/pkg_inc/runtime/runtime/dev.h#L51)
- 校验：`api_error_xpu.cc` [20-24](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L20), [49-53](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L49), [64-72](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L64)

### 3.3 `uint32_t devId`

- 含义：XPU 逻辑设备号。
- 当前错误检查层强约束 `devId == 0`，因此实际上只允许设备 0。

相关位置：

- `SetXpuDevice` 检查：`api_error_xpu.cc` [25-29](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L25)
- `ResetXpuDevice` 检查：`api_error_xpu.cc` [54-58](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L54)

### 3.4 `uint32_t *devCount`

- 含义：输出参数，用于返回设备数量。
- 数据流：调用者传入地址 -> 逐层透传 -> 底层实现写入 `*devCount = 1`。

相关位置：

- C 接口：`api_c_xpu.cc` [18-25](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L18)
- 底层写值：`api_impl_v200.cc` [94-107](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L94)

### 3.5 `char_t`

- 含义：字符类型别名。
- 定义：`using char_t = char;`
- 用在 `moduleName` / `regName` 这类模块名字符串参数中。

相关位置：

- 定义：`src/runtime/core/inc/fwk_adpt_struct.h`（通过全局搜索定位）

### 3.6 `rtTaskFailCallback`

- 含义：XPU 任务失败回调函数类型。
- 定义：

```c
typedef void (*rtTaskFailCallback)(rtExceptionInfo_t *exceptionInfo);
```

- 参数 `exceptionInfo` 由运行时在异常上报时构造并传给回调。

相关位置：

- 定义：`pkg_inc/runtime/runtime/base.h` [363-365](/root/runtime/pkg_inc/runtime/runtime/base.h#L363)
- 回调执行：`xpu_task_fail_callback_data_manager.cc` [23-40](/root/runtime/src/runtime/core/src/common/xpu_task_fail_callback_data_manager.cc#L23)

### 3.7 `Api`

- 含义：Runtime 抽象接口类，定义统一虚函数入口。
- 这 4 个函数在 `Api` 中都是纯虚函数，由装饰器和具体实现类覆写。

相关位置：

- 声明：`api.hpp` [446-450](/root/runtime/src/runtime/api/api/api.hpp#L446), [549-550](/root/runtime/src/runtime/api/api/api.hpp#L549)

### 3.8 `Runtime`

- 含义：运行时全局单例。
- 作用：
  - 提供 `Api_()` / `ApiImpl_()`
  - 保存 XPU 当前设备、上下文
  - 提供 `PrimaryXpuContextRetain/Release`

相关位置：

- `Api_()` / `ApiImpl_()`：`runtime.hpp` [198-208](/root/runtime/src/runtime/core/inc/runtime.hpp#L198)
- `GetXpuDevice()` / `GetXpuCtxt()`：`runtime.hpp` [227-234](/root/runtime/src/runtime/core/inc/runtime.hpp#L227)
- `PrimaryXpuContextRetain/Release()`：`runtime.hpp` [820-823](/root/runtime/src/runtime/core/inc/runtime.hpp#L820)

### 3.9 `Context`

- 含义：运行时上下文对象。
- 在 `rtSetXpuDevice` 中，底层通过 `PrimaryXpuContextRetain(devId)` 获取 `Context *`，再写入线程局部上下文。

---

## 4. 公共调用入口行为

以任意一个 C 接口为例，公共流程一致：

1. 调用 `Api::Instance()` 获取当前运行时导出的 `Api` 对象。
2. 若返回空指针，`NULL_RETURN_ERROR_WITH_EXT_ERRCODE` 直接返回 `ACL_ERROR_RT_INTERNAL_ERROR`。
3. 调用对应 `Api` 成员函数。
4. 若内部返回非 `RT_ERROR_NONE`，通过 `ERROR_RETURN_WITH_EXT_ERRCODE` 转换为外部错误码返回。
5. 若内部成功，统一返回 `ACL_RT_SUCCESS`。

代码位置：

- C 接口模板：`api_c_xpu.cc` [18-55](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L18)
- `Api::Instance()`：`api.cc` [16-25](/root/runtime/src/runtime/api/api/api.cc#L16)

### 4.1 `Api::Instance()` 的实际返回对象

`Api::Instance()` 并不直接返回具体实现类，而是：

1. 通过 `Runtime::Instance()` 取全局单例。
2. 调用 `ThreadLocalContainer::SetEnvFlags(flags)` 设置线程环境标志。
3. 返回 `rtInstance->Api_()`。

这意味着 C 接口拿到的是“对外 API 对象”，通常是带错误检查/装饰能力的对象，而不一定是裸 `ApiImplDavid`。

---

## 5. 各函数详细分析

## 5.1 `rtGetXpuDevCount`

源码入口：`api_c_xpu.cc` [18-25](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L18)

### 5.1.1 调用链

```text
rtGetXpuDevCount(devType, devCount)
  -> Api::Instance()
  -> Api::GetXpuDevCount(devType, devCount)
  -> ApiErrorDecorator::GetXpuDevCount(devType, devCount)
  -> ApiDecorator::GetXpuDevCount(devType, devCount)
  -> ApiImplDavid::GetXpuDevCount(devType, devCount)   [v200]
     或 ApiImplDavid::GetXpuDevCount(...) -> RT_ERROR_FEATURE_NOT_SUPPORT [v201]
     或 ApiImpl::GetXpuDevCount(...) -> RT_ERROR_FEATURE_NOT_SUPPORT      [v100]
```

相关位置：

- 错误检查：`api_error_xpu.cc` [62-66](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L62)
- 装饰透传：`api_decorator_xpu.cc` [24-27](/root/runtime/src/runtime/api/api_impl/api_decorator_xpu.cc#L24)
- `v200` 实现：`api_impl_v200.cc` [94-107](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L94)
- `v201` 不支持：`api_impl_v200_adapt.cc` [27-31](/root/runtime/src/runtime/api/api_impl/v201/api_impl_v200_adapt.cc#L27)
- `v100` 不支持：`api_impl_v100.cc` [27-32](/root/runtime/src/runtime/api/api_impl/v100/api_impl_v100.cc#L27)

### 5.1.2 数据传递

- 输入：
  - `devType` 按值传递，层层原样透传。
  - `devCount` 作为输出指针，层层原样透传。
- 校验：
  - `ApiErrorDecorator` 检查 `devType == RT_DEV_TYPE_DPU`。
  - 这里没有显式检查 `devCount != nullptr`，因此底层默认调用方传入有效指针。
- 底层写回：
  - `v200` 中 `switch (devType)` 命中 `RT_DEV_TYPE_DPU` 时执行 `*devCount = 1`。

### 5.1.3 语义结论

- 当前实现语义不是“查询真实物理设备个数”，而是固定返回 `1`。
- 这说明当前 XPU 路径面向单 DPU 设备模型。

---

## 5.2 `rtSetXpuDevice`

源码入口：`api_c_xpu.cc` [29-35](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L29)

### 5.2.1 调用链

```text
rtSetXpuDevice(devType, devId)
  -> Api::Instance()
  -> Api::SetXpuDevice(devType, devId)
  -> ApiErrorDecorator::SetXpuDevice(devType, devId)
  -> ApiDecorator::SetXpuDevice(devType, devId)
  -> ApiImplDavid::SetXpuDevice(devType, devId)        [v200]
     或 RT_ERROR_FEATURE_NOT_SUPPORT                   [v201/v100]
```

相关位置：

- 错误检查：`api_error_xpu.cc` [18-45](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L18)
- 装饰透传：`api_decorator_xpu.cc` [14-17](/root/runtime/src/runtime/api/api_impl/api_decorator_xpu.cc#L14)
- `v200` 实现：`api_impl_v200.cc` [70-91](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L70)
- `v201` 不支持：`api_impl_v200_adapt.cc` [20-24](/root/runtime/src/runtime/api/api_impl/v201/api_impl_v200_adapt.cc#L20)
- `v100` 不支持：`api_impl_v100.cc` [20-24](/root/runtime/src/runtime/api/api_impl/v100/api_impl_v100.cc#L20)

### 5.2.2 参数与控制流

#### 第 1 层：C 接口层

- 仅做对象获取和错误码转换。
- `devType`、`devId` 原样传入 `Api`。

#### 第 2 层：`ApiErrorDecorator`

这里做了关键前置校验：

1. `devType` 必须是 `RT_DEV_TYPE_DPU`
2. `devId` 必须是 `0`
3. `Runtime::Instance()->HaveDevice()` 必须为真
4. `drvGetPlatformInfo(&runMode)` 必须成功
5. `runMode` 必须是 `RT_RUN_MODE_ONLINE`

这说明 `rtSetXpuDevice` 不是纯本地状态切换，而是依赖当前 runtime/driver 平台处于“在线设备模式”。

#### 第 3 层：`ApiImplDavid::SetXpuDevice`

底层主要逻辑：

1. 获取 `Runtime *rt = Runtime::Instance()`
2. 加锁 `rt->XpuSetDevMutex()`，保证 XPU 设备设置串行化
3. 如果 `rt->GetXpuDevice() == nullptr`
   - 调用 `rt->PrimaryXpuContextRetain(devId)` 获取或保留主 XPU 上下文
4. 否则
   - 直接取已有上下文 `rt->GetXpuCtxt()`
5. 注册 profiling 回调 `MsprofRegisterCallback(RUNTIME, &XpuProfilingHandle)`
6. 清空当前线程引用 `InnerThreadLocalContainer::SetCurRef(nullptr)`
7. 设置当前线程上下文 `InnerThreadLocalContainer::SetCurCtx(context)`
8. 通知 profiling 当前设备 `MsprofNotifySetDevice(0, devId, true)`

### 5.2.3 数据传递分析

- `devType`
  - 在错误检查层参与合法性校验。
  - 到 `v200` 实现中仅用于日志，未参与实际分支。
- `devId`
  - 在错误检查层被限制为 `0`。
  - 传入 `PrimaryXpuContextRetain(devId)`，决定保留哪个设备的主上下文。
  - 传入 `MsprofNotifySetDevice(0, devId, true)`，同步给 profiling 模块。
- `context`
  - 由 `PrimaryXpuContextRetain` 或 `GetXpuCtxt` 产生。
  - 最终写入线程局部状态 `InnerThreadLocalContainer::SetCurCtx(context)`。

### 5.2.4 本质语义

`rtSetXpuDevice` 的本质不是简单记录一个设备 ID，而是：

- 建立或复用 XPU 主上下文
- 将该上下文绑定到当前线程
- 同时建立 profiling 关联

---

## 5.3 `rtResetXpuDevice`

源码入口：`api_c_xpu.cc` [39-45](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L39)

### 5.3.1 调用链

```text
rtResetXpuDevice(devType, devId)
  -> Api::Instance()
  -> Api::ResetXpuDevice(devType, devId)
  -> ApiErrorDecorator::ResetXpuDevice(devType, devId)
  -> ApiDecorator::ResetXpuDevice(devType, devId)
  -> ApiImplDavid::ResetXpuDevice(devType, devId)      [v200]
     或 RT_ERROR_FEATURE_NOT_SUPPORT                   [v201/v100]
```

相关位置：

- 错误检查：`api_error_xpu.cc` [47-59](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L47)
- 装饰透传：`api_decorator_xpu.cc` [19-22](/root/runtime/src/runtime/api/api_impl/api_decorator_xpu.cc#L19)
- `v200` 实现：`api_impl_v200.cc` [110-119](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L110)
- `v201` 不支持：`api_impl_v200_adapt.cc` [34-38](/root/runtime/src/runtime/api/api_impl/v201/api_impl_v200_adapt.cc#L34)
- `v100` 不支持：`api_impl_v100.cc` [34-38](/root/runtime/src/runtime/api/api_impl/v100/api_impl_v100.cc#L34)

### 5.3.2 数据传递

- `devType`
  - 在错误检查层必须为 `RT_DEV_TYPE_DPU`
  - 到 `v200` 实现里被 `(void)devType` 忽略
- `devId`
  - 在错误检查层必须为 `0`
  - 传入 `Runtime::PrimaryXpuContextRelease(devId)`

### 5.3.3 底层行为

`ApiImplDavid::ResetXpuDevice` 逻辑非常直接：

1. `Runtime *rt = Runtime::Instance()`
2. 调用 `rt->PrimaryXpuContextRelease(devId)`
3. 若失败，返回对应错误码
4. 成功则返回 `RT_ERROR_NONE`

### 5.3.4 本质语义

这个接口的核心是“释放该 XPU 设备对应的主上下文引用”。  
与 `rtSetXpuDevice` 相比，它不做线程上下文重新绑定，也没有额外的 profiling 处理。

---

## 5.4 `rtXpuSetTaskFailCallback`

源码入口：`api_c_xpu.cc` [49-55](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L49)

### 5.4.1 调用链

```text
rtXpuSetTaskFailCallback(devType, moduleName, callback)
  -> Api::Instance()
  -> RtPtrToPtr<void *>(callback)
  -> Api::XpuSetTaskFailCallback(devType, moduleName, void* callback)
  -> ApiErrorDecorator::XpuSetTaskFailCallback(devType, moduleName, callback)
  -> ApiDecorator::XpuSetTaskFailCallback(devType, moduleName, callback)
  -> ApiImplDavid::XpuSetTaskFailCallback(devType, regName, callback)   [v200]
  -> XpuTaskFailCallbackReg(regName, callback)
  -> XpuTaskFailCallBackManager::RegXpuTaskFailCallback(regName, callback)
```

相关位置：

- C 接口：`api_c_xpu.cc` [49-55](/root/runtime/src/runtime/api/api/api_c_xpu.cc#L49)
- 错误检查：`api_error_xpu.cc` [69-74](/root/runtime/src/runtime/api/api_impl/api_error_xpu.cc#L69)
- 装饰透传：`api_decorator_xpu.cc` [29-32](/root/runtime/src/runtime/api/api_impl/api_decorator_xpu.cc#L29)
- `v200` 实现：`api_impl_v200.cc` [160-163](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L160)
- 注册入口：`task_fail_callback_manager.cc` [41-44](/root/runtime/src/runtime/core/src/task/task_fail_callback_manager.cc#L41)
- 回调表管理：`xpu_task_fail_callback_data_manager.cc` [43-54](/root/runtime/src/runtime/core/src/common/xpu_task_fail_callback_data_manager.cc#L43)

### 5.4.2 参数传递

- `devType`
  - 错误检查层要求必须是 `RT_DEV_TYPE_DPU`
  - 到 `ApiImplDavid` 中被忽略
- `moduleName`
  - 在 `ApiErrorDecorator` 中检查非空
  - 作为 `regName` 传入回调管理器
  - 最终作为 `unordered_map<std::string, rtTaskFailCallback>` 的 key
- `callback`
  - C 层类型是 `rtTaskFailCallback`
  - 调用 `RtPtrToPtr<void *>(callback)` 强制转换为 `void *`
  - 在回调管理器内部再通过 `RtPtrToPtr<rtTaskFailCallback>(callback)` 转回函数指针

这里 `RtPtrToPtr` 的定义本质是 `reinterpret_cast`：

```cpp
template<typename TO, typename TI>
inline TO RtPtrToPtr(const TI ptr)
{
    return reinterpret_cast<TO>(ptr);
}
```

位置：`base.hpp` [548-552](/root/runtime/src/runtime/core/inc/base.hpp#L548)

### 5.4.3 注册与注销语义

`XpuTaskFailCallBackManager::RegXpuTaskFailCallback` 的行为：

- 若 `callback == nullptr`
  - 从 `callbackMap_` 中删除 `moduleName`
  - 语义是“注销该模块回调”
- 若 `callback != nullptr`
  - 将 `moduleName -> callback` 写入 `callbackMap_`
  - 如果 key 已存在则覆盖旧值

### 5.4.4 回调触发时的数据流

XPU 异常触发后，会调用：

```text
XpuTaskFailCallBackManager::XpuNotify(rtExceptionInfo_t *exceptionInfo)
  -> 拷贝 callbackMap_ 到 notifyMap
  -> 遍历 notifyMap
  -> callback(exceptionInfo)
```

位置：`xpu_task_fail_callback_data_manager.cc` [23-40](/root/runtime/src/runtime/core/src/common/xpu_task_fail_callback_data_manager.cc#L23)

因此回调路径中的关键数据流为：

1. 用户注册 `moduleName + callback`
2. Runtime 内部存入 `callbackMap_`
3. 异常发生时构造 `rtExceptionInfo_t`
4. 回调管理器将同一个 `rtExceptionInfo_t *` 传给所有已注册模块

### 5.4.5 设计特点

- `moduleName` 不是参与执行逻辑判断的“模块类型”，而是回调注册表的名字空间 key。
- 同一时刻可以注册多个模块回调。
- 通知时会先拷贝 `callbackMap_`，避免长时间持锁执行用户回调。

---

## 6. 平台差异

## 6.1 `v200`

`v200` 中这 4 个接口具备实际实现：

- `SetXpuDevice`：建立/复用主上下文并绑定当前线程
- `GetXpuDevCount`：固定返回 1
- `ResetXpuDevice`：释放主上下文
- `XpuSetTaskFailCallback`：注册/注销 XPU 任务失败回调

位置：`api_impl_v200.cc` [70-164](/root/runtime/src/runtime/api/api_impl/v200/api_impl_v200.cc#L70)

## 6.2 `v201`

`v201` 的适配文件中，这几个函数全部直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。

位置：`api_impl_v200_adapt.cc` [20-78](/root/runtime/src/runtime/api/api_impl/v201/api_impl_v200_adapt.cc#L20)

## 6.3 `v100`

`v100` 同样全部直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。

位置：`api_impl_v100.cc` [20-48](/root/runtime/src/runtime/api/api_impl/v100/api_impl_v100.cc#L20)

---

## 7. 四个函数的对比汇总

| 函数 | 输入参数 | 主要输出 | 核心底层动作 | `v200` | `v201/v100` |
|---|---|---|---|---|---|
| `rtGetXpuDevCount` | `devType`, `devCount` | `*devCount` | 固定写入 1 | 支持 | 不支持 |
| `rtSetXpuDevice` | `devType`, `devId` | 当前线程上下文状态 | retain 主上下文并绑定线程 | 支持 | 不支持 |
| `rtResetXpuDevice` | `devType`, `devId` | 无显式输出 | release 主上下文 | 支持 | 不支持 |
| `rtXpuSetTaskFailCallback` | `devType`, `moduleName`, `callback` | 回调注册表状态 | 注册/注销异常回调 | 支持 | 不支持 |

---

## 8. 关键结论

1. `api_c_xpu.cc` 本身几乎不承载业务逻辑，它只是 C ABI 导出层，负责：
   - 获取 `Api` 实例
   - 调用虚函数
   - 把内部 `rtError_t` 转成外部错误码

2. 真实业务逻辑主要分布在两层：
   - `ApiErrorDecorator`：参数和环境校验
   - `ApiImplDavid`：XPU 的具体实现

3. 这 4 个接口当前都面向非常受限的 XPU 模型：
   - 只接受 `RT_DEV_TYPE_DPU`
   - 只接受 `devId == 0`
   - `GetXpuDevCount` 固定返回 1

4. `rtSetXpuDevice` 的关键结果不是“设置一个整数设备号”，而是“把 XPU 上下文绑定到当前线程”。

5. `rtXpuSetTaskFailCallback` 的 `callback` 在 C 接口层被转成 `void *`，在回调管理器中再恢复成 `rtTaskFailCallback`，并以 `moduleName` 为 key 存入哈希表。

---

## 9. 可继续深入的方向

如果你还要继续往下追，我建议接着看两条线：

1. `PrimaryXpuContextRetain/PrimaryXpuContextRelease`
   - 这能彻底看清 `rtSetXpuDevice` / `rtResetXpuDevice` 如何管理 XPU 主上下文生命周期。

2. `XpuNotify` 的调用来源
   - 这能补完 “XPU 异常是在什么时机、由哪个任务/引擎把 `rtExceptionInfo_t` 送到回调管理器”的完整链路。

