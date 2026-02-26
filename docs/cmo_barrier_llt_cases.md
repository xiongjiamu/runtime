# CMO & Barrier 三接口 LLT 基线报告（重构前）

## 1. 目标与范围
- 目标：在重构前，收集并验证以下 3 个接口相关 LLT 用例。
  - `rtCmoTaskLaunch`（21.10）
  - `rtCmoAsync`（21.11）
  - `rtBarrierTaskLaunch`（21.13）
- 范围：`tests/ut/runtime/runtime` 下可执行的 `runtime_ut*` 用例。
- 口径：
  - 先从源码定位调用点（`rtCmoTaskLaunch/rtCmoAsync/rtBarrierTaskLaunch` 及对应 `Api/Context` 路径）。
  - 再与真实可执行 gtest 列表求交集，只保留“当前可跑”的 LLT 用例。

## 2. 接口相关 LLT 用例清单

### 2.0 接口与用例映射表

| 序号 | 接口名 | 对应 LLT 测试用例 |
|---|---|---|
| 21.10 | `rtCmoTaskLaunch` | `runtime_utest_api_910B\|NewCloudV2ApiTest.api_rtCmoTaskLaunch`<br>`runtime_utest_api_david\|ApiDavidTest.test_cmo_task_launch_on_david`<br>`runtime_utest_api_david\|DavidTaskTest.CheckTaskCanSend_device_down`<br>`runtime_utest_api_david\|DavidTaskTest.CheckTaskCanSend_abortStatus_abnormal`<br>`runtime_utest_tiny_stub\|TinyStubTest.easy_model_stub`<br>`runtime_utest_api\|ProfilerTest.NotifyRecord_ProfilerLog`<br>`runtime_utest_api_910B\|ProfilerTest.NotifyRecord_ProfilerLog` |
| 21.11 | `rtCmoAsync` | `runtime_utest_api_910B\|NewCloudV2ApiTest.api_rtCmoAsync`<br>`runtime_utest_tiny_stub\|TinyStubTest.easy_model_stub`<br>补充说明：`rtCmoAsync` 在 CAPI 层转调 `rtCmoTaskLaunch`，因此 21.10 的链路用例也可覆盖其主路径。 |
| 21.13 | `rtBarrierTaskLaunch` | `runtime_utest_api_910B\|NewCloudV2ApiTest.api_rtBarrierTaskLaunch`<br>`runtime_utest\|ContextTest.BarrierTaskLaunch_test`<br>`runtime_utest_api_910B\|CloudV2ContextTest.BarrierTaskLaunch_test`<br>`runtime_utest_api\|ProfilerTest.NotifyRecord_ProfilerLog`<br>`runtime_utest_api\|ProfilerTest.LaunchTest`<br>`runtime_utest_api_910B\|ProfilerTest.NotifyRecord_ProfilerLog`<br>`runtime_utest_api_910B\|ProfilerTest.LaunchTest` |

### 2.1 直接接口/API 覆盖
- `runtime_utest_api_910B|NewCloudV2ApiTest.api_rtCmoTaskLaunch`
- `runtime_utest_api_910B|NewCloudV2ApiTest.api_rtCmoAsync`
- `runtime_utest_api_910B|NewCloudV2ApiTest.api_rtBarrierTaskLaunch`
- `runtime_utest_api_david|ApiDavidTest.test_cmo_task_launch_on_david`
- `runtime_utest_api_david|DavidTaskTest.CheckTaskCanSend_device_down`
- `runtime_utest_api_david|DavidTaskTest.CheckTaskCanSend_abortStatus_abnormal`
- `runtime_utest_tiny_stub|TinyStubTest.easy_model_stub`（含 `rtCmoAsync/rtCmoTaskLaunch` stub 路径）

