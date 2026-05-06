# Context 防 UAF 重构 软件设计说明书

> 对照提交：`a0c63be231b9eee827d8ba12507b9b61e4ff9c75 — context refactor to defeat UAF`
> 父提交基线：`8ef28993 — Prevent UAF`（资源对象 magic+rtInnerObject 入口拦截）
> 适用范围：CANN Runtime 内部 `Context` 生命周期重构以及由此带来的子对象/派生路径兼容性适配

---

## 1. 需求背景&软件功能介绍

### 1.1 需求背景

- 业务驱动力
  - CANN Runtime 中 `Context` 是 `Device → Context → {Stream, Event, Model, Label, Notify, CountNotify}` 树的生命周期根。当 `Context` 被销毁/重置后，仍持有 `Context *` 的子对象与线程 TLS 极易触发 Use-After-Free（UAF）。
  - 历史现网与 UT 中已多次暴露该类问题：典型形态为 `aclrtResetDevice` / `aclrtDestroyContext` 之后，旧线程上的 `aclrtSynchronizeStream` 等 API 沿 `stm->Context_()->Device_()` 直链访问，最终 `signal 11`（参考 `.local/docs/context_destroy_delayed_release_notes.md`）。
  - 父提交 `8ef28993` 已为资源对象提供入口侧 `rtInnerObject + magic` 拦截，但 magic 内嵌于真实对象，对象 delete 后再读 magic 仍是已释放内存，并不构成 lifetime-safe handle，必须由 Context 层提供严格延迟释放与状态校验作为补强。
- 现有能力局限
  - 旧 `ApiImpl::DeviceReset` 实现仅按 `devId` 调 `PrimaryContextRelease`，不区分当前线程绑定的是 primary 还是显式 context，也不针对当前上下文 reset。
  - 旧 primary context 在 reset 后通常被删除，下次 `SetDevice` 重新 `new Context(...)`，与 CUDA `cuDevicePrimaryCtxReset` 风格不一致；上层代码若缓存 `Context *` 指针即可触发 ABA。
  - 旧 `Runtime::CurrentContext()` 直接返回线程缓存的裸指针/`curRef->GetVal()`，不校验对象是否仍在 `ContextManage` 中、是否仍 active。
  - 引用计数语义混杂：`PrimaryContextRetain/Release` 是 API 配对，没有"线程绑定"维度；多次 `SetDevice` 可让一次 `rtDeviceReset` 实质只 `TryDecRef` 一次而未真正 reset。
  - 已存在的对照基线：
    - `rtError_t ApiImpl::DeviceReset(int32_t devId, bool isForceReset)`
    - `rtError_t ApiImpl::ResetDeviceForce(int32_t devId)`
    - `rtError_t ApiImpl::ContextDestroy(rtContext_t ctx)`
    - `Context * Runtime::CurrentContext()`
    - `RefObject<Context *>` 仅有 `ResetVal()`，无法表达"对象保留、引用归零"
- 为什么需要本次重构
  - 需要把 `Context` 的生命周期由"对象 + 资源同步消亡"切分成"用户可访问 / 对象仍存在但不可用 / 真正释放"三层，使得任何持有 `Context *` 的派生路径在 reset/destroy 后都能被入口校验稳定拦截，而非 UAF 崩溃。
  - 对齐 CUDA 风格的 primary context 语义：primary 对象常驻，reset 后 `NOT_INITIALIZED`，下次 `SetDevice` 在同一对象上 reinit。

### 1.2 软件功能介绍

- 一句话概括
  - 把 `Context` 重构为"常驻/延迟释放对象 + 状态机 + 双引用计数 + 世代号(epoch) + RAII 入口校验"，并对全仓所有受影响的子对象/派生路径做最小必要的兼容性适配，使 `Context` reset/destroy 之后的任何残留访问要么被入口拦截、要么转入安全失败分支。
- 新增/修改的核心抽象
  - `enum class ContextState { NOT_INITIALIZED, INITIALIZING, ACTIVE, FINALIZING, FINALIZED, DEINITIALIZING }`
  - `enum class ContextAccessMode { USER, INTERNAL }`
  - `Context` 新增成员：`std::atomic<ContextState> lifecycleState_`、`std::atomic<uint64_t> magic_`、`std::atomic<uint64_t> epoch_`、`std::atomic<uint64_t> threadRefCount_`、`std::atomic<bool> resourcesReleased_`。
  - `Context` 新增方法：`AttachDevice()`、`ReleaseResourcesAfterTearDown()`、`TryDeleteIfNeeded()`、`WaitUntilInUseCount(uint64_t)`、`HasValidMagic()`、`GetState()`、`IsStateAccessible(mode)`、`TrySwitchState(...)`、`TearDownIsCanExecute()`、`SetTearDownExecuteResult(...)`、`Epoch()`、`AllocEpoch()`、`ContextThreadBind/Unbind()`、`GetCount()`、`GetInUseCount()`、`SetContextDeleteStatus()`、`SetContextForceReset(...)`。
  - `ContextProtect` 引入显式 `RefMode { NEW_IN_USE_REF, EXISTING_IN_USE_REF }`。
  - 新增 `ContextAcquire`（`context_guard.hpp`）：将 `CheckContextIsValid(..., true, mode) + ContextProtect(EXISTING_IN_USE_REF)` 收敛为 RAII 一体，并支持 epoch 校验重载。
  - 新增收敛宏：`ACQUIRE_CTX_OR_RETURN`、`ACQUIRE_EPOCH_CTX_OR_RETURN`、`ACQUIRE_STREAM_CTX_OR_RETURN`、`ACQUIRE_MODEL_CTX_OR_RETURN`。
  - `ContextManage` 新增 `IsContextTracked`、`AcquireInactiveContextForDestroy`、`RemoveContextFromSet`、`HasAttachedDevice`、`IsContextOnDevice`、`IsActiveContextOnDevice`；`EraseContextFromSet` 改为"打删除标记"。
  - `RefObject<T>` 新增 `SetValAndResetRef(T)`，支持"保值清引用"。
  - `Runtime` 内部线程绑定 helper：`InnerThreadLocalContainer::SetCurCtx/SetCurRef` 统一走 `UpdateThreadBinding`，自动维护 `ContextThreadBind/Unbind`。
  - 资源对象侧最小适配：`Event`/`IpcEvent` 新增 `ctxEpoch_` 与 virtual `CtxEpoch_()`；`Model` 新增成员级 `AcquireContext()`；`api_impl_soma.cc` 中 `MemPoolFreeAsyncCallbackData` 不再保存 raw `Stream *`，改保存 `streamId/deviceId`。
- 各层处理职责
  - ACL 层：原有 `aclrtCreateContext / aclrtDestroyContext / aclrtSetCurrentContext / aclrtResetDevice / aclrtResetDeviceForce / aclrtSetDevice` 等接口形态保持不变，错误码语义按"非 active context 拒绝 USER 访问"收敛。
  - Runtime 校验层：对外 API 在入口先经 `Runtime::CurrentContext()`/`ContextManage::CheckContextIsValid()` 校验；持有 `Context *` 的子对象再使用 `ContextAcquire`（或 epoch 重载）校验世代和 in-use 引用。
  - Runtime 实现层：`Context` 状态机 + 引用计数 + 资源退场/释放分离 + primary 常驻 + epoch；`ContextManage` 集合改为"打标 + 最终移除"两步。
  - Driver/HAL：本次不修改 driver/HAL；复用既有 `DeviceRelease`、`StopAicpuExecutor`、`tsdClose_/tsdCloseEx_`、ringbuffer 等能力。
