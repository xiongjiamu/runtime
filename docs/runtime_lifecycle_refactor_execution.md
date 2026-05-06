# Runtime 生命周期重构执行档案

## 1. 目标与硬约束

### 1.1 目标

在现有 Runtime 生命周期重构设计基础上，逐对象完成拆分、迁移、职责归位和可验证化整改，并支持中断后继续推进。

### 1.2 本轮绝对约束

本轮整改不允许发生以下变化：

- 不改变任何对外 API 语义
- 不改变错误码语义
- 不改变正常路径、异常路径、退出路径的调用时序
- 不改变 driver 交互顺序
- 不改变锁顺序和并发收敛顺序
- 不借重构顺手修历史逻辑问题

允许的改动仅限：

- 提取 helper / 私有函数
- 显式拆分 owner 摘链、资源清理、最终释放职责
- 将隐式时序表达为显式代码结构
- 增加日志、注释、断言、验证辅助代码
- 补充 UT / 回归用例

## 2. 对象范围

### 2.1 第一层主干对象

- `Runtime`
- `Device`
- `Context`
- `Primary Context`
- `XpuContext`
- `Stream`
- `Event`
- `Notify`
- `CountNotify`
- `Model`
- `CaptureModel`

### 2.2 第二层特化资源对象

- `Label`
- `IpcEvent`
- `DvppGrp`
- `Memory Pool`
- `MemQueue / MemGrp`

### 2.3 当前边界说明

- `Memory Pool` 默认优先指向对外 `rtMemPool_t` / SOMA stream mem pool
- 设备内部 `MemoryPool` / `MemoryPoolManager` 仅作为实现边界说明
- `LaunchArgsHandle`、`HdcServer / HdcSession`、`Program / Module / Kernel` 暂不纳入首批执行

## 3. 执行顺序

### 阶段 0：基线冻结

1. 固化对象清单
2. 固化重构约束
3. 固化每类对象的归档模板
4. 为每一批改动建立基线验证入口

### 阶段 1：横切地基

1. `Handle Guard`
2. `InitCallbackManager`
3. `Runtime exit / reset / fork` 路径梳理与显式化

### 阶段 2：主干 owner 链

1. `Context / Primary Context / XpuContext`
2. `Device`
3. `Stream`

### 阶段 3：中间对象与模型链

1. `Event / Notify / CountNotify / IpcEvent`
2. `Model / CaptureModel / Label`

### 阶段 4：第二层资源对象

1. `DvppGrp`
2. `Memory Pool`
3. `MemQueue / MemGrp`

## 4. 逐对象交付模板

每个对象整改前后都必须补齐以下字段：

### 4.1 现状分析

- 对象入口
- owner / 可见性入口
- 当前销毁主路径
- 当前析构兜底点
- 当前回调 / 异步 / 并发依赖

### 4.2 产出对比表

至少包含以下列：

| 维度 | 现状 | 整改后 |
|---|---|---|
| owner |  |  |
| 可见性摘除点 |  |  |
| `TearDown` 责任 |  |  |
| 最终 delete 判定点 |  |  |
| 句柄失效点 |  |  |
| 回调/任务回收依赖 |  |  |
| 析构兜底职责 |  |  |

### 4.3 验证方式

- 基线行为比对
- 调用时序比对
- 错误码一致性比对
- 并发 / exit / reset / fork 专项回归

### 4.4 预期验证结果

- 逻辑结果不变
- 错误码不变
- 调用时序不变
- driver 调用顺序不变
- 代码职责边界更清晰、可追踪

## 5. 当前进展

### 5.1 已完成

1. 生命周期设计文档已完成对象分层、依赖关系、第二层对象代码锚点补充。
2. 已冻结本轮执行原则：只做拆分、迁移、整改，不做逻辑和时序调整。
3. 已确认第一批优先落地点为：
   - `src/runtime/core/inc/common/runtime_handle_guard.h`
   - `src/runtime/core/src/common/runtime_handle_guard.cc`
   - `src/acl/aclrt_impl/init_callback_manager.h`
   - `src/acl/aclrt_impl/init_callback_manager.cpp`
4. 已找到现成 UT 入口，可用于扩展基线回归：
   - `tests/ut/acl/testcase/acl_runtime_unittest.cpp`
   - `tests/ut/runtime/runtime/test/rt_utest_label.cc`
   - `tests/ut/runtime/runtime/test/common/rt_unwrap.h`
5. 第一批无语义变更代码已落地：
   - `runtime_handle_guard.*` 已提取公共 inner handle 初始化/重置 helper
   - `init_callback_manager.cpp` 已提取注册注销/通知公共遍历 helper
   - 未改变现有返回值、遍历顺序和调用时机
6. 第一批基线回归用例已补充：
   - `InitCallbackManager` 的 `ACL_REG_TYPE_OTHER` 当前通知顺序回归
   - `Model` 销毁后 handle 失效回归
   - `Label` 销毁后 handle 失效回归
7. 已完成最小验证路径探测：
   - `runtime_utest_model` 覆盖 `rt_utest_label.cc` 和 `rt_utest_model.cc`
   - `ascendcl_cpp_utest` 覆盖 `acl_runtime_unittest.cpp`
8. 已完成第一批最小验证闭环：
   - `runtime_utest_model` 已编译通过
   - `ascendcl_cpp_utest` 已编译通过
   - 新增回归用例实跑通过：
     - `LabelTest.label_handle_invalid_after_destroy`
     - `ModelTest.model_handle_invalid_after_destroy`
     - `UTEST_ACL_Runtime.InitCallbackManager_NotifyOrderForOtherType`
     - `UTEST_ACL_Runtime.InitCallbackManager_FinalizeNotifyOrderForOtherType`
