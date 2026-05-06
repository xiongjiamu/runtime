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
- [ ] 梳理并整改 `Model/CaptureModel/Label`
- [ ] 梳理并整改第二层资源对象：`DvppGrp/Memory Pool/MemQueue / MemGrp`
- [ ] 汇总验证结果并更新执行档案

## 当前实施策略
- 先做横切地基，再做主干对象，再做第二层对象。
- 先补基线验证，再做代码拆分。
- 每一步都要求“行为等价”，任何时序变化都视为失败。
- 若验证被环境阻塞，先归档阻塞点，再进入下一轮处理，不跳过记录。

## 当前阶段总结
- 当前阶段：`Runtime/Context/Device` 主干生命周期职责收敛已完成。
- 已完成内容：`Handle Guard`、`InitCallbackManager`、`Context` 摘链与 delete 判定、`DeviceRetain/DeviceRelease` 尾段、`PrimaryContextRelease`、`PrimaryXpuContextRelease`、`Runtime::~Runtime` 析构尾段、`PrimaryContextRetain` 失败回滚尾段。
- 当前结论：本阶段仅做拆分与迁移，未引入已知逻辑变化、错误码变化和调用时序变化。
- 下一阶段入口：`Stream/Event/Notify` 主链。

## 进度
11/11