- 对原有能力的影响
  - 接口形态：ACL 层接口签名、入参语义、`rtDeviceReset / rtDeviceResetForce` 调用形式不变。
  - 行为变化：
    - `DeviceReset` 改为针对当前线程绑定的当前上下文；当前 context 为空返回 `RT_ERROR_CONTEXT_NULL`，不再隐式恢复 primary。
    - primary context reset 后对象保留并回到 `NOT_INITIALIZED`，下次 `SetDevice` 复用同对象。
    - 普通 context destroy/reset 后立即变为 `NOT_INITIALIZED`，结构体延迟释放，直到 `GetCount()==0`。
    - 旧 `Stream`/`Event`/`Model` 句柄在 context 失效后被入口拦截，不再 UAF。

## 2. 产品兼容性分析

### 2.1 软件兼容性

- 增量能力扩展：本次为 Runtime 内部生命周期/校验机制增强，**不是新接口**。所有公开 ACL/Runtime API 签名不变。
- 向后兼容性：
  - 正常成功路径（`Context` 处于 `ACTIVE`）下旧业务调用语义不变。
  - 旧应用若**以前依赖于"reset 后多次 SetDevice 仅消耗引用计数、并未真正 reset"的隐式行为**，会被收紧；这类用法属于实现漏洞而非合同。
  - 旧应用若**以前在 reset/destroy 后仍调用资源对象 API**，将获得稳定的 `RT_ERROR_CONTEXT_NULL / RT_ERROR_CONTEXT_DEL` 失败而非 UAF 崩溃，属于安全收益。
  - 错误码：仍使用既有 `RT_ERROR_CONTEXT_NULL`、`RT_ERROR_CONTEXT_DEL`、`RT_ERROR_WAIT_TIMEOUT`、`RT_ERROR_INVALID_VALUE`，不引入新错误码。

### 2.2 产品能力兼容性

- 适用产品形态：`runtime_platform_others`、`runtime_platform_tiny`、`runtime_platform_910B`、`runtime_platform_kirin`，含 Atlas A2/A3 训练/推理系列。
- 平台/特性差异：
  - `aclrtCntNotifyCreate` 在当前平台返回 `207000 ACL_ERROR_RT_FEATURE_NOT_SUPPORT`，对应 `aclrtCntNotifyContextAbnormalE2E` 当前 SKIP；不影响主线 context 防 UAF 验收。
  - XPU 形态：`XpuContext::Setup()` 已接入状态机 `INITIALIZING -> ACTIVE`；primary XPU context 走 `Runtime::PrimaryXpuContextRetain/Release`，复用 `ReleaseResourcesAfterTearDown()` 中的 XPU 分支释放 `xpuDevice_`/recycle thread。
  - Multi-device：`aclrtContextSetCurrentDestroy` 多 device 分支当前 SKIP，不计入主线失败。
- 对底层驱动/硬件资源的依赖前提：
  - 复用既有 `DeviceRelease` → `StopAicpuExecutor` → `tsdClose_/tsdCloseEx_` 链路；`isForceReset && DEV_RUNNING_DOWN` 时走 `tsdCloseEx_(... QUICK_CLOSE)`。
  - 复用 `DeviceErrorProc::SendTaskToStopUseRingBuffer`（在 `FINALIZING` 窗口内通过 `Device::PrepareStop()` 提交，已幂等化）。

## 3. 上下文分析

### 3.1 调用上下文

主链路一：`aclrtSetDevice` / `aclrtCreateContext` 成功路径

```mermaid
sequenceDiagram
    participant App
    participant ACL as aclrt_impl
    participant API as ApiImpl
    participant RT as Runtime
    participant CTX as Context
    participant TLS as InnerThreadLocalContainer

    App->>ACL: aclrtSetDevice(devId)
    ACL->>API: SetDevice(devId)
    API->>RT: PrimaryContextRetain(devId)
    RT->>RT: PreparePrimaryContext(refObj)
    alt 复用旧 primary
        RT->>CTX: AttachDevice(dev) // bump epoch_
        RT->>CTX: Setup() // INITIALIZING -> ACTIVE
    else 首次创建
        RT->>CTX: new Context(...)
        RT->>CTX: AttachDevice(dev) + Setup()
    end
    RT->>TLS: SetCurRef(refObj) // ContextThreadBind
    TLS-->>API: ok
    API-->>ACL: RT_ERROR_NONE
```

主链路二：`aclrtSynchronizeStream` 在 context 失效时的失败路径

```mermaid
sequenceDiagram
    participant App
    participant ACL as aclrt_impl
    participant API as ApiImpl
    participant CTXMG as ContextManage
    participant CTX as Context
    participant DRV as Driver

    App->>ACL: aclrtSynchronizeStream(staleStm)
    ACL->>API: StreamSynchronize(staleStm)
    API->>API: RT_VALIDATE_AND_UNWRAP_OBJECT(staleStm, Stream) // magic 拦截
    API->>API: ACQUIRE_STREAM_CTX_OR_RETURN(USER)
    API->>CTXMG: CheckContextIsValid(stm->Context_(), true, USER)
    alt context 仍 ACTIVE
        CTXMG-->>API: true (+ in-use ref)
        API->>DRV: 提交同步
        DRV-->>API: ok
        API-->>App: RT_ERROR_NONE
    else context 已 NOT_INITIALIZED/FINALIZING
        CTXMG-->>API: false, err=RT_ERROR_CONTEXT_NULL/DEL
        API-->>App: 错误返回，不再深挖 stm->Context_()->Device_()
    end
```

主链路三：`aclrtResetDevice` / `aclrtResetDeviceForce`

```mermaid
sequenceDiagram
    participant App
    participant API as ApiImpl
    participant RT as Runtime
    participant CTX as Context
    participant TLS as InnerThreadLocalContainer

    App->>API: DeviceReset(devId, isForceReset)
    API->>RT: CurrentContext()
    alt curCtx 是当前设备的显式 context
        API->>API: ResetExplicitContext(curCtx, isForceReset)
        API->>CTX: TearDownIsCanExecute() // ACTIVE -> FINALIZING
        API->>CTX: WaitUntilInUseCount(1U) // 30s 超时
        API->>CTX: TearDown() / SetTearDownExecuteResult(SUCCESS)
        API->>CTX: ReleaseResourcesAfterTearDown()
        Note over CTX: state -> NOT_INITIALIZED, threadUnbind
    else 走 primary 路径
        API->>RT: PrimaryContextRelease(devId, isForceReset)
        RT->>RT: TryDecRef (force: 循环到 reset==true)
        RT->>CTX: TearDown() / ReleaseResourcesAfterTearDown()
        RT->>TLS: SetCurRef(nullptr)
        RT->>RT: refObj.SetValAndResetRef(ctx) // 对象保留
    end
```

关联接口的链路：
- `aclrtCreateContext / aclrtSetCurrentContext / aclrtDestroyContext`：destroy 走 `ContextDestroy → TearDown → ReleaseResourcesAfterTearDown → SetContextDeleteStatus → TryDeleteIfNeeded`；如已 `NOT_INITIALIZED/FINALIZED` 则走 `AcquireInactiveContextForDestroy → DestroyInactiveContext`。
- `aclrtRecordEvent / aclrtStreamWaitEvent / aclrtSynchronizeEvent`：通过 `CheckOptionalEventContextStatus(evt->Context_(), evt->CtxEpoch_())` 校验 context epoch。
- `aclmdlRIExecuteAsync` 等 model API：通过 `Model::AcquireContext()` 走 `ContextAcquire`。
- `aclrtCallbackXX / aclmdlRICaptureBegin/End`：通过 `Stream` 的入口 `ContextAcquire` 校验。

### 3.2 涉及修改列表