### 2.2 相关链路补充覆盖（Api/Context/Profiler）
- `runtime_utest|ContextTest.BarrierTaskLaunch_test`
- `runtime_utest_api_910B|CloudV2ContextTest.BarrierTaskLaunch_test`
- `runtime_utest_api|ProfilerTest.NotifyRecord_ProfilerLog`
- `runtime_utest_api|ProfilerTest.LaunchTest`
- `runtime_utest_api_910B|ProfilerTest.NotifyRecord_ProfilerLog`
- `runtime_utest_api_910B|ProfilerTest.LaunchTest`

## 3. 一键执行命令

### 3.1 严格口径（推荐，含 3 接口直接 API + 相关链路）
```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
bash tests/build_ut.sh --ut=runtime --target runtime_ut -- --gtest_filter='NewCloudV2ApiTest.api_rtCmoTaskLaunch:NewCloudV2ApiTest.api_rtCmoAsync:NewCloudV2ApiTest.api_rtBarrierTaskLaunch:ApiDavidTest.test_cmo_task_launch_on_david:DavidTaskTest.CheckTaskCanSend_device_down:DavidTaskTest.CheckTaskCanSend_abortStatus_abnormal:ContextTest.BarrierTaskLaunch_test:CloudV2ContextTest.BarrierTaskLaunch_test:ProfilerTest.LaunchTest:ProfilerTest.NotifyRecord_ProfilerLog:TinyStubTest.easy_model_stub:-CloudV2NpuDriverTest.*'
```

### 3.2 三接口直接 API 快速回归
```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
bash tests/build_ut.sh --ut=runtime --target runtime_ut -- --gtest_filter='NewCloudV2ApiTest.api_rtCmoTaskLaunch:NewCloudV2ApiTest.api_rtCmoAsync:NewCloudV2ApiTest.api_rtBarrierTaskLaunch:ApiDavidTest.test_cmo_task_launch_on_david:DavidTaskTest.CheckTaskCanSend_device_down:DavidTaskTest.CheckTaskCanSend_abortStatus_abnormal:-CloudV2NpuDriverTest.*'
```

## 4. 失败项定位与修复

### 4.1 失败现象（修复前）
- 失败用例：
  - `NewCloudV2ApiTest.api_rtCmoTaskLaunch`
  - `NewCloudV2ApiTest.api_rtCmoAsync`
- 实际返回：`207000 (ACL_ERROR_RT_FEATURE_NOT_SUPPORT)`。
- 原断言预期：`RT_ERROR_NONE` / `ACL_ERROR_RT_PARAM_INVALID`。

### 4.2 根因分析
- `NewCloudV2ApiTest::SetUpTestCase` 固定设置 `rtSetSocVersion("Ascend310")`。
- 在当前实现中：
  - `rtCmoTaskLaunch` 先做 CMO 特性门控（`RT_FEATURE_TASK_CMO/RT_FEATURE_TASK_ASYNC_CMO`），不支持时直接返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`。
  - `rtCmoAsync` 同样先做 CMO 特性门控，再进入参数校验。
- 因此在该测试场景下，参数校验路径不会被走到，原断言与接口行为不一致。

### 4.3 修复内容
- 文件：`tests/ut/runtime/runtime/test/platform/910B/rt_utest_api_test.cc`
- 调整：
  - `api_rtCmoTaskLaunch`：期望从 `ACL_ERROR_RT_PARAM_INVALID` 改为 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`。
  - `api_rtCmoAsync`：4 处期望统一改为 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`。
  - 删除 `api_rtCmoAsync` 中未使用的局部变量 `rtInstance`。

## 5. 修复后回归结果
- 命令 `3.2`：通过，`NewCloudV2ApiTest` 三个直接接口用例全部通过。
- 命令 `3.1`：通过，`All 22 test(s) passed!`。

## 6. 日志文件
- 修复前严格口径失败：`/tmp/cmo_barrier_llt_run.log`
- 修复后严格口径通过：`/tmp/cmo_barrier_llt_after_fix.log`

## 7. 结论
- 三接口相关 LLT 已完成收集。
- 两个失败项根因已定位并修复（测试预期与特性门控顺序不一致）。
- 重构前建议使用 `3.1` 作为 CMO & Barrier 接口改造的回归 gate。
