# 任务：Runtime 生命周期重构执行跟踪

## 目标
在不改变逻辑、错误码、调用时序和对外语义的前提下，完成 Runtime 生命周期相关对象的拆分、迁移和职责归位整改，并保持任务进度可中断恢复。

## 待办事项
- [x] 冻结对象范围和重构约束
- [x] 归档总体开发计划和当前进展
- [x] 落地第一批无语义变更整改：`Handle Guard`
- [x] 落地第一批无语义变更整改：`InitCallbackManager`
- [x] 为第一批整改补齐当前行为回归用例
- [x] 执行第一批整改相关 UT / 回归验证
  验证结果：
  - `runtime_utest_model` 编译通过，新增 `LabelTest.label_handle_invalid_after_destroy`、`ModelTest.model_handle_invalid_after_destroy` 实跑通过
  - `ascendcl_cpp_utest` 编译通过，新增 `UTEST_ACL_Runtime.InitCallbackManager_NotifyOrderForOtherType`、`UTEST_ACL_Runtime.InitCallbackManager_FinalizeNotifyOrderForOtherType` 实跑通过
  环境处理记录：
  - 第三方依赖已切换为本地缓存：`mockcpp`、`acl-compat`、`gtest_shared`、`json`、`csec`
  - 构建时需显式禁用 `ccache`，否则 `~/.ccache/tmp` 只读会导致编译失败
  - `ascendcl_cpp_utest` 需降低并行度到 `-j4`，否则依赖 stub 编译阶段可能被 OOM kill
- [ ] 梳理并整改 `Runtime/Context/Device` 生命周期职责边界
  当前进展：
  - 已新增 `ContextManage::EraseContextAndDeleteIfNeeded`，收敛 `ContextDestroy`、`PrimaryContextRelease`、`PrimaryXpuContextRelease` 中重复的 context 摘链与最终 delete 判定
  - 已新增 `DetachContextOwnedStreams`、`TearDownPrimaryContext`、`FinalizeDeviceRelease`，收敛 `Context` 清理和 `DeviceRelease` 固定顺序释放逻辑
  - `PrimaryXpuContextRelease` 已复用 `TearDownPrimaryContext`
  - 已新增 `PrepareDeviceRetain`、`RollbackFailedDeviceRetain`，收敛 `DeviceRetain` 的前置准备与失败回滚路径
  - 已新增 `AcquirePrimaryContextForRelease`，收敛 `PrimaryContextRelease` 中 `TryDecRef/GetVal/CheckContextIsValid` 的前置判定职责
  - 已将 `PrimaryContextRelease` 尾段显式收敛为 `ProcContexRelease(refObj, ctx, ...)`
  - 已确认并修复一次无意引入的回归：去掉 `InnerThreadLocalContainer::SetCurRef(&refObj)` 这类 TLS 侧带，恢复为直接基于局部 `refObj` 完成 release 尾段，避免改变旧行为
  - 已新增 `AcquirePrimaryXpuContextForRelease`、`FinalizePrimaryXpuContextRelease`，收敛 `PrimaryXpuContextRelease` 的前置校验和尾段状态清理
  - 已新增 `TearDownAndDeleteContextNoThrow`，收敛 `Runtime::~Runtime` 中 v100/v200 主 context 析构尾段以及 v200 xpu context 析构尾段的 no-throw `TearDown + delete` 逻辑
  - 已新增 `RollbackFailedPrimaryContextRetain`、`RollbackTsvPrimaryContextRetainFailure`，收敛 `PrimaryContextRetain` 失败路径中的主 context 回滚尾段和 `TSV -> TSC` 失败回滚尾段
  - 已验证 `runtime_utest`、`runtime_utest_model` 重编通过
  - 已验证 `runtime_utest_xpu_910B` 重编通过
  - 已实跑通过 `ContextTest.ContextProtect_delete`、`ContextTest.TEAR_DOWN_TEST`、`ContextTest.context_model_destroy`
  - 已实跑通过 `DeviceTest.AICORE_Normal`、`DeviceTest.SDMA_Normal`、`ChipDeviceTest.device_error_report_ringbuffer_01`
  - 已实跑通过 `ChipContextTest.PrimaryContextRetain_test`
  - 已再次实跑通过 `LabelTest.label_handle_invalid_after_destroy`、`ModelTest.model_handle_invalid_after_destroy`
  - 已实跑通过 `RuntimeTest2.PrimaryXpuContextRelease`、`XpuApiImplTest.ResetXpuDevice_Success`
  - 当前 `build_ut` 共享目录在沙箱内存在部分路径不可写问题，大目标增量验证需在沙箱外执行