| 层次 | 文件 | 作用 |
| --- | --- | --- |
| Runtime 核心头 | `src/runtime/core/inc/context/context.hpp` | 状态机/magic/epoch/双引用计数/AttachDevice/ReleaseResourcesAfterTearDown/TryDeleteIfNeeded |
| Runtime 核心实现 | `src/runtime/core/src/context/context.cc` | `AllocEpoch`、`TearDown` 容器清空、状态切换、幂等保护 |
| Runtime 核心头 | `src/runtime/core/inc/context/context_protect.hpp` | `RefMode { NEW/EXISTING_IN_USE_REF }` |
| Runtime 核心实现 | `src/runtime/core/src/context/context_protect.cc` | RAII 引用语义重写 |
| Runtime 新增头 | `src/runtime/core/inc/context/context_guard.hpp` | `ContextAcquire` + `ACQUIRE_*_CTX_OR_RETURN` 宏 |
| Runtime 管理层 | `src/runtime/core/inc/context/context_manage.hpp` | 新增 `IsContextTracked / AcquireInactiveContextForDestroy / RemoveContextFromSet` |
| Runtime 管理层 | `src/runtime/core/src/context/context_manage.cc` | "打标 + 最终移除"两步、遍历过滤、并发安全 |
| Runtime 引用对象 | `src/runtime/core/inc/reference.hpp` | `SetValAndResetRef` |
| Runtime 入口 | `src/runtime/core/src/api_impl/api_impl.cc` | `DeviceReset` 接入当前上下文；`ContextDestroy` 延迟释放；`CurrentContext` 校验；`CheckOptionalEventContextStatus` epoch；`ResetExplicitContext`/`DestroyInactiveContext`/`CanDestroyInactiveContext` |
| Runtime 入口 | `src/runtime/core/src/api_impl/api_impl_soma.cc/.hpp` | 异步回调改保存 `streamId/deviceId` 而非裸 `Stream *` |
| Runtime 主对象 | `src/runtime/core/inc/runtime.hpp`/`runtime.cc` | `PrimaryContextRetain/Release` 拆 helper、`PreparePrimaryContext`、`InitializePrimaryContext`、`RollbackPrimaryContextInit`、`RestorePrimaryContextRef`、`TearDownPrimaryContextForReset` |
| TLS | `src/runtime/core/inc/common/inner_thread_local.hpp`/`.cpp` | `UpdateThreadBinding` 统一线程绑定增减 |
| 设备/Engine 适配 | `src/runtime/core/src/device/raw_device.cc/.hpp`、`device.hpp`、`device_error_proc.cc` | `PrepareStop` + `SendTaskToStopUseRingBuffer` 幂等（将 cleanup 提交点前移到 FINALIZING） |
| Engine/Recycle | `src/runtime/core/src/engine/{engine.cc, stars/stars_engine.cc, hwts/direct_hwts_engine.cc}`、`task_recycle_*` | 取 context 派生状态前先 `ContextAcquire(INTERNAL)` |
| Stream | `src/runtime/core/src/stream/stream.cc/.hpp/stream_c.cc/stream_david.cc` | 关键入口走 `ACQUIRE_STREAM_CTX_OR_RETURN`；destroy 路径剥离裸 `Context_()->GetFailureError()` |
| Event/IPC | `src/runtime/core/inc/event/{event.hpp, ipc_event.hpp}`、`src/runtime/core/src/event/{event.cc, event_david.cc, ipc_event.cc, ipc_event_tiny_stub.cc}` | 新增 `ctxEpoch_`、`CtxEpoch_()`；ipc_event 9 处切到 `ACQUIRE_EPOCH_CTX_OR_RETURN` |
| Notify/Launch | `src/runtime/core/src/notify/notify.cc`、`src/runtime/core/src/launch/{label.cc, label_stars.cc, cond_stars.cc, aicpu_stars.cc, cmo_barrier_common.cc, cmo_barrier_stars.cc, memcpy_starsv2.cc}` | 入口统一切 `ContextAcquire` |
| Model | `src/runtime/core/inc/model/model.hpp`、`src/runtime/feature/model/{model.cc, model_c.cc, model_rebuild.cc}`、`src/runtime/feature/aclgraph/{capture_model.cc, model_aclgraph.cc}`、`src/runtime/core/src/task/task_info/model/model_execute_task.cc` | 成员级 `AcquireContext()`；多处直链 `Context_()->...` 收敛 |
| XPU | `src/runtime/feature/xpu/{xpu_context.cc, runtime_xpu_adapt.cc, stream_xpu.cc}` | XPU primary 复用同一 context；`Setup` 设 `ACTIVE`；`runtime_v200` 析构走 `RemoveContextFromSet` |
| DFX/snapshot | `src/runtime/core/src/dfx/fast_recover.cc`、`src/runtime/feature/snapshot/snapshot_process_helper.cc` | 遍历容器跳过 `device_==nullptr` / 非 ACTIVE |
| 设备错误回调 | `src/runtime/core/src/device/{raw_device.cc, device_error_proc.cc, v100/device_error_proc.cc}` | 接入 `PrepareStop`、清理顺序对齐 |
| ACL UT | `tests/ut/runtime/runtime/test/rt_utest_api.{cc,hpp}`、`rt_utest_api_context.cc`、`rt_utest_context.cc`、`rt_utest_model.cc`、`rt_utest_kernellaunch.cc`、`rt_utest_profileapi.cc`、`platform/910B/...`、`platform/910_95/...`、`common/rt_utest_context_reset_helper.hpp`、`common/rt_utest_xpu_helper.hpp` | 适配新语义；新增 reset/recreate helper 与状态机校验 UT |
| 自测 E2E | `.local/aclrtNotifyContextAbnormalE2E.cpp`、`aclrtLabelContextAbnormalE2E.cpp`、`aclrtCntNotifyContextAbnormalE2E.cpp` 等 | 单 device 主线 4 条 + 资源对象异常 6+1 条 |

### 3.3 组件边界

- 不修改 driver/HAL 代码，复用既有 `DeviceRelease`、`StopAicpuExecutor`、`tsdClose_/tsdCloseEx_`、ringbuffer 提交、driver event/notify 提交链路。
- 重点修改面：`Context`/`ContextManage`/`ContextProtect` + 新增 `ContextAcquire` + `Runtime` primary 路径 + `InnerThreadLocalContainer` + 全仓持有 `Context *` 的子对象/派生路径入口校验。
- 仅复用面：`mmpa`、`platform`、`acl`、`queue_schedule` 内部对外接口不动；`acl` 层只跟随 Runtime 错误码自然返回。

## 4. 对其他组件的依赖项&约束

### 4.1 依赖项

- 复用 Runtime 内部能力：
  - `ContextManage::CheckContextIsValid(ctx, inUseFlag, mode, errorCode)` —— 在 rlock 中检查 `IsContextTracked + HasValidMagic + IsStateAccessible(mode)`，可选叠加 `ContextInUse()`。
  - `ContextProtect(EXISTING_IN_USE_REF)` —— RAII，析构 `ContextOutUse + TryDeleteIfNeeded`。
  - `RefObject<Context*>::SetValAndResetRef` —— primary 常驻语义。
  - `InnerThreadLocalContainer::SetCurCtx/SetCurRef` 自动维护线程绑定计数。
- 调用前置条件：调用方仍按 `aclInit + aclrtSetDevice / aclrtCreateContext` 顺序使用；本次没有新增前置 API。

### 4.2 约束

- 入参约束：
  - `rtCtx_t / rtStream_t / rtEvent_t / rtModel_t / rtLabel_t / rtNotify_t / rtCntNotify_t` 需先经 magic 校验通过；通过后再叠加 owner context 校验。
  - `aclrtDestroyContext` 接受仍被全局集合追踪、且处于 `NOT_INITIALIZED / FINALIZED` 的普通 context（走 `AcquireInactiveContextForDestroy`）；其他状态由 `CheckContextIsValid` 拦截。