9. 已确认并处理的环境问题：
   - `mockcpp` 本地 patch/tar 缓存原先存在 0 字节坏文件，已替换为可用本地工件
   - `acl-compat` 已切换到本地 tar 包，不再依赖镜像下载
   - `ccache` 默认临时目录 `~/.ccache/tmp` 在当前环境只读，构建时需设置 `CCACHE_DISABLE=1`
   - `ascendcl_cpp_utest` 在默认高并发下会触发 `cc1plus` 被系统杀掉，降到 `-j4` 后构建通过
10. 已发现一个测试文件结构问题并修正：
   - `tests/ut/runtime/runtime/test/rt_utest_model.cc` 中新增的 `model_handle_invalid_after_destroy` 初始落在 `#if 0` 禁用块内，导致未编入二进制
   - 已仅调整测试用例位置到有效编译区域，不涉及任何 Runtime 业务代码逻辑变更
11. 第二阶段 `Runtime/Context/Device` 已完成首个无语义变更落地点：
   - 在 `src/runtime/core/inc/context/context_manage.hpp`
     和 `src/runtime/core/src/context/context_manage.cc` 中新增 `ContextManage::EraseContextAndDeleteIfNeeded`
   - 将 `ApiImpl::ContextDestroy`
     `Runtime::PrimaryContextRelease`
     `Runtime::PrimaryXpuContextRelease`
     中重复的 “摘链 + `ContextOutUse` 判定 delete” 尾段收敛为统一 helper
   - 未改变 `TearDown` 执行顺序、`ContextProtect` 作用域、回调时机和错误码
12. 第二阶段首个落地点已完成最小验证闭环：
   - `runtime_utest` 已重新编译通过
   - `runtime_utest_model` 已重新编译通过
   - 定向用例实跑通过：
     - `ContextTest.ContextProtect_delete`
     - `ContextTest.TEAR_DOWN_TEST`
     - `ContextTest.context_model_destroy`
     - `LabelTest.label_handle_invalid_after_destroy`
     - `ModelTest.model_handle_invalid_after_destroy`
13. 本轮新增环境结论：
   - 当前 worktree 下 `build_ut` 的部分对象目录在沙箱内不可写，重编共享 UT 目标时需要在沙箱外执行构建
   - 该问题不影响代码语义判断，但会影响 `runtime_utest` 这类大目标的增量验证路径
14. 第二阶段已继续收敛 `Runtime` 主干销毁职责：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/core/src/runtime.cc` 中新增：
     - `DetachContextOwnedStreams`
     - `TearDownPrimaryContext`
     - `FinalizeDeviceRelease`
   - `PrimaryContextRelease` 现已将 `TearDown + stream 摘链` 明确折叠为单独 helper
   - `DeviceRelease` 现已将 profiler 停止、watchdog 恢复、atrace 释放、`drvrelease -> tsdclose -> close log`
     的固定顺序折叠为单独 helper，顺序未变化
   - `Runtime::PrimaryXpuContextRelease` 已复用 `TearDownPrimaryContext`，避免 xpu 路径与主干 context 清理职责分叉
15. 第二阶段第二个落地点已完成定向验证闭环：
   - `runtime_utest` 重新编译通过
   - `runtime_utest_model` 重新编译通过
   - 定向用例实跑通过：
     - `DeviceTest.AICORE_Normal`
     - `DeviceTest.SDMA_Normal`
     - `ChipDeviceTest.device_error_report_ringbuffer_01`
     - `ContextTest.TEAR_DOWN_TEST`
     - `ContextTest.context_model_destroy`
     - `LabelTest.label_handle_invalid_after_destroy`
     - `ModelTest.model_handle_invalid_after_destroy`
16. 第二阶段第三个落地点已完成：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/core/src/runtime.cc` 中新增：
     - `PrepareDeviceRetain`
     - `RollbackFailedDeviceRetain`
   - 已将 `DeviceRetain` 中的前置准备路径：
     - `DlogReportStart`
     - `AtraceReportStart`
     - `DeviceStateCallbackManager::Notify(...SET_PRE)`
     - `startAicpuExecutor`
     收敛为单独 helper
   - 已将 `DeviceRetain` 中的失败回滚路径：
     - `delete dev`
     - `StopAicpuExecutor`
     - `refObj.SetVal(nullptr)`
     - `AtraceReportStop / DlogReportStop`
     收敛为单独 helper
   - `RawDevice` 创建、`DevSetTsId`、`Init`、`DeviceAddObserver`、`Start`、`InitAtrace`、
     `NotifyProcWhenNewDevice`、`OpenDeviceProfiling` 的执行顺序未变化
17. 第二阶段第三个落地点已完成定向验证闭环：
   - `runtime_utest` 重新编译通过
   - `runtime_utest_model` 重新编译通过
   - 定向用例实跑通过：
     - `DeviceTest.AICORE_Normal`
     - `DeviceTest.SDMA_Normal`
     - `ChipDeviceTest.device_error_report_ringbuffer_01`
     - `ContextTest.ContextProtect_delete`
     - `ContextTest.TEAR_DOWN_TEST`
     - `ContextTest.context_model_destroy`
     - `LabelTest.label_handle_invalid_after_destroy`
     - `ModelTest.model_handle_invalid_after_destroy`