- [ ] 梳理并整改 `Stream/Event/Notify/CountNotify/IpcEvent`
  当前进展：
  - 已完成第二阶段第一刀：`Context::StreamDestroy / TearDownStream` 职责拆分
  - 已新增 `RemoveOwnedStream`，收敛 `Context` owner 容器摘链动作
  - 已新增 `FlushPendingTasksBeforeStreamTearDown`，收敛 pending list 清尾动作
  - 已新增 `FinalizeTornDownStream`，收敛 callback、`stm->TearDown(false, flag)` 和 force delete 尾段
  - 已完成第二阶段第二刀：`Stream::TearDown` 尾段职责拆分
  - 已新增 `WaitAsyncRecycleThreadOnTearDown`，收敛 async recycle thread 等待逻辑
  - 已新增 `RecycleDelayedTasksAfterTearDown`，收敛 delayed recycle task 清尾逻辑
  - 已新增 `UnsubscribeStreamReportOnTearDown`，收敛 stream unsubscribe report 尾段逻辑
  - 已新增 `ShouldSkipDestroyTaskSubmissionOnTearDown`、`FinalizeTearDownWithoutDestroyTask`，显式化 stars / cp-process 早退分支
  - 已完成第二阶段第三刀：`ApiImpl::EventDestroy` 入口分流职责拆分
  - 已新增 `DestroyNormalEvent`，显式收敛普通 `Event` 销毁入口
  - 已新增 `DestroyIpcEvent`，显式收敛 `IPC Event` 销毁入口
  - 已完成第二阶段第四刀：`Event::TryFreeEventIdAndCheckCanBeDelete` 判定表达收敛
  - 已新增 `MarkDestroyAndCheckCanDeleteLocked`，显式收敛 destroy 标记与可删判定
  - 已新增 `RecycleZeroRefEventIdLocked`，显式收敛 `idMap_` 归零后的 eventId 回收动作
  - 已新增 `CanDeleteAfterEventIdUpdateLocked`，显式收敛 delayed delete 最终可删判定
  - 已完成第二阶段第五刀：`Notify::~Notify` 资源释放职责拆分
  - 已新增 `RemoveNotifyFromDeviceOnDestroy`，显式收敛 device 摘链动作
  - 已新增 `ReleaseIpcNotifyOnDestroy`、`ReleaseNormalNotifyOnDestroy`，显式收敛 IPC/普通 notify 资源释放分支
  - 已新增 `ReleaseDriverResourceOnDestroy`，显式收敛析构尾段 driver 资源释放入口
  - 已完成第二阶段第六刀：`ApiImpl::NotifyDestroy` 入口 helper 化
  - 已新增 `DestroyNotifyObject`，显式收敛 `NotifyDestroy` 实际删除动作
  - 已完成第二阶段第七刀：`ApiImplDavid::CntNotifyDestroy` 与 `CountNotify::~CountNotify` 尾段收敛
  - 已新增 `DestroyCountNotifyObject`，显式收敛 `CntNotifyDestroy` 实际删除动作
  - 已新增 `ReleaseNotifyIdOnDestroy`，显式收敛 `CountNotify` 析构中的 notifyId 释放尾段
  - 已完成第二阶段第八刀：`Event::WaitForBusy` 循环判定与单次轮询动作收敛
  - 已新增 `HasPendingBusyWork`，显式收敛 `WaitForBusy` 的循环退出条件
  - 已新增 `ProcessBusyWaitIteration`，显式收敛 `disableThread/ReclaimTask` 与 `GetFailureStatus` 的单次轮询分支
  - 已完成第二阶段第九刀：`Event/DavidEvent` task map 空判定表达收敛
  - 已新增 `AreTaskMapsEmptyLocked`，显式收敛 `waitTaskMap_` / `recordResetMap_` 的持锁空判定
  - 已完成第二阶段第十刀：`IpcEvent` 资源清尾尾段收敛
  - 已新增 `ReleaseMappedHostMemOnDestroy`、`ReleaseMappedDeviceMemOnDestroy`、`ReleaseIpcHandleMappingOnDestroy`
  - 已确认当前拆分未进入 `CountNotify` 主逻辑，也未进入 `IpcEvent` record/wait/sync 主逻辑
  - 已补齐 direct 验证环境映射：
    - `runtime_utest_api_910B`：`EventTest910B`、`IpcEventTest910B`
    - `runtime_utest_api_david`：`ApiDavidTest` 下的 `CountNotify`
  - 已完成 `runtime_utest_api_910B` 构建，并 direct 实跑通过：
    - `EventTest910B.TestWaitForBusy`
    - `EventTest910B.TestWaitForBusy_device_down`
    - `IpcEventTest910B.ipcEventBase`
    - `IpcEventTest910B.ipcEventBase1`
    - `IpcEventTest910B.ipcEventRecordTest`
    - `IpcEventTest910B.ipcEventWaitTest`
  - 已完成 `runtime_utest_api_david` 构建，并 direct 实跑通过：
    - `ApiDavidTest.CountNotify_Create`
    - `ApiDavidTest.CountNotify_Create_NullCtx`
    - `ApiDavidTest.CountNotifyWithFlag_Create`
    - `ApiDavidTest.CountNotify_Record_Wait`
    - `ApiDavidTest.CountNotify_Record_Wait_Fail`
    - `ApiDavidTest.count_notify_create_destory`
  - 已验证 `runtime_utest` 重编通过
  - 已实跑通过 `ContextTest.TEAR_DOWN_TEST`
  - 已实跑通过 `ContextTest.GetSatStatusForStars_test`
  - 已实跑通过 `StreamTest.rtsStreamDestroy_default`
  - 已实跑通过 `NotifyTest.notify_dtor_null`
  - 已实跑通过 `NotifyTest.notify_record`
  - 当前 `runtime_utest` 中缺少可执行的 direct `EventTest/ApiTest/IpcEventTest910B/CountNotify(ApiDavidTest)` 用例入口，本轮 `EventDestroy` / `CntNotifyDestroy` / `WaitForBusy` / `IpcEvent` 仅完成编译覆盖、可达性检查和邻近主链回归