- 适用场景约束：
  - `WaitUntilInUseCount(expectCount)` 仅等 `count_`（in-use ref），不等 `threadRefCount_`；超时阈值 `CONTEXT_IN_USE_WAIT_TIMEOUT_NS = 30s` —— 任务/回调泄漏 in-use ref 会得到 `RT_ERROR_WAIT_TIMEOUT`，并把 state 回滚到 `ACTIVE` 允许重试。
  - `IsStateAccessible(USER)` 严格只允许 `ACTIVE`；`INTERNAL` 额外允许 `INITIALIZING/FINALIZING`，**任何状态都不允许 `DEINITIALIZING`/`FINALIZED`/`NOT_INITIALIZED`** 接收新 task。
- 平台/驱动能力约束：
  - primary context reset 后 `tsdCloseEx_(... QUICK_CLOSE)` 仅在 `isForceReset && DEV_RUNNING_DOWN` 触发；其他场景走 `tsdClose_`。
  - cleanup task（如 ringbuffer stop）只能在 `FINALIZING` 窗口内通过 `Device::PrepareStop()` 提交，不在 `DEINITIALIZING` 阶段开后门。
- 并发与一致性约束：
  - `ContextManage` 集合操作：rlock 用于 lookup + `ContextInUse`，wlock 用于 `RemoveContextFromSet`。`AcquireInactiveContextForDestroy` 在同一把 rlock 内完成 `ExistsSetValueWithoutLock + IsPrimary + HasValidMagic + state 检查 + ContextInUse`，避免 TOCTOU。
  - `epoch_` 比较无需加锁：拿到 in-use ref 后对象不会 delete，且 `AttachDevice` 不与 active 使用并发。
- 不变量：
  - primary context 对象本体永不释放；非 primary context 在 `GetCount()==0 && isNeedDelete_==true` 时才 delete。
  - 资源对象（Stream/Event/Model/Label/Notify/CountNotify）的 `rtInnerObject + magic` 在对象析构前 `ResetEmbeddedInnerHandle`。

## 5. 基本流程或修改点分析

### 5.1 公共 flag/数据 定义扩展

新增公共类型/常量（无新对外宏）：

```cpp
// src/runtime/core/inc/context/context.hpp
class Context : public NoCopy {
public:
    static constexpr uint64_t CONTEXT_MAGIC          = 0xA55A2023ULL;
    static constexpr uint64_t CONTEXT_MAGIC_INVALID  = 0x0ULL;
    static constexpr uint64_t INVALID_EPOCH          = 0ULL;
    // ...
};

enum class ContextState : uint8_t {
    NOT_INITIALIZED = 0U,
    INITIALIZING    = 1U,
    ACTIVE          = 2U,
    FINALIZING      = 3U,
    FINALIZED       = 4U,
    DEINITIALIZING  = 5U,
};

// src/runtime/core/inc/context/context_manage.hpp
enum class ContextAccessMode : uint8_t {
    USER     = 0,
    INTERNAL = 1,
};

// src/runtime/core/inc/context/context_protect.hpp
class ContextProtect {
public:
    enum class RefMode : uint8_t {
        NEW_IN_USE_REF,         // 构造时新增一份 in-use ref
        EXISTING_IN_USE_REF,    // 复用调用方已有的 in-use ref
    };
};
```

新增收敛宏（位于 `context_guard.hpp`）：

```cpp
#define ACQUIRE_CTX_OR_RETURN(GUARD, CTX, RAW_CTX, MODE, format, ...)                  \
    const ContextAcquire GUARD((RAW_CTX), (MODE));                                     \
    Context * const CTX = (GUARD).get();                                               \
    COND_RETURN_ERROR_MSG_INNER(!(GUARD), (GUARD).error(), format, ##__VA_ARGS__)

#define ACQUIRE_EPOCH_CTX_OR_RETURN(GUARD, CTX, RAW_CTX, EPOCH, MODE, format, ...)     \
    const ContextAcquire GUARD((RAW_CTX), (EPOCH), (MODE));                            \
    Context * const CTX = (GUARD).get();                                               \
    COND_RETURN_ERROR_MSG_INNER(!(GUARD), (GUARD).error(), format, ##__VA_ARGS__)

#define ACQUIRE_STREAM_CTX_OR_RETURN(GUARD, CTX, STM, MODE, format, ...)               \
    ACQUIRE_CTX_OR_RETURN(GUARD, CTX,                                                  \
        ((STM) == nullptr ? nullptr : (STM)->Context_()), MODE, format, ##__VA_ARGS__)

#define ACQUIRE_MODEL_CTX_OR_RETURN(GUARD, CTX, MODEL, MODE, format, ...)              \
    ACQUIRE_CTX_OR_RETURN(GUARD, CTX,                                                  \
        ((MODEL) == nullptr ? nullptr : (MODEL)->Context_()), MODE, format, ##__VA_ARGS__)
```

`Event` / `IpcEvent` 新增 epoch 快照成员：

```cpp
// src/runtime/core/inc/event/event.hpp
class Event {
    // ...
    Context *context_;
    uint64_t ctxEpoch_;        // 构造时 ctx->Epoch() 快照
    virtual uint64_t CtxEpoch_() const { return ctxEpoch_; }
};
```

### 5.2 参数校验修改

- 入口校验顺序（典型 USER API）：
  1. `RT_VALIDATE_AND_UNWRAP_OBJECT(handle, RT_*_MAGIC, ...)` —— 父提交 `8ef28993` 引入。
  2. `ACQUIRE_*_CTX_OR_RETURN(guard, ctx, obj, USER, ...)` —— 本次重构补强：判空 + `CheckContextIsValid(true, USER)` + `EXISTING_IN_USE_REF` RAII。
  3. 对于 Event/IpcEvent：`ACQUIRE_EPOCH_CTX_OR_RETURN(guard, ctx, evt->Context_(), evt->CtxEpoch_(), USER, ...)` —— 额外 epoch 比对。
- `ContextManage::CheckContextIsValid(ctx, inUseFlag, mode, errorCode)`
  - `ctx == nullptr` 或不在 `ContextDataManage` 集合中：`*errorCode = RT_ERROR_CONTEXT_NULL`，返回 false。
  - `!HasValidMagic()`：返回 false。
  - `!IsStateAccessible(mode)`：返回 false。
  - `inUseFlag == true` 时叠加 `ContextInUse()` 取得 in-use ref。
- `IsStateAccessible(mode)` 严格语义：
  - `USER`: 仅 `ACTIVE`。
  - `INTERNAL`: `ACTIVE / INITIALIZING / FINALIZING`，**禁止** `DEINITIALIZING / FINALIZED / NOT_INITIALIZED`。
- 校验失败错误码：
  - 不在集合 / `nullptr` / magic 失效 → `RT_ERROR_CONTEXT_NULL`。
  - epoch 不匹配 / state 非可访问（含 destroyed）→ `RT_ERROR_CONTEXT_DEL`。
  - in-use ref 等待超时 → `RT_ERROR_WAIT_TIMEOUT`。
  - device 为空（如 XPU null stream 在 `CheckStreamSynchronizeParam` 中早期判空）→ `RT_ERROR_INVALID_VALUE`。

### 5.3 Runtime 到 Driver 的翻译

- 本次不新增"位/字段 → driver flag"翻译。仅有一条新增的运行期信号：
  - `Context::isForceReset_` 由 `SetContextForceReset(bool)` 写入；最终通过 `Runtime::DeviceRelease(device_, isForceReset_)` 透传到 `StopAicpuExecutor(devId, tsId, isForceReset && devRunningState == DEV_RUNNING_DOWN)`，进而决定 `tsdCloseEx_(... QUICK_CLOSE)` 还是 `tsdClose_`。
- `aclrtResetDevice` / `aclrtResetDeviceForce` 调用映射不变：
  - `aclrtResetDevice` → `rtDeviceReset` → `DeviceReset(devId, false)`。
  - `aclrtResetDeviceForce` → `rtDeviceResetForce` → `ResetDeviceForce(devId)` → `DeviceReset(devId, true)`。