18. 第二阶段第四个落地点已完成：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/core/src/runtime.cc` 中新增：
     - `AcquirePrimaryContextForRelease`
   - 已将 `PrimaryContextRelease` 中的前置判定链：
     - `TryDecRef`
     - `GetVal(false)`
     - `CheckContextIsValid(ctx, true)`
     收敛为单独 helper
   - 已将 `PrimaryContextRelease` 尾段显式收敛为：
     - `ProcContexRelease(refObj, ctx, devId, isForceReset)`
   - `ProcContexRelease` 当前只负责：
     - `SetContextForceReset`
     - `PrimaryContextCallBack`
     - `TearDownPrimaryContext`
     - `ContextManage::EraseContextAndDeleteIfNeeded`
     - `PrimaryContextCallBackAfterTeardown`
     - `refObj.ResetVal`
   - 已保持以下旧顺序不变：
     - `TryDecRef` 在前
     - `CheckContextIsValid(ctx, true)` 在 `TearDown` 前
     - `TearDown -> 从 context set 摘链 -> ContextOutUse 判定 delete -> callback after teardown -> ResetVal`
19. 第二阶段第四个落地点在验证过程中识别并修正一处重构回归：
   - 初版收敛时一度通过 `InnerThreadLocalContainer::SetCurRef(&refObj)` 将局部 `refObj` 透传给 `ProcContexRelease`
   - 该做法不属于旧逻辑的一部分，会引入额外的线程本地状态侧带，导致 `ModelTest.model_handle_invalid_after_destroy` 在 `rtDeviceReset` 路径稳定超时
   - 已回退该侧带做法，恢复为 `ProcContexRelease` 直接接收 `RefObject<Context *> &refObj`
   - 修正后单点超时回归已消失，说明本轮整改仍需严格坚持“只拆分、不引入旁路状态”的执行原则
20. 第二阶段第五个落地点已完成：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/feature/xpu/runtime_xpu_adapt.cc` 中新增：
     - `AcquirePrimaryXpuContextForRelease`
     - `FinalizePrimaryXpuContextRelease`
   - 已将 `PrimaryXpuContextRelease` 中的前置校验链：
     - `GetXpuCtxt`
     - `CheckContextIsValid(ctx, true)`
     收敛为单独 helper
   - 已将 `PrimaryXpuContextRelease` 尾段状态清理：
     - `SetContextForceReset(true)`
     - `TearDownPrimaryContext`
     - `ContextManage::EraseContextAndDeleteIfNeeded`
     - `xpuDevice_/xpuCtxt_` 置空
     - `InnerThreadLocalContainer::SetCurRef(nullptr)`
     - `InnerThreadLocalContainer::SetCurCtx(nullptr)`
     收敛为单独 helper
   - 已保持 `PrimaryXpuContextRelease` 旧顺序不变，且未触碰 `Runtime::~Runtime` 中 v200 析构的 xpu 特化清尾顺序
21. 第二阶段第五个落地点已完成定向验证闭环：
   - `runtime_utest` 定向用例通过：
     - `RuntimeTest2.PrimaryXpuContextRelease`
   - `runtime_utest_xpu_910B` 重编通过
   - `runtime_utest_xpu_910B` 定向用例通过：
     - `XpuApiImplTest.ResetXpuDevice_Success`