- [ ] 梳理并整改 `Model/CaptureModel/Label`
  当前进展：
  - 已启动下一阶段第一刀：`Model` 重复 label 清尾尾段收敛
  - 已新增 `ResetBoundLabelsOnDestroy`，统一 `Model::~Model` 与 `Model::TearDown` 中共享的 `labelMap_` 解绑与清空逻辑
  - 已完成下一阶段第二刀：`Model` 重复 `endGraphNotify_` 清尾尾段收敛
  - 已新增 `ResetEndGraphNotifyOnDestroy`，统一 `Model::~Model` 与 `Model::TearDown` 中共享的 `endGraphNotify_` 删除动作
  - 已完成下一阶段第三刀：`Label` destroy 入口与析构尾段表达显式化
  - 已新增 `DestroyLabelObject`，显式收敛 `CondLabelDestroy` 中的实际删除动作
  - 已新增 `ResetDestroyState`，显式收敛 `Label::~Label` 中的对象尾段状态清理
  - 已完成下一阶段第四刀：`CaptureModel` 析构 notify list 清尾表达显式化
  - 已新增 `ReleaseNotifyListOnDestroy`，统一 `addStreamNotifyList_` 与 `executeNotifyList_` 的析构清尾逻辑
  - 已完成下一阶段第五刀：`CaptureModel` 析构 argLoaderBackup 清尾表达显式化
  - 已新增 `ReleaseArgLoaderBackupOnDestroy`，统一 `argLoaderBackup_` 的析构释放尾段
  - 当前仍未改动 `Context::ModelDestroy` 的 `ResetHandle -> TearDown -> remove -> delete` 顺序
  - 当前仍未改动 `CaptureModel` 的 `captureEvents_`、`StreamDestroy`、`refCount_`、`DeconstructSqCq()` 等特化主链
  - 已完成 `runtime_utest_model` 增量编译
  - 已 direct 实跑通过：
    - `ModelTest.model_handle_invalid_after_destroy`
    - `LabelTest.label_handle_invalid_after_destroy`
    - `RtOthersApiTest.capture_api_37`
- [ ] 梳理并整改第二层资源对象：`DvppGrp/Memory Pool/MemQueue / MemGrp`
- [ ] 汇总验证结果并更新执行档案

## 当前实施策略
- 先做横切地基，再做主干对象，再做第二层对象。
- 先补基线验证，再做代码拆分。
- 每一步都要求“行为等价”，任何时序变化都视为失败。
- 若验证被环境阻塞，先归档阻塞点，再进入下一轮处理，不跳过记录。

## 当前阶段总结
- 当前阶段：已切入 `Model/CaptureModel/Label`，当前完成第一刀 `Model` 重复 label 清尾尾段收敛。
- 上一阶段已完成内容：`Handle Guard`、`InitCallbackManager`、`Context` 摘链与 delete 判定、`DeviceRetain/DeviceRelease` 尾段、`PrimaryContextRelease`、`PrimaryXpuContextRelease`、`Runtime::~Runtime` 析构尾段、`PrimaryContextRetain` 失败回滚尾段。
- 当前阶段已完成内容：`Model::~Model` 与 `Model::TearDown` 共享的 label 解绑/清空尾段显式化、共享的 `endGraphNotify_` 删除尾段显式化、`Label` destroy 入口与析构尾段表达显式化，以及 `CaptureModel` 析构中 notify list / argLoaderBackup 清尾表达显式化，且保持 `ModelDestroy`/`LabelDestroy` 主链顺序、handle 失效时机与 `CaptureModel` 特化路径不变。
- 当前结论：当前阶段仍仅做拆分与迁移，未引入已知逻辑变化、错误码变化和调用时序变化。
- 下一步入口：继续在 `CaptureModel` 析构里找同等级的小尾段，若没有比 `captureEvents_` 更安全的点，就先停止下钻，转去第二层资源对象或准备阶段性提交。

## 进度
27/27