- 当前线程绑定显式 context 时：`DeviceReset(devId, isForceReset)` → `ResetExplicitContext(curCtx, isForceReset)`。
- 当前线程未绑定显式 context（或绑定的不是当前设备的显式 context）时：`DeviceReset(devId, isForceReset)` → `Runtime::PrimaryContextRelease(devId, isForceReset)`。

### 5.4 Driver 到 HAL 的翻译

不修改 driver/HAL，最终路径如下：
- 普通退场：`Context::TearDown` → `ReleaseResourcesAfterTearDown` → `Runtime::DeviceRelease` → `StopAicpuExecutor(..., false)` → `tsdClose_`。
- 强制退场：在 `DEV_RUNNING_DOWN` 状态下 `StopAicpuExecutor(..., true)` → `tsdCloseEx_(... QUICK_CLOSE)`。
- ringbuffer cleanup：`PrimaryContextRelease`（teardown 成功后）→ `Device::PrepareStop()` → `DeviceErrorProc::SendTaskToStopUseRingBuffer`（幂等）→ `ProcRingBufferTask` → `Device::SubmitTask`（仍走 ctrl stream，但此时 ctx 处于 `FINALIZING`，`AcquireContext(INTERNAL)` 通过）。

### 5.5 成功/失败后的后续处理

- 成功路径
  - `aclrtSetDevice` 复用 primary context：`PrimaryContextRetain` → `PreparePrimaryContext` 取出旧对象 → `AttachDevice` (bump epoch) → `Setup` (`INITIALIZING -> ACTIVE`) → `SetCurRef(refObj)`。
  - `aclrtCreateContext`：`ContextCreate` → `NewContext` → `ContextSetCurrent`（建立线程绑定 +1）。
  - `aclrtSetCurrentContext`：通过 `UpdateThreadBinding`，旧绑定执行 `ContextThreadUnbind + TryDeleteIfNeeded`；新绑定执行 `ContextThreadBind`。
- destroy/reset 后的处理
  - explicit reset：`ResetExplicitContext` → state 回到 `NOT_INITIALIZED`，资源退场，但**不**erase；后续仍可 `aclrtDestroyContext` 走 `DestroyInactiveContext` 完成最终清理。
  - explicit destroy：`ContextDestroy` → `EraseContextFromSet` 打删除标记 → 资源退场 → `SetContextDeleteStatus()` → `TryDeleteIfNeeded()` 视 `GetCount()` 决定是否真正 `RemoveContextFromSet + delete this`。
  - primary reset：对象保留，state 回到 `NOT_INITIALIZED`；`refObj.SetValAndResetRef(ctx)` 让对象常驻，`SetCurRef(nullptr)` 解绑当前线程。
- 错误码透传
  - 子对象层捕获 `ContextAcquire::error()` 后直接返回，不再深挖 `Context_()->Device_()`。
  - 父提交的 magic 校验返回 `RT_ERROR_INVALID_VALUE`；本次叠加的 context 校验返回 `RT_ERROR_CONTEXT_NULL` / `RT_ERROR_CONTEXT_DEL`。
- 与配套接口衔接
  - `aclrtGetDevice / aclrtGetCurrentContext` 在 reset 后会因 `CurrentContext()` 返回 `nullptr` 而失败，调用方需显式 `aclrtSetDevice` 重新激活 primary。
  - `aclrtCallbackXX`：`MemPoolFreeAsyncCallback` 改为基于捕获的 `streamId/deviceId` 走 NPU driver 释放，避免 host callback 中读取已失效的 `Stream::Id_()` / `Stream::Context_()`。

## 6. 函数描述

### 6.1 Context::AttachDevice

| 项 | 说明 |
| --- | --- |
| 函数名 | `AttachDevice` |
| 函数原型 | `void AttachDevice(Device * const device);` |
| 功能描述 | 将一个常驻或新建的 `Context` 重新挂回 `Device`，并刷新 epoch / 重置 `resourcesReleased_` 标志，配合上层 `Setup()` 进入 `ACTIVE`。 |
| 返回值 | 无（语义上恒成功） |

| 参数名 | 输入/输出 | 类型 | 描述 |
| --- | --- | --- | --- |
| `device` | Input | `Device *` | 关联设备指针，由调用方保证非空 |

```cpp
void AttachDevice(Device * const device)
{
    device_ = device;
    resourcesReleased_.store(false, std::memory_order_release);
    epoch_.store(AllocEpoch(), std::memory_order_release);
}
```

功能说明：
1. 让 primary context 在 reset 后能在原对象上"再激活"。
2. 通过 `AllocEpoch()` 拿到全局递增 epoch，防止地址被复用导致的 ABA。
3. 与 `Setup()` 协作：调用顺序为 `AttachDevice → Setup`，由 `Setup` 切换到 `ACTIVE`。

### 6.2 Context::ReleaseResourcesAfterTearDown

| 项 | 说明 |
| --- | --- |
| 函数名 | `ReleaseResourcesAfterTearDown` |
| 函数原型 | `void ReleaseResourcesAfterTearDown();` |
| 功能描述 | 把对象资源（module、stream、callback 线程、device 释放等）从析构函数中抽出来，使 `TearDown` 与 `delete this` 解耦，并通过 `resourcesReleased_` CAS 保证幂等。 |
| 返回值 | 无 |

```cpp
void Context::ReleaseResourcesAfterTearDown();
```

功能说明：
1. 释放 module pool / overflow memory / callback thread。
2. 调用 `Runtime::Instance()->DeviceRelease(device_, isForceReset_)`（XPU 走 `XpuDeviceRelease`）。
3. 清空 `defaultStream_ / onlineStream_ / models_ / streams_` 等容器，并清零运行期状态字段。
4. 最终把状态切回 `NOT_INITIALIZED`，`resourcesReleased_` 置 true，二次调用直接 no-op。

### 6.3 Context::TryDeleteIfNeeded

| 项 | 说明 |
| --- | --- |
| 函数名 | `TryDeleteIfNeeded` |
| 函数原型 | `bool TryDeleteIfNeeded();` |
| 功能描述 | 仅当：非 primary、`isNeedDelete_ == true`、`GetCount() == 0` 三个条件全部成立时才真正 `RemoveContextFromSet + delete this`，从而把"逻辑失效"和"结构释放"解耦。 |
| 返回值 | `true`：本次确实执行了 delete；`false`：保留对象 |

### 6.4 Context::WaitUntilInUseCount

| 项 | 说明 |
| --- | --- |
| 函数名 | `WaitUntilInUseCount` |
| 函数原型 | `rtError_t WaitUntilInUseCount(const uint64_t expectCount) const;` |
| 功能描述 | 在 30 秒 `CONTEXT_IN_USE_WAIT_TIMEOUT_NS` 内忙等 `count_` 降到 `expectCount`；超时返回 `RT_ERROR_WAIT_TIMEOUT`，调用方应把 state 回滚到 `ACTIVE` 允许重试，不卡死在 `FINALIZING`。 |

### 6.5 ContextManage::CheckContextIsValid

| 项 | 说明 |
| --- | --- |
| 函数名 | `CheckContextIsValid` |
| 函数原型 | `static bool CheckContextIsValid(Context * const curCtx, const bool inUseFlag, ContextAccessMode accessMode = USER, rtError_t *errorCode = nullptr);` |
| 功能描述 | rlock 内完成 `IsContextTracked + HasValidMagic + IsStateAccessible(mode)`；`inUseFlag == true` 时叠加 `ContextInUse()` 获取 in-use ref。失败按缺口写入 `*errorCode`。 |

### 6.6 ContextManage::AcquireInactiveContextForDestroy