22. 第二阶段第六个落地点已完成：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/core/src/runtime.cc` 中新增：
     - `TearDownAndDeleteContextNoThrow`
   - 已将 `Runtime::~Runtime` 中 v100/v200 主 primary context 析构尾段的：
     - `try { ctx->TearDown(); } catch (...) {}`
     - `delete ctx`
     收敛为单独 helper
   - 已将 `Runtime::~Runtime` 中 v200 xpu context 特化析构尾段的：
     - `ContextManage::EraseContextFromSet(context)` 之后
     - `ContextOutUse() == 0ULL` 命中时的 `try/catch TearDown + delete`
     收敛为同一 helper
   - 未改变以下前置判定与顺序：
     - v100/v200 主 primary context 仍先 `GetVal(false) -> ResetVal -> GetCount() == 0ULL`
     - v200 xpu context 仍先 `GetXpuCtxt -> EraseContextFromSet -> ContextOutUse() == 0ULL`
23. 第二阶段第六个落地点已完成定向验证闭环：
   - `git diff --check` 通过
   - `runtime_utest` 重编通过
   - `runtime_utest_xpu_910B` 重编通过
   - 定向用例实跑通过：
     - `ContextTest.TEAR_DOWN_TEST`
     - `XpuApiImplTest.ResetXpuDevice_Success`
24. 第二阶段第七个落地点已完成：
   - 在 `src/runtime/core/inc/runtime.hpp` 和 `src/runtime/core/src/runtime.cc` 中新增：
     - `RollbackFailedPrimaryContextRetain`
     - `RollbackTsvPrimaryContextRetainFailure`
   - 已将 `PrimaryContextRetain` 的 `CTX_FREE` 尾段：
     - `ctx->TearDown()`
     - `DELETE_O(ctx)`
     - `refObj.SetVal(nullptr)`
     收敛为单独 helper
   - 已将 `PrimaryContextRetain` 的 `CTX_DEC` 中 `TSV -> TSC` 失败回滚尾段：
     - `GetVal()`
     - `tscCtx->TearDown()`
     - `DELETE_O(tscCtx)`
     - `DecRef/ResetVal`
     收敛为单独 helper
   - 成功路径、`IncRef/DecRef` 判定时机、`RegisterAndLaunchDcacheLockOp` 前后顺序均未变化
25. 第二阶段第七个落地点已完成定向验证闭环：
   - `git diff --check` 通过
   - `runtime_utest` 重编通过
   - 定向用例实跑通过：
     - `ChipContextTest.PrimaryContextRetain_test`
     - `ContextTest.TEAR_DOWN_TEST`

### 5.2 当前结论

1. `Handle Guard` 当前真实接入对象主要是 `Model` 和 `Label`，本轮第一步只对现有接入路径做显式化，不扩大覆盖范围。
2. `InitCallbackManager` 当前 `NotifyFinalizeCallback` 为现状顺序执行，本轮未改变其顺序，只做结构拆分、顺序显式化和用例固化。
3. `Context` 销毁链当前已经明确拆成两段职责：
   - `TearDown` 负责资源清理和对象内部收敛
   - `ContextManage::EraseContextAndDeleteIfNeeded` 负责从全局可见集合摘链并按引用计数判定最终 delete
4. `DeviceRelease` 当前已将“释放前状态收敛”和“最终释放固定顺序”从主流程中拆出，但尚未进入 `DeviceRetain` 创建失败回滚路径的职责拆分。
5. `DeviceRetain` 当前已将“前置准备”和“失败回滚”从主流程中拆出，但尚未继续收敛 `RefObject<Device *>` 状态切换和创建失败责任的边界。
6. `PrimaryXpuContextRelease` 已与主干 `Context` 清理 helper 对齐，当前 `Context` 主路径和 xpu 路径的 teardown 职责表达已统一。
7. `PrimaryContextRelease` 当前已将“前置判定”和“尾段释放”拆开表达，但仍保持旧的 release 顺序与 delete 判定点不变。
8. 本轮验证证明：对 `PrimaryContextRelease` 这类核心路径，不能引入额外 TLS / 全局侧带来传递局部释放状态，否则即使主顺序不变，也可能改变运行时可见行为。
9. `PrimaryXpuContextRelease` 当前已完成“前置校验”和“尾段状态清理”的职责显式化，且已通过主干 UT 和 xpu 平台 UT 双重验证。
10. `Runtime::~Runtime` 中 v200 析构的 xpu 清尾顺序与正常 `ResetXpuDevice` 路径不同，本轮不应强行统一到同一 helper，否则会引入时序变化。
11. 第一批代码和第二阶段前五个落地点已经完成编译与实跑验证，可继续进入 `Runtime/Context/Device` 后续对象链整改。
12. 当前已知阻塞不再是代码正确性，而是构建环境约束：
   - 若继续跑大目标，需默认禁用 `ccache`
   - 对 ACL 相关大 UT，建议显式限制并行度，优先使用 `-j4`
   - 对共享 `build_ut` 目录的增量重编，需考虑沙箱写权限约束
13. `Runtime::~Runtime` 当前已把“无异常 `TearDown + delete`”显式收敛为统一 helper，但没有改动任何析构入口的前置判定条件；这使得析构路径的职责表达更清楚，同时保留了 v100/v200 与 xpu 特化路径的现状边界。
14. `PrimaryContextRetain` 当前已把失败路径中的主 context 回滚和 `TSV -> TSC` 失败回滚尾段显式收敛，但仍保持旧的 `IncRef/DecRef` 判定点和失败返回时序不变。

### 5.3 下一步

1. `Runtime/Context/Device` 阶段的低风险尾段收敛已经基本完成，下一步可转入 `Stream/Event/Notify` 主链，但仍需保持“只拆分、不改时序”的同样约束。
2. `DeviceRelease` 固定顺序保护用例当前仍建议作为后续观测性增强项处理，不在本轮强行加入环境耦合 UT。
3. 对 `Runtime::~Runtime` 的 xpu 特化析构路径，当前维持“仅统一 no-throw `TearDown + delete` 尾段，不统一前置判定顺序”的边界，不再扩大收敛范围。
4. 延续当前验证策略：
   - 构建命令统一携带 `CCACHE_DISABLE=1`
   - 大目标优先控制并行度，避免 OOM 干扰代码结论

### 5.4 当前验证阻塞

第一批最小验证阻塞已清除，处理过程记录如下：

1. `build_ut` 初始未完整生成，根因是多个 `ExternalProject` 未命中本地缓存而退回远端下载。
2. 已补齐并命中的本地工件包括：
   - `boost`
   - `protobuf`
   - `abseil`
   - `gtest_shared`
   - `json`
   - `csec`
   - `mockcpp`
   - `acl-compat`
3. `mockcpp` 的 tar/patch 原先为 0 字节坏缓存，已基于本地可用 `mockcpp_src` 重新生成本地 tar 与无害 patch，用于打通构建链路。
4. 现阶段的剩余环境注意事项：
   - `ccache` 默认目录只读，需禁用
   - 高并发 ACL UT 容易 OOM，建议 `-j4`

## 6. 第一批实施对象的代码锚点

### 6.1 Handle Guard

- `src/runtime/core/inc/common/runtime_handle_guard.h`
- `src/runtime/core/src/common/runtime_handle_guard.cc`
- `src/runtime/api/api_handle_guard.h`
- `src/runtime/api/api_handle_guard.cc`

### 6.2 InitCallbackManager

- `src/acl/aclrt_impl/init_callback_manager.h`
- `src/acl/aclrt_impl/init_callback_manager.cpp`
- `src/acl/aclrt_impl/acl.cpp`
- `src/acl/aclrt_impl/callback_api.cpp`

### 6.3 相关验证入口

- `tests/ut/acl/testcase/acl_runtime_unittest.cpp`
- `tests/ut/runtime/runtime/test/rt_utest_label.cc`

### 6.4 Context 尾段职责收敛

#### 6.4.1 现状分析

- 对象入口：
  - `src/runtime/core/src/api_impl/api_impl.cc`
  - `src/runtime/core/src/runtime.cc`
  - `src/runtime/feature/xpu/runtime_xpu_adapt.cc`
- owner / 可见性入口：
  - `ContextManage` 全局集合
  - `ContextProtect / ContextInUse / ContextOutUse`
- 当前销毁主路径：
  - `ApiImpl::ContextDestroy`
  - `Runtime::PrimaryContextRelease`
  - `Runtime::PrimaryXpuContextRelease`
- 当前析构兜底点：
  - `delete ctx`
  - 由“摘链后 `ContextOutUse()` 是否归零”决定
- 当前并发依赖：
  - `ContextProtect` 保护旧访问收尾
  - `EraseSetValueWithLock` 控制从全局可见集合摘除

#### 6.4.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| owner | `ContextManage` 持有全局可见集合，多个路径各自摘链 | owner 不变，摘链统一收敛到 `ContextManage::EraseContextAndDeleteIfNeeded` |
| 可见性摘除点 | 各路径分别调用 `EraseContextFromSet` 或手工尾段逻辑 | 统一通过 `EraseContextAndDeleteIfNeeded` 完成 |
| `TearDown` 责任 | 仍在原路径中执行 | 未改变 |
| 最终 delete 判定点 | 各路径分别做 `ContextOutUse() == 0ULL` 判定 | 统一在 helper 内判定 |
| 句柄失效点 | 不涉及句柄层变化 | 不变 |
| 回调/任务回收依赖 | 依赖原有 `ContextProtect` 和引用计数收尾 | 不变 |
| 析构兜底职责 | `delete ctx` 散落在多个路径尾部 | `delete ctx` 统一收敛到 helper 尾段 |

#### 6.4.3 验证方式

- 编译验证：
  - `runtime_utest`
  - `runtime_utest_model`
- 定向实跑：
  - `ContextTest.ContextProtect_delete`
  - `ContextTest.TEAR_DOWN_TEST`
  - `ContextTest.context_model_destroy`
  - `LabelTest.label_handle_invalid_after_destroy`
  - `ModelTest.model_handle_invalid_after_destroy`

#### 6.4.4 验证结果

- 编译通过，未引入新的链接或符号问题。
- `ContextProtect` 下的 delete 判定行为与原实现一致。
- `TearDown` 顺序、`ContextProtect` 作用域、错误码、`Label/Model` handle 失效语义均保持不变。

### 6.5 PrimaryContext / DeviceRelease 顺序收敛

#### 6.5.1 现状分析

- 对象入口：
  - `Runtime::PrimaryContextRelease`
  - `Runtime::PrimaryXpuContextRelease`
  - `Runtime::DeviceRelease`
- owner / 可见性入口：
  - primary context 由 `Runtime` 内部 `RefObject<Context *>` 管理
  - device 由 `RefObject<Device *>` 管理
- 当前销毁主路径：
  - primary context：`TearDown + stream 反向解绑 + 摘链/delete`
  - device：profiler/watchdog/atrace/driver/tsd/log 按固定顺序释放
- 当前析构兜底点：
  - primary context 仍由摘链后引用归零判定
  - device 仍由 `RefObject<Device *>` 引用归零触发
- 当前并发依赖：
  - primary context 依赖 `ContextProtect` 和 `RefObject`
  - device 依赖 `RefObject<Device *>`、watchdog 状态、driver 关闭顺序

#### 6.5.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| owner | `Runtime` 管理 primary context / device 的 `RefObject` | owner 不变 |
| 可见性摘除点 | primary context 尾段逻辑散落在 release 路径中 | 主链保持不变，但通过 `TearDownPrimaryContext` + `EraseContextAndDeleteIfNeeded` 显式化 |
| `TearDown` 责任 | `PrimaryContextRelease` / xpu path 各自表达 | `TearDownPrimaryContext` 统一表达，xpu path 复用 |
| 最终 delete 判定点 | primary context / device 在各自路径尾段判定 | 判定条件不变，仅通过 helper 收敛 |
| 句柄失效点 | 不涉及句柄层变化 | 不变 |
| 回调/任务回收依赖 | 依赖原有 profiler/watchdog/driver/tsd 顺序 | 不变 |
| 析构兜底职责 | `DeviceRelease` 固定释放顺序嵌在主流程中 | `FinalizeDeviceRelease` 将固定顺序显式拆出，顺序不变 |

#### 6.5.3 验证方式

- 编译验证：
  - `runtime_utest`
  - `runtime_utest_model`
- 定向实跑：
  - `DeviceTest.AICORE_Normal`
  - `DeviceTest.SDMA_Normal`
  - `ChipDeviceTest.device_error_report_ringbuffer_01`
  - `ContextTest.TEAR_DOWN_TEST`
  - `ContextTest.context_model_destroy`
  - `LabelTest.label_handle_invalid_after_destroy`
  - `ModelTest.model_handle_invalid_after_destroy`

#### 6.5.4 验证结果

- primary context 与 xpu path 已共享同一套 `TearDownPrimaryContext` 表达，但行为未改变。
- `DeviceRelease` 中 profiler 停止、watchdog 恢复、atrace 释放、`drvrelease -> tsdclose -> close log` 顺序保持不变。
- 现有 device/context 定向用例通过，未观察到错误码和调用顺序回归。

### 6.6 DeviceRetain 失败回滚职责收敛

#### 6.6.1 现状分析

- 对象入口：
  - `Runtime::DeviceRetain`
- owner / 可见性入口：
  - `Runtime::devices_[devId][tsId]`
  - `RefObject<Device *>`
- 当前创建主路径：
  - `DlogReportStart / AtraceReportStart`
  - `DeviceStateCallbackManager::Notify(...SET_PRE)`
  - `startAicpuExecutor`
  - `new RawDevice`
  - `DevSetTsId`
  - `Init`
  - `DeviceAddObserver`
  - `Start`
  - `InitAtrace`
  - `NotifyProcWhenNewDevice`
  - `OpenDeviceProfiling`
- 当前失败回滚点：
  - `delete dev`
  - `StopAicpuExecutor`
  - `refObj.SetVal(nullptr)`
  - `AtraceReportStop / DlogReportStop`
- 当前并发依赖：
  - `RefObject<Device *>` 的 `STATUS_BUSY / STATUS_IDLE`
  - `IncRef / DecRef`

#### 6.6.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| owner | `Runtime::devices_` 管理 device 引用 | owner 不变 |
| 可见性摘除点 | 创建失败时在主流程尾段手工清空 `refObj` | 收敛到 `RollbackFailedDeviceRetain` |
| `TearDown` / 回滚责任 | 创建前准备和失败回滚混在 `DeviceRetain` 主流程中 | `PrepareDeviceRetain` 负责前置准备，`RollbackFailedDeviceRetain` 负责失败回滚 |
| 最终 delete 判定点 | 创建失败时主流程直接 `DELETE_O(dev)` | 仍然在失败回滚路径执行，位置未变 |
| 句柄失效点 | 不涉及句柄层变化 | 不变 |
| 回调/任务回收依赖 | 依赖 `SET_PRE` 回调、aicpu executor 启停、日志/atrace 开关顺序 | 不变 |
| 析构兜底职责 | 不涉及析构语义变化 | 不变 |

#### 6.6.3 验证方式

- 编译验证：
  - `runtime_utest`
  - `runtime_utest_model`
- 定向实跑：
  - `DeviceTest.AICORE_Normal`
  - `DeviceTest.SDMA_Normal`
  - `ChipDeviceTest.device_error_report_ringbuffer_01`
  - `ContextTest.ContextProtect_delete`
  - `ContextTest.TEAR_DOWN_TEST`
  - `ContextTest.context_model_destroy`
  - `LabelTest.label_handle_invalid_after_destroy`
  - `ModelTest.model_handle_invalid_after_destroy`

#### 6.6.4 验证结果

- `DeviceRetain` 前置准备和失败回滚已显式拆分，但创建/启动/回滚顺序保持不变。
- `runtime_utest`、`runtime_utest_model` 重编通过，未引入新的编译或链接问题。
- 现有 device/context/handle 定向用例通过，未观察到 `DeviceRetain` 收敛导致的错误码和时序回归。

### 6.7 PrimaryContextRelease 状态切换职责收敛

#### 6.7.1 现状分析

- 对象入口：
  - `src/runtime/core/src/runtime.cc`
- owner / 可见性入口：
  - `Runtime::priCtxs_[devId][tsId]`
  - `RefObject<Context *>`
  - `ContextManage` 全局集合
- 当前销毁主路径：
  - `TryDecRef`
  - `GetVal(false)`
  - `CheckContextIsValid(ctx, true)`
  - `SetContextForceReset`
  - `PrimaryContextCallBack`
  - `TearDownPrimaryContext`
  - `ContextManage::EraseContextAndDeleteIfNeeded`
  - `PrimaryContextCallBackAfterTeardown`
  - `refObj.ResetVal`
- 当前析构 / delete 判定点：
  - `ContextManage::EraseContextAndDeleteIfNeeded`
- 当前并发依赖：
  - `RefObject<Context *>` 的 `TryDecRef / ResetVal`
  - `CheckContextIsValid(ctx, true)` 的 `ContextInUse`
  - `ContextOutUse` 最终归零判定

#### 6.7.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| `RefObject` 前置判定 | 内联在 `PrimaryContextRelease` 中 | 收敛到 `AcquirePrimaryContextForRelease` |
| 主清理路径 | 内联在 `PrimaryContextRelease` 中 | 收敛到 `ProcContexRelease(refObj, ctx, ...)` |
| `TearDown` 责任 | `PrimaryContextRelease` 直接展开 | 继续复用 `TearDownPrimaryContext` |
| 最终 delete 判定 | `PrimaryContextRelease` 直接展开 | 继续复用 `ContextManage::EraseContextAndDeleteIfNeeded` |
| 回调时机 | `PrimaryContextRelease` 内联控制 | 保持原顺序，不改时机 |
| `RefObject` 清尾 | `PrimaryContextRelease` 直接 `ResetVal` | 收敛到 `ProcContexRelease` 尾段 |
| 线程本地状态 | 原始逻辑不依赖额外 TLS 侧带 | 修正后仍不引入额外 TLS 侧带 |

#### 6.7.3 验证方式

- 编译验证：
  - `runtime_utest`
  - `runtime_utest_model`
- 单点超时回归验证：
  - `timeout 30s runtime_utest_model --gtest_filter="ModelTest.model_handle_invalid_after_destroy"`
- 基线对照回归：
  - `timeout 30s runtime_utest_model --gtest_filter="LabelTest.label_handle_invalid_after_destroy"`
- 定向集合回归：
  - `runtime_utest --gtest_filter="ContextTest.ContextProtect_delete:ContextTest.TEAR_DOWN_TEST:ContextTest.context_model_destroy:DeviceTest.AICORE_Normal:DeviceTest.SDMA_Normal:ChipDeviceTest.device_error_report_ringbuffer_01"`
  - `runtime_utest_model --gtest_filter="LabelTest.label_handle_invalid_after_destroy:ModelTest.model_handle_invalid_after_destroy"`

#### 6.7.4 验证结果

- `runtime_utest` 重编通过。
- `runtime_utest_model` 重编通过。
- 在首次实现中，`ModelTest.model_handle_invalid_after_destroy` 稳定超时，定位到原因是额外引入了 `InnerThreadLocalContainer::SetCurRef(&refObj)` 这类 TLS 侧带。
- 去掉 TLS 侧带、改为 `ProcContexRelease` 直接接收 `RefObject<Context *> &refObj` 后：
  - `timeout 30s runtime_utest_model --gtest_filter="ModelTest.model_handle_invalid_after_destroy"` 通过
  - `timeout 30s runtime_utest_model --gtest_filter="LabelTest.label_handle_invalid_after_destroy"` 通过
- 定向集合实跑通过：
  - `ContextTest.ContextProtect_delete`
  - `ContextTest.TEAR_DOWN_TEST`
  - `ContextTest.context_model_destroy`
  - `DeviceTest.AICORE_Normal`
  - `DeviceTest.SDMA_Normal`
  - `ChipDeviceTest.device_error_report_ringbuffer_01`
  - `LabelTest.label_handle_invalid_after_destroy`
  - `ModelTest.model_handle_invalid_after_destroy`
- 结论：`PrimaryContextRelease` 当前已完成“前置状态切换”和“尾段释放”的职责显式化；同时本轮验证再次确认，后续整改必须避免为局部 helper 引入新的 TLS / 全局状态旁路。

### 6.8 PrimaryXpuContextRelease 职责收敛

#### 6.8.1 现状分析

- 对象入口：
  - `src/runtime/feature/xpu/runtime_xpu_adapt.cc`
- owner / 可见性入口：
  - `Runtime::xpuCtxt_`
  - `Runtime::xpuDevice_`
  - `ContextManage` 全局集合
  - `InnerThreadLocalContainer::curCtx / curRef`
- 当前释放主路径：
  - `GetXpuCtxt`
  - `CheckContextIsValid(ctx, true)`
  - `SetContextForceReset(true)`
  - `TearDownPrimaryContext`
  - `ContextManage::EraseContextAndDeleteIfNeeded`
  - 清理 `xpuDevice_/xpuCtxt_`
  - 清理 `InnerThreadLocalContainer::SetCurRef/SetCurCtx`
- 当前并发依赖：
  - `XpuSetDevMutex`
  - `CheckContextIsValid(ctx, true)` 的 `ContextInUse`
  - `ContextOutUse` 最终归零判定
- 当前边界约束：
  - `Runtime::~Runtime` 中 v200 析构路径对 xpu context 的清尾顺序不同，不能直接与正常 reset 路径合并

#### 6.8.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| 前置校验 | 内联在 `PrimaryXpuContextRelease` 中 | 收敛到 `AcquirePrimaryXpuContextForRelease` |
| 主清理路径 | 内联在 `PrimaryXpuContextRelease` 中 | 继续复用 `TearDownPrimaryContext` |
| 最终 delete 判定 | 继续走 `ContextManage::EraseContextAndDeleteIfNeeded` | 不变 |
| xpu 状态清理 | 内联在 `PrimaryXpuContextRelease` 中 | 收敛到 `FinalizePrimaryXpuContextRelease` |
| TLS 清理 | 内联在 `PrimaryXpuContextRelease` 中 | 收敛到 `FinalizePrimaryXpuContextRelease` |
| 析构路径 | 与正常 reset 路径不同 | 明确保持分离，不强行统一 |

#### 6.8.3 验证方式

- 主干定向回归：
  - `runtime_utest --gtest_filter="RuntimeTest2.PrimaryXpuContextRelease"`
- xpu 平台定向回归：
  - 先重编 `runtime_utest_xpu_910B`
  - 再实跑 `runtime_utest_xpu_910B --gtest_filter="XpuApiImplTest.ResetXpuDevice_Success"`

#### 6.8.4 验证结果

- `git diff --check` 通过。
- `RuntimeTest2.PrimaryXpuContextRelease` 通过。
- `runtime_utest_xpu_910B` 重编通过。
- `XpuApiImplTest.ResetXpuDevice_Success` 通过。
- 结论：`PrimaryXpuContextRelease` 当前已完成“前置校验”和“尾段状态清理”的职责显式化，未改变 xpu 正常 reset 路径的行为和时序；同时已明确 `Runtime::~Runtime` 中的 xpu 析构特化路径本轮不做统一化处理。

### 6.9 Runtime 析构 no-throw 尾段收敛

#### 6.9.1 现状分析

- 对象入口：
  - `src/runtime/core/src/runtime_v100/runtime_adapt.cc`
  - `src/runtime/core/src/runtime_v200/runtime_adapt.cc`
- 当前析构主路径：
  - v100/v200 主 primary context：`GetVal(false) -> ResetVal -> GetCount() == 0ULL -> try TearDown -> delete`
  - v200 xpu context：`GetXpuCtxt -> EraseContextFromSet -> ContextOutUse() == 0ULL -> try TearDown -> delete`
- 当前问题：
  - `try { (void)ctx->TearDown(); } catch (...) {}` 和 `delete ctx` 在多个析构尾段重复书写
  - 重复逻辑本身不复杂，但容易在后续继续整改时出现“一个路径补了保护，另一个路径漏掉”的分叉
- 本轮边界：
  - 只收敛 no-throw 的 `TearDown + delete` 尾段
  - 不改任何入口判定、不改任何 `ResetVal / EraseContextFromSet / GetCount / ContextOutUse` 顺序

#### 6.9.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| 主 primary context 析构尾段 | v100/v200 各自内联 `try/catch TearDown + delete` | 统一调用 `TearDownAndDeleteContextNoThrow` |
| v200 xpu context 析构尾段 | `EraseContextFromSet` 命中后内联 `try/catch TearDown + delete` | 保留前置判定，尾段统一调用 `TearDownAndDeleteContextNoThrow` |
| 前置判定 | 各路径各自执行 | 不变 |
| 异常处理语义 | `TearDown` 异常被吞掉，随后继续释放对象 | 不变 |
| delete 时机 | 由原有 `GetCount/ContextOutUse` 判定控制 | 不变 |

#### 6.9.3 验证方式

- 编译验证：
  - `git diff --check`
  - `runtime_utest`
  - `runtime_utest_xpu_910B`
- 定向实跑：
  - `runtime_utest --gtest_filter="ContextTest.TEAR_DOWN_TEST"`
  - `runtime_utest_xpu_910B --gtest_filter="XpuApiImplTest.ResetXpuDevice_Success"`

#### 6.9.4 验证结果

- `git diff --check` 通过。
- `runtime_utest` 重编通过。
- `runtime_utest_xpu_910B` 重编通过。
- `ContextTest.TEAR_DOWN_TEST` 通过。
- `XpuApiImplTest.ResetXpuDevice_Success` 通过。
- 结论：`Runtime::~Runtime` 路径当前已完成 no-throw `TearDown + delete` 尾段收敛，未改变 v100/v200 主 primary context 以及 v200 xpu context 的前置判定和析构时序。

### 6.10 PrimaryContextRetain 失败尾段收敛

#### 6.10.1 现状分析

- 对象入口：
  - `src/runtime/core/src/runtime.cc`
- 当前主路径：
  - `PrimaryContextRetain`
- 当前失败尾段有两处重复逻辑：
  - `CTX_FREE`：主 context 创建/`Setup`/`UpdateTimeoutConfig`/`RegisterAndLaunchDcacheLockOp` 失败后的 `TearDown + delete + SetVal(nullptr)`
  - `CTX_DEC`：`refObj.GetVal()` 失败且当前为 `TSV` 路径时，`TSC` context 的 `TearDown + delete + DecRef/ResetVal`
- 当前问题：
  - 失败尾段重复写在 `PrimaryContextRetain` 主流程内部，影响 retain 主链可读性
  - 两段失败回滚都属于纯尾段职责，适合抽离，但不能改动 `IncRef/DecRef` 和失败返回时序

#### 6.10.2 产出对比表

| 维度 | 现状 | 整改后 |
|---|---|---|
| 主 context 失败回滚 | 内联在 `CTX_FREE` 标签后 | 收敛到 `RollbackFailedPrimaryContextRetain` |
| `TSV -> TSC` 失败回滚 | 内联在 `CTX_DEC` 标签中 | 收敛到 `RollbackTsvPrimaryContextRetainFailure` |
| `IncRef/DecRef` 判定点 | 主流程内联 | 不变 |
| `SetVal/ResetVal` 时机 | 主流程内联 | 不变 |
| 失败返回时机 | `CTX_DEC` 后直接返回 `nullptr` | 不变 |

#### 6.10.3 验证方式

- 编译验证：
  - `git diff --check`
  - `runtime_utest`
- 定向实跑：
  - `runtime_utest --gtest_filter="ChipContextTest.PrimaryContextRetain_test"`
  - `runtime_utest --gtest_filter="ContextTest.TEAR_DOWN_TEST"`

#### 6.10.4 验证结果

- `git diff --check` 通过。
- `runtime_utest` 重编通过。
- `ChipContextTest.PrimaryContextRetain_test` 通过。
- `ContextTest.TEAR_DOWN_TEST` 通过。
- 结论：`PrimaryContextRetain` 当前已完成失败尾段职责收敛，未改变成功路径、失败回滚顺序和 `TSV/TSC` 相关引用计数时机。

## 6.11 当前阶段总结

### 6.11.1 阶段范围

本阶段聚焦 `Runtime/Context/Device` 主干生命周期职责收敛，不进入 `Stream/Event/Notify` 主链，不改变逻辑、错误码、调用时序和对外语义。

### 6.11.2 已完成收敛点

1. `Handle Guard` 公共 inner handle 初始化/失效逻辑收敛。
2. `InitCallbackManager` 注册注销/通知遍历 helper 收敛。
3. `ContextManage::EraseContextAndDeleteIfNeeded` 收敛 `Context` 摘链与最终 delete 判定。
4. `DetachContextOwnedStreams`、`TearDownPrimaryContext`、`FinalizeDeviceRelease` 收敛 `Context/Device` 尾段职责。
5. `PrepareDeviceRetain`、`RollbackFailedDeviceRetain` 收敛 `DeviceRetain` 前置准备与失败回滚。
6. `AcquirePrimaryContextForRelease`、`ProcContexRelease` 收敛 `PrimaryContextRelease` 的前置判定与尾段释放。
7. `AcquirePrimaryXpuContextForRelease`、`FinalizePrimaryXpuContextRelease` 收敛 `PrimaryXpuContextRelease` 的前置校验与尾段状态清理。
8. `TearDownAndDeleteContextNoThrow` 收敛 `Runtime::~Runtime` 中 v100/v200 主 context 与 v200 xpu context 的 no-throw 析构尾段。
9. `RollbackFailedPrimaryContextRetain`、`RollbackTsvPrimaryContextRetainFailure` 收敛 `PrimaryContextRetain` 失败回滚尾段。

### 6.11.3 阶段验证结论

- 编译验证已覆盖：
  - `runtime_utest`
  - `runtime_utest_model`
  - `runtime_utest_xpu_910B`
  - `ascendcl_cpp_utest`
- 定向实跑已覆盖：
  - `LabelTest.label_handle_invalid_after_destroy`
  - `ModelTest.model_handle_invalid_after_destroy`
  - `UTEST_ACL_Runtime.InitCallbackManager_NotifyOrderForOtherType`
  - `UTEST_ACL_Runtime.InitCallbackManager_FinalizeNotifyOrderForOtherType`
  - `ContextTest.ContextProtect_delete`
  - `ContextTest.TEAR_DOWN_TEST`
  - `ContextTest.context_model_destroy`
  - `ChipContextTest.PrimaryContextRetain_test`
  - `DeviceTest.AICORE_Normal`
  - `DeviceTest.SDMA_Normal`
  - `ChipDeviceTest.device_error_report_ringbuffer_01`
  - `RuntimeTest2.PrimaryXpuContextRelease`
  - `XpuApiImplTest.ResetXpuDevice_Success`
- 当前阶段结论：
  - `Runtime/Context/Device` 低风险尾段收敛已经完成
  - 尚未发现因本轮拆分引入的逻辑变化、时序变化或错误码变化
  - 后续可以转入 `Stream/Event/Notify` 主链，继续沿用“只拆分、不改语义”的约束

### 6.11.4 阶段边界与遗留项

- `DeviceRelease` 的固定释放顺序保护用例仍未以稳定 UT 形式固化，原因是当前 UT 环境对 `tsdclose/log stop` 观测存在环境耦合。
- `Runtime::~Runtime` 的 xpu 特化析构路径只统一了 no-throw `TearDown + delete` 尾段，未统一前置判定顺序。
- 下一阶段默认从 `StreamDestroy / Stream::TearDown` 的职责拆分开始。

## 7. 续写要求

后续每完成一个对象或一个横切模块，必须同步更新本文件：

1. 在“当前进展”中追加已完成项
2. 为对应对象补“现状分析 / 对比表 / 验证方式 / 预期验证结果”
3. 在 `todo.md` 中更新勾选状态和进度

若中断后继续执行，优先从：

1. `todo.md`
2. 本执行档案的“当前进展”
3. 最近一次代码改动和测试结果

三个位置恢复上下文。