| 项 | 说明 |
| --- | --- |
| 函数名 | `AcquireInactiveContextForDestroy` |
| 函数原型 | `static bool AcquireInactiveContextForDestroy(Context * const ctx, rtError_t *errorCode = nullptr);` |
| 功能描述 | 把 `ExistsSetValueWithoutLock + IsPrimary + HasValidMagic + state 检查 + ContextInUse` 全部包进同一把 rlock，闭合 `DestroyInactiveContext` 中的 TOCTOU 窗口；与 `TryDeleteIfNeeded` 的 wlock 互斥。 |

### 6.7 ContextAcquire（RAII）

| 项 | 说明 |
| --- | --- |
| 函数名 | `ContextAcquire(Context*, ContextAccessMode)` / `ContextAcquire(Context*, uint64_t epoch, ContextAccessMode)` |
| 功能描述 | 在 RAII 内统一完成 `判空 + CheckContextIsValid(true, mode) + 可选 epoch 校验 + ContextProtect(EXISTING_IN_USE_REF)`；析构时触发 `ContextOutUse + TryDeleteIfNeeded`。`bool()` 表示是否成功；`error()` 返回失败错误码。 |
| 关键约束 | 删除拷贝/移动，靠 C++17 guaranteed copy elision 按值返回；epoch 重载在比对失败时回滚已加的 in-use ref。 |

### 6.8 Runtime::PrimaryContextRetain / PrimaryContextRelease

| 项 | 说明 |
| --- | --- |
| 函数名 | `PrimaryContextRetain(uint32_t devId)` / `PrimaryContextRelease(uint32_t devId, bool isForceReset)` |
| 功能描述 | Retain 通过 `PreparePrimaryContext` 取出/新建 primary，再 `InitializePrimaryContext`；失败走 `RollbackPrimaryContextInit + RestorePrimaryContextRef`。Release 在 `non-force` 下做一次 `TryDecRef`，`force` 下循环 `TryDecRef` 直到 `reset==true`，随后 `TearDown → ReleaseResourcesAfterTearDown → SetCurRef(nullptr) → refObj.SetValAndResetRef(ctx)`。 |

### 6.9 ApiImpl::DeviceReset

| 项 | 说明 |
| --- | --- |
| 函数名 | `DeviceReset(int32_t devId, bool isForceReset)` |
| 功能描述 | 改为：取 `CurrentContext()`，若它是当前设备上的非 primary 显式 context，调 `ResetExplicitContext(curCtx, isForceReset)`；否则调 `PrimaryContextRelease(devId, isForceReset)`。当前 context 为空时返回 `RT_ERROR_CONTEXT_NULL`，**不再隐式恢复 primary**。 |

### 6.10 ApiImpl::ContextDestroy / DestroyInactiveContext / CanDestroyInactiveContext

| 项 | 说明 |
| --- | --- |
| 功能描述 | active 普通 context destroy 走 `TearDown → ReleaseResourcesAfterTearDown → SetContextDeleteStatus → TryDeleteIfNeeded`；如果传入的是已经 `NOT_INITIALIZED/FINALIZED` 的普通 context，`CanDestroyInactiveContext` 改为 `AcquireInactiveContextForDestroy + DestroyInactiveContext`，闭合 TOCTOU。 |

### 6.11 ApiImpl::CheckOptionalEventContextStatus

| 项 | 说明 |
| --- | --- |
| 函数原型 | `rtError_t CheckOptionalEventContextStatus(Context *eventCtx, uint64_t eventCtxEpoch);` |
| 功能描述 | Event/IpcEvent 入口的 epoch 校验：`eventCtx == nullptr` 直接放行（event 未绑 ctx）；否则 `ACQUIRE_EPOCH_CTX_OR_RETURN`，并叠加 `ctxGuard->CheckStatus()`。 |

> 说明：以上函数按层次依次描述：ACL → Runtime API（`ApiImpl::*`）→ Runtime 核心（`Context::*` / `ContextManage::*` / `ContextAcquire`）→ Driver/HAL（仅复用，不修改）。

## 7. 数据描述

### 7.1 新增公共数据项（ACL 层）

| 名称 | 值 | 含义 |
| --- | --- | --- |
| - | - | 无新增对外宏；ACL 接口形态保持不变 |

### 7.2 Runtime 对应数据项

| 名称 | 值 | 含义 |
| --- | --- | --- |
| `Context::CONTEXT_MAGIC` | `0xA55A2023ULL` | 对象有效 magic |
| `Context::CONTEXT_MAGIC_INVALID` | `0x0ULL` | 对象失效 magic |
| `Context::INVALID_EPOCH` | `0ULL` | epoch 未初始化/已废弃 |
| `CONTEXT_IN_USE_WAIT_TIMEOUT_NS` | `30s` | `WaitUntilInUseCount` 超时阈值 |

### 7.3 内部类型

| 名称 | 值 | 含义 |
| --- | --- | --- |
| `ContextState` | `NOT_INITIALIZED/INITIALIZING/ACTIVE/FINALIZING/FINALIZED/DEINITIALIZING` | 生命周期状态机 |
| `ContextAccessMode` | `USER / INTERNAL` | 访问模式：USER 严格仅 `ACTIVE`，INTERNAL 额外允许 `INITIALIZING/FINALIZING` |
| `ContextProtect::RefMode` | `NEW_IN_USE_REF / EXISTING_IN_USE_REF` | 显式引用模式 |
| `Context::lifecycleState_` | `std::atomic<ContextState>` | 当前状态机值 |
| `Context::magic_` | `std::atomic<uint64_t>` | 对象有效性 magic |
| `Context::epoch_` | `std::atomic<uint64_t>` | 全局递增世代号；`AttachDevice` 时刷新 |
| `Context::count_` | `std::atomic<uint64_t>` | in-use ref（`ContextProtect` 维护） |
| `Context::threadRefCount_` | `std::atomic<uint64_t>` | 线程绑定 ref（TLS 维护） |
| `Context::resourcesReleased_` | `std::atomic<bool>` | `ReleaseResourcesAfterTearDown` 幂等保护 |
| `Context::isForceReset_` | `bool` | 透传到 `DeviceRelease/StopAicpuExecutor` 决定 quick-close |

数据规则与映射：
- `GetCount() = count_ + threadRefCount_`；`GetInUseCount()` 仅 `count_`。
- `WaitUntilInUseCount` 等的是 `count_`（避免被静态线程绑定卡住）；`TryDeleteIfNeeded` 看的是 `GetCount()`（确保所有引用都释放才删）。
- `epoch` 与对象身份：地址相同但 epoch 不同 → 视为已被复用，回滚 in-use ref，返回 `RT_ERROR_CONTEXT_DEL`。
- 资源对象 owner 关联：
  - `Event::ctxEpoch_` / `IpcEvent::ctxEpoch_`：构造时快照。
  - `Stream::context_` / `Model::context_` / `Label::context_`：本次未引入 owner epoch，依赖 `ContextAcquire(USER)` 的 state 校验。

### 7.4 底层驱动相关数据项

| 名称 | 含义 |
| --- | --- |
| `tsdClose_` | 普通设备关闭路径（非 force / 非 RUNNING_DOWN） |
| `tsdCloseEx_(... TSD_CLOSE_EX_FLAG_QUICK_CLOSE)` | 强制 + DEV_RUNNING_DOWN 下的快速关闭路径 |
| `DeviceErrorProc::SendTaskToStopUseRingBuffer` | ringbuffer cleanup task；本次幂等化 |
| `Device::PrepareStop()` | 在 `FINALIZING` 窗口提交 cleanup task 的语义钩子 |

## 8. 遗留问题

- 资源对象（`Stream` / `Model` / `Label` / `Notify` / `CountNotify`）当前仅有父提交 `8ef28993` 的 `rtInnerObject + magic` 入口拦截 + 本次 `ContextAcquire` 校验，**不**具备完整对象级 `magic + lifecycleState_ + Protect + delayed delete`。这是后续独立 PR 的扩展项（参考 `.local/docs/stream_event_model_uaf_modification_map.md`）。
- `Notify::GetNotifyId / GetNotifyPhyInfo / NotifyGetAddrOffset` 没有 owner context epoch，inactive explicit destroy 后存在错误成功风险（`.local/aclrtNotifyContextAbnormalE2E.cpp` case2 已记录），列为 P0 后续修复项。
- `ApiImpl::ValidateStreamSynchronizeHandle` 对 `Id_() == MAX_INT32_NUM` 的 `RT_STREAM_FORBIDDEN_DEFAULT` 特殊 stream 直接放行，建议补 `stm->Context_() == curCtx` 等价校验，列为 P0 后续修复项。
- `Label::Destroy / Set / Goto` 仍只判 `lbl->Context_() == curCtx`，无 owner epoch；primary reinit 后旧 label 不能保证失败。列为 P1。
- `Runtime::SaveModelDataInfoToList` 仍直接用 `dereferenceCtx->GetModuleWithoutCreate(prog)` 与 `dereferenceCtx->Device_()`，未走 `ContextAcquire`，列为 P1。
- `aclrtCntNotifyContextAbnormalE2E` 在当前平台 SKIP（feature not support），无法验证完整 context-loss 语义。
- API 文档同步状态：`docs/03_api_ref` 当前仅描述 ACL 接口，本次重构未改对外接口，无新接口需要新增；后续若给资源对象加 owner epoch，再同步更新文档。
- 行尾符（CRLF/LF）混用造成 diff 噪声，本轮约定不处理。
- `[GARENTEST]` 调试日志与 `LogContextStateTransition` 的 WARNING 级别日志：合入主干前必须清理（参考 `.local/docs/memory.md`）。
- `CONTEXT_IN_USE_WAIT_TIMEOUT_NS = 30s` 当前硬编码，超长 device 任务 + 同步销毁可能误判，后续可做成可配置项。
- `AcquireInactiveContextForDestroy` 的错误码粒度（`ctx 不在 set / primary / magic 失效` 都返回 `RT_ERROR_CONTEXT_NULL`，仅 state 非 inactive 返回 `RT_ERROR_CONTEXT_DEL`）与 active 路径划分不完全对齐，后续若诊断需要细分再调整。

## 9. 异常处理

- 沿用既有 `ERROR_RETURN / COND_RETURN_ERROR_MSG_*` 宏；新增 `ACQUIRE_*_CTX_OR_RETURN` 宏在入口快速失败，不深入 `Context_()->Device_()`。

| 场景 | 返回行为 |
| --- | --- |
| `ctx == nullptr` 或不在 `ContextDataManage` 集合中 | `RT_ERROR_CONTEXT_NULL`，不解引用，不修改 TLS |
| `magic_` 失效 | `RT_ERROR_CONTEXT_NULL`（不区分到 magic 级别错误码） |
| `IsStateAccessible(USER)` 不为 `ACTIVE` | `RT_ERROR_CONTEXT_DEL`（destroyed/not-initialized 语义） |
| `IsStateAccessible(INTERNAL)` 不在 `{ACTIVE, INITIALIZING, FINALIZING}` | `RT_ERROR_CONTEXT_DEL` |
| `ContextAcquire` epoch 不匹配（地址被复用） | 回滚 in-use ref，返回 `RT_ERROR_CONTEXT_DEL` |
| `WaitUntilInUseCount` 超时（30 秒） | `RT_ERROR_WAIT_TIMEOUT`；`SetTearDownExecuteResult(TEARDOWN_ERROR)` 把 state 回到 `ACTIVE` 允许重试 |
| `DeviceReset` 当前 ctx 为空 | `RT_ERROR_CONTEXT_NULL`，不再隐式 reset primary |
| 普通 ctx reset 后再 `aclrtSetCurrentContext(ctx)` | 由 `CheckContextIsValid(USER)` 拒绝（`NOT_INITIALIZED`） |
| primary ctx reset 后再调资源 API | 同上拒绝；调用方需先 `aclrtSetDevice(devId)` 重新激活 |
| XPU null stream 在 `CheckStreamSynchronizeParam` 早期 device 判空 | `RT_ERROR_INVALID_VALUE`（避免 `curCtx->Device_()->GetChipType()` 解引用空指针） |
| 平台/驱动不支持（如 CntNotify） | 父提交 + ACL 透传 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`，本次不改 |
| 底层 HAL 失败 | 与既有错误码透传规则一致，本次不新增映射 |

底层错误到上层错误码映射保持现状：driver 错误透传至 `rtError_t`，再由 `aclrt_impl` 统一转 `aclError`。本次仅新增了 `RT_ERROR_CONTEXT_DEL` / `RT_ERROR_CONTEXT_NULL` / `RT_ERROR_WAIT_TIMEOUT` 在 context 失效路径上的统一返回点。

## 10. 性能需求

- 不引入额外的内存拷贝或重型数据结构。
- 关键开销：
  - `ContextAcquire` 一次：rlock 内的 `IsContextTracked`（hash 集合查询）+ `magic_` / `lifecycleState_` 原子读 + `ContextInUse` 原子加 1；析构时一次原子减 1 + `TryDeleteIfNeeded`。整体在数百 ns 量级，与既有 `ContextProtect + CheckContextIsValid` 等价。
  - epoch 比对：单次原子 `load`，无锁。
  - `WaitUntilInUseCount` 是忙等，30 秒上限；正常路径 in-use ref 应在毫秒级清零。
- 与既有同类接口的性能量级对比：增量在校验/RAII 层，主路径不变；旁路化 cleanup task（演进项）可再降一层；非性能敏感场景。
- 本次需求**无额外性能指标**，回归只看主线 UT/E2E 不退化、`device_reset_force_test` 不出现 30 秒级阻塞。

## 11. 维测需求

- 复用既有日志与错误定位能力（`RT_LOG_*`、`error_message_manage`、`error_manager`）。
- 推荐保留/新增日志关键字段：
  - `ContextAcquire` 失败时记录：`ctx`/`expectedEpoch`/`ctx->Epoch()`/`ctx->GetState()`/`accessMode`/上层 API 名。
  - `ResetExplicitContext` / `PrimaryContextRelease` 流程关键节点（`TearDownIsCanExecute`、`WaitUntilInUseCount`、`SetTearDownExecuteResult`、`ReleaseResourcesAfterTearDown`）。
  - `DeviceRelease` 是否走 quick-close（`isForceReset && DEV_RUNNING_DOWN`）。
- 问题定位分类指引：
  - `RT_ERROR_CONTEXT_NULL` —— 多为 ctx 已被 `RemoveContextFromSet`、未 `aclrtSetDevice/SetCurrent`，或 magic 失效。
  - `RT_ERROR_CONTEXT_DEL` —— state 不可访问（destroyed/not-initialized）或 epoch 不匹配（primary reinit 后旧句柄）。
  - `RT_ERROR_WAIT_TIMEOUT` —— in-use ref 30 秒未归零；查泄漏的 `ContextProtect/ContextAcquire` 调用点或异步 task 残留。
- `LogContextStateTransition` 需在合入主干前下沉到 `RT_LOG_DEBUG` 或删除整体函数，避免每次状态切换刷 WARNING。
- 合入前清理 4 处 `[GARENTEST]` 调试日志（`api_impl.cc:3790/3801/3819/3860`、`context.cc:146`）。

## 12. 多线程场景

- 新增同步原语：
  - `Context::magic_`、`lifecycleState_`、`epoch_`、`count_`、`threadRefCount_`、`resourcesReleased_` 全部为 `std::atomic`，使用 `acquire/release/acq_rel` 语义。
  - `ContextManage` 的全局集合保持既有 `RwLock` 模型；`AcquireInactiveContextForDestroy` 在同一把 rlock 内一体化检查 + `ContextInUse`。
- 同上下文/同设备并发使用语义：
  - 多线程同时 USER 访问同一 ACTIVE context：通过 `ContextAcquire` 各自加一份 in-use ref，安全。
  - A 线程在销毁，B 线程同时使用：A 在 `TearDownIsCanExecute()` 内 `TrySwitchState(ACTIVE → FINALIZING)` 后，B 的 USER 访问被 `IsStateAccessible(USER)` 拒绝；B 的 INTERNAL 访问只在 `FINALIZING` 期间允许，且仍持有 in-use ref → `WaitUntilInUseCount(1U)` 不会过早返回。
  - A 销毁完成 → state `NOT_INITIALIZED` → C 持有 ctx 的 stream 调 API：USER 入口被 `CheckContextIsValid` 拦截，安全失败。
- primary reset / reinit 与旧资源对象并发：
  - primary 重 attach → epoch 刷新；旧 Event/IpcEvent 通过 `ctxEpoch_` 比对失败，返回 `RT_ERROR_CONTEXT_DEL`。
  - 当前未给 Stream/Model/Label/Notify/CountNotify 引入 owner epoch，依赖 USER 模式下的 state 校验和 magic 入口（待后续闭合）。
- 调用方使用约束：
  - 不要把 `Context *` 长期缓存到外部容器；如必须缓存，访问时必须用 `ContextAcquire`（USER 模式）+ `error()` 判定。
  - 异步回调中不要保存裸 `Stream *`：参考 `MemPoolFreeAsyncCallbackData` 仅保留 `streamId/deviceId`。
  - 任何尝试在 `DEINITIALIZING / FINALIZED` 状态下提交 task 都视为 BUG；cleanup task 必须在 `FINALIZING` 窗口内提交（通过 `Device::PrepareStop()`）。

## 13. DT 设计

### 13.1 测试范围

| 测试类别 | 关键测试项 | 测试方法 | 用例类型 |
| --- | --- | --- | --- |
| 编译 | 全平台（others/tiny/910B/kirin）增量编译通过；新增 `context_guard.hpp` 依赖正确传递 | `bash build.sh --pkg --build_host_only` | UT 前置 |
| Runtime UT | `ContextState` 状态机切换、`HasValidMagic`、`GetCount/GetInUseCount`、`WaitUntilInUseCount` 30s 超时回滚 | `bash tests/build_ut.sh -u runtime`，新增 `rt_utest_api_context.cc` | UT |
| Runtime UT | `ContextManage::AcquireInactiveContextForDestroy` 与 `TryDeleteIfNeeded` rlock/wlock 互斥 | mock 集合 + `GlobalMockObject` | UT |
| Runtime UT | `ContextAcquire` 三路：raw、epoch 重载、解引用计数；epoch 不匹配回滚 ref | UT 直接调用 | UT |
| Runtime UT | primary reset 后对象保留、状态 `NOT_INITIALIZED`、`SetDevice` 复用同对象、`epoch` bump | `tests/ut/runtime/runtime/test/rt_utest_api_context.cc`、`platform/910B/rt_utest_api_context.cc` | UT |
| Runtime UT | 普通 ctx reset 后状态 `NOT_INITIALIZED`，不可再 `SetCurrent`，仍可 destroy | 同上 | UT |
| Runtime UT | `TestContextThreadRefCountTracksBinding` —— TLS 切换驱动 `ContextThreadBind/Unbind` | UT | UT |
| ACL UT | 公开 API 在非 ACTIVE context 下统一返回 `RT_ERROR_CONTEXT_NULL/DEL` | `bash tests/build_ut.sh -u acl` | UT |
| Runtime UT | `ApiDCDisableThreadTest` 等 reset 用例移除内嵌 `rtDeviceReset` 后稳定通过 | `rt_utest_kernellaunch.cc`、`rt_utest_model.cc` | UT |
| ST | 单 device 主线 4 条：primary force reset and reinit keeps handle / explicit force reset requires destroy / sibling explicit isolation / shared explicit destroy invalidates stale binding | `aclrtContextSingleDeviceE2E.cpp` | ST |
| ST | 资源对象异常：Stream/Event/EventWaitReset/Capture/Label/Callback 在 context-loss 后稳定失败 | `.local/aclrt*ContextAbnormalE2E.cpp` 系列 | ST |
| ST | `aclrtNotifyContextAbnormalE2E`：metadata getter 历史漏洞观察 | `.local/aclrtNotifyContextAbnormalE2E.cpp` | ST（部分 P0 后续闭合） |
| ST | `aclrtCntNotifyContextAbnormalE2E`：当前平台 SKIP，特性支持后回归 | `.local/aclrtCntNotifyContextAbnormalE2E.cpp` | ST（条件） |
| 故障注入 | mock `SendTaskToStopUseRingBuffer` 失败 → `PrepareStop` warning + reset 仍完成、设备资源不泄漏 | `RawDevice` UT | UT |
| 多线程压测 | 多线程并发 `SetDevice/ResetDevice/CreateContext/DestroyContext` + 资源 API 调用，跑 1h | E2E 压测脚本 | ST |
| ASan | `bash tests/build_ut.sh -u runtime --asan` 全量回归，确认无 UAF/heap-buffer-overflow | UT | UT |

### 13.2 关键 DT 点

1. **状态机正确性**：`ACTIVE → FINALIZING → FINALIZED → NOT_INITIALIZED` 路径完整；`USER` 模式拒绝 `INITIALIZING`；`INTERNAL` 拒绝 `DEINITIALIZING`。
2. **primary 常驻**：reset 前后 `Context*` 地址不变；`epoch` bump；`refObj.GetVal()` 仍有值但 `GetRef()` 归零；下次 `SetDevice` 复用对象。
3. **延迟释放**：destroy 后 `GetCount() != 0` 时对象保留；其他线程 USER 访问被拒；释放最后一份引用后真正 delete。
4. **TOCTOU 闭合**：`AcquireInactiveContextForDestroy` 与 `TryDeleteIfNeeded` 并发执行不会出现"刚校验通过即被 delete"。
5. **epoch 防 ABA**：destroy primary → `aclrtSetDevice` reinit 后 `Event` 旧句柄 record/wait/query 应稳定 `RT_ERROR_CONTEXT_DEL`。
6. **`WaitUntilInUseCount` 超时**：注入泄漏 in-use ref 的场景，30 秒后返回 `RT_ERROR_WAIT_TIMEOUT`，state 回到 `ACTIVE`，重试可继续。
7. **DeviceReset 当前上下文**：当前线程绑定显式 ctx → `ResetExplicitContext`；当前线程未绑定 → `PrimaryContextRelease`；`curCtx == nullptr` → `RT_ERROR_CONTEXT_NULL`，不隐式恢复 primary。
8. **force vs non-force**：`force` 在 primary `RefObject` 上循环 `TryDecRef`；`non-force` 仅一次；`tsdCloseEx_(... QUICK_CLOSE)` 仅在 force + `DEV_RUNNING_DOWN` 触发。
9. **ringbuffer cleanup**：`PrepareStop` 在 `FINALIZING` 提交、`Stop` 内幂等回退；group 切换/重建时 `stopTaskSent_` 复位。
10. **资源对象路径**：所有 `obj->Context_()->Device_()` 直链访问已经经 `ACQUIRE_*_CTX_OR_RETURN` 收敛；`api_impl_soma.cc` 异步回调不再保存裸 `Stream*`；`fast_recover.cc` / `snapshot_process_helper.cc` 等容器遍历跳过 `device_==nullptr` / 非 ACTIVE。
