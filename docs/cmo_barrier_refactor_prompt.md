# CMO & Barrier 接口归一重构 Prompt（对齐 `rtMemcpyAsync` / Cond&Label 模式）

## 1. 任务目标与范围

- 目标：对 CMO & Barrier 相关 3 个接口做“调用链归一 + 平台实现物理隔离”重构。
- 接口范围：
  - `21.10` `rtCmoTaskLaunch`
  - `21.11` `rtCmoAsync`
  - `21.13` `rtBarrierTaskLaunch`
- 术语口径：
  - `OBP` = Stars 路径（`ApiImpl`）
  - `David` = David 路径（`ApiImplDavid`）

---

## 2. 代码现状与对比表

### 2.1 关键代码事实（重构前）

- `rtCmoAsync` 在 CAPI 层直接构造 `rtCmoTaskInfo_t` 后调用 `rtCmoTaskLaunch`：
  - `src/runtime/feature/src/api/api_c_standard_soc.cc:749-775`
- `rtCmoTaskLaunch` 在 CAPI 层调用 `apiInstance->CmoTaskLaunch(...)`：
  - `src/runtime/feature/src/api/api_c_standard_soc.cc:779-806`
- OBP 侧 `ApiImpl::CmoTaskLaunch` 最终调用 `Context::CmoTaskLaunch`：
  - `src/runtime/feature/src/api_impl/api_impl.cc:6693-6707`
  - `src/runtime/feature/src/context/context.cc:4080-4101`
- David 侧 `ApiImplDavid::CmoTaskLaunch` 重写后调用 `CmoTaskLaunchForDavid`：
  - `src/runtime/feature/inc_c/api_impl_david.hpp:47`
  - `src/runtime/feature/src/api_impl/api_impl_david.cc:371-387`
  - `src/runtime/feature/src/stream/stream_c.cc:171-206`
- `rtBarrierTaskLaunch` 在 CAPI 层调用 `apiInstance->BarrierTaskLaunch(...)`：
  - `src/runtime/feature/src/api/api_c.cc:3352-3373`
- `ApiImpl::BarrierTaskLaunch` 最终调用 `Context::BarrierTaskLaunch`，David 未 override：
  - `src/runtime/feature/src/api_impl/api_impl.cc:6725-6740`
  - `src/runtime/feature/src/context/context.cc:4281-4301`
  - `src/runtime/feature/inc_c/api_impl_david.hpp` 中无 `BarrierTaskLaunch` override 声明

### 2.2 接口对比总表（3x11，参考 11x11 风格）

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现（目标） | 重构后 David 实现（目标） | 重构前是否使用了 Context | 实现是否一致 | 备注 | OBP 编入 `libruntime_v100.so`（目标） | David 编入 `libruntime_v200.so`/`libruntime_v201.so`（目标） |
|---|---|---|---|---|---|---|---|---|---|---|
| 21.10 | `rtCmoTaskLaunch` | `ApiImpl::CmoTaskLaunch -> curCtx->CmoTaskLaunch -> Context::CmoTaskLaunch` | `ApiImplDavid::CmoTaskLaunch -> CmoTaskLaunchForDavid(stream_c.cc)` | `ApiImpl::CmoTaskLaunch -> CmoTaskLaunch(...)` | `ApiImplDavid::CmoTaskLaunch -> CmoTaskLaunch(...)`（或保持 override 后同名统一入口） | 是（OBP） | 否 | David 保留模型流限制与专有发包语义（迁入 David 平台实现） | 是（`cmo_barrier_stars.cc.o`） | 是（`cmo_barrier_starsv2.cc.o`） |
| 21.11 | `rtCmoAsync` | `rtCmoAsync -> rtCmoTaskLaunch -> (同 21.10 OBP)` | `rtCmoAsync -> rtCmoTaskLaunch -> (同 21.10 David)` | `rtCmoAsync -> rtCmoTaskLaunch -> CmoTaskLaunch(...)` | `rtCmoAsync -> rtCmoTaskLaunch -> CmoTaskLaunch(...)` | 是（经 21.10） | 否（随 21.10） | CAPI 映射关系保持不变；需保持“特性门控先于参数校验”的现有行为 | 是（复用 21.10） | 是（复用 21.10） |
| 21.13 | `rtBarrierTaskLaunch` | `ApiImpl::BarrierTaskLaunch -> curCtx->BarrierTaskLaunch -> Context::BarrierTaskLaunch` | `ApiImpl::BarrierTaskLaunch(由 David 继承) -> Context::BarrierTaskLaunch` | `ApiImpl::BarrierTaskLaunch -> BarrierTaskLaunch(...)` | `ApiImpl::BarrierTaskLaunch(由 David 继承) -> BarrierTaskLaunch(...)` | 是 | 是 | David 继承 OBP，若实现一致必须下沉 `cmo_barrier_common.cc`，不在 `cmo_barrier_starsv2.cc` 重复实现 | 是（`cmo_barrier_common.cc.o`） | 是（`cmo_barrier_common.cc.o`） |

### 2.3 接口声明对比表（含全部参数）

| 序号 | 接口名 | 重构前 OBP 函数声明 | 重构前 David 函数声明 | 重构后函数声明 |
|---|---|---|---|---|
| 21.10 | `rtCmoTaskLaunch` | `rtError_t Context::CmoTaskLaunch(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);` | `rtError_t CmoTaskLaunchForDavid(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);` | `rtError_t CmoTaskLaunch(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);`<br>（OBP+David 参数并集后统一） |
| 21.11 | `rtCmoAsync` | `rtError_t Context::CmoTaskLaunch(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);`<br>（`rtCmoAsync` 最终映射到 `rtCmoTaskLaunch` 路径） | `rtError_t CmoTaskLaunchForDavid(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);`<br>（`rtCmoAsync` 经 `rtCmoTaskLaunch` 进入 David 路径） | `rtError_t CmoTaskLaunch(const rtCmoTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);`<br>（合一后的统一实现，被 `rtCmoAsync` 复用） |
| 21.13 | `rtBarrierTaskLaunch` | `rtError_t Context::BarrierTaskLaunch(const rtBarrierTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);` | `无独立 David C 函数声明（重构前 David 继承 OBP 路径）` | `rtError_t BarrierTaskLaunch(const rtBarrierTaskInfo_t * const taskInfo, Stream * const stm, const uint32_t flag);`<br>（基于现有参数集合一） |

---

## 3. 必须遵守的重构约束

### 3.1 调用链模板（硬约束）

```text
rtXxx(...)
  -> apiInstance->Xxx(...)
  -> ApiImpl::Xxx(...)            // OBP
     or ApiImplDavid::Xxx(...)    // David（仅在已有差异时保留）
  -> Xxx(...)                     // 同名统一全局函数
  -> 平台文件实现（*_stars.cc / *_starsv2.cc / *_common.cc，由 CMake 选择）
```

### 3.2 命名与分层约束

- 禁止新增 `ForStars` / `ForDavid` 后缀的新入口命名。
- 统一入口使用同名全局函数（建议命名）：
  - `CmoTaskLaunch`
  - `BarrierTaskLaunch`
- 统一全局函数声明不增加 `Context` 参数；在实现内部通过 `Stream *stm` 获取 `Context`（如 `stm->Context_()`）。
- 若 OBP 与 David 实现一致（本次 `BarrierTaskLaunch`），必须放入 `cmo_barrier_common.cc`，禁止在 `cmo_barrier_starsv2.cc` 重复实现。
- 若与类成员方法重名导致冲突，统一使用以下方式消歧：
  - 调用处显式写 `::CmoTaskLaunch(...)` / `::BarrierTaskLaunch(...)`
  - 或在实现文件中声明 `using cce::runtime::CmoTaskLaunch;`、`using cce::runtime::BarrierTaskLaunch;`
- `rtCmoAsync` 继续在 CAPI 层复用 `rtCmoTaskLaunch`，不新增 `ApiImpl::CmoAsync`。

### 3.3 继承关系约束

- `BarrierTaskLaunch` 重构后仍由 `ApiImpl` 基类承载，`ApiImplDavid` 不新增 override。
- `CmoTaskLaunch` 允许保留 David override，但 override 内必须直接进入同名统一全局函数，不得再直接调 `CmoTaskLaunchForDavid`。

### 3.4 行为保持约束

- 保持 `rtCmoAsync` 当前校验顺序：先特性门控，再参数校验（与现网 UT 断言一致）。
- 保持 `rtCmoAsync -> rtCmoTaskLaunch` 映射。
- 保持 `rtBarrierTaskLaunch` 特性门控语义（`RT_FEATURE_TASK_ASYNC_CMO`）。

### 3.5 Context 清理约束

- CMO/Barrier 主逻辑迁出 `Context` API 主路径。
- 本次重构必须删除以下 `Context` 成员方法（声明与实现都删除，不保留空壳/转调）：
  - `Context::CmoTaskLaunch`
  - `Context::BarrierTaskLaunch`

### 3.6 代码格式化约束

- 必须使用仓库根目录 `.clang-format` 进行格式化（即 `clang-format -style=file`）。
- 只允许格式化本次修改过的代码行/代码块，不得对未修改代码做“全文件格式化”。
- 禁止引入纯格式化噪声（与功能修改无关的缩进/换行/对齐改动）。
- 严禁修改行尾符号（CRLF/LF），必须保持原状。
- 建议在提交前用 `git diff` 自检，确保格式化变更仅覆盖本次修改区域。

### 3.7 Copyright 约束

- 仅针对本次**新增文件**：若文件头包含 `Copyright`，年份必须使用 `2026`。
- 对于本次**修改的已有文件**：`Copyright` 年份保持原值，不做改动。

---

## 4. 目标文件布局（建议）

- 新增头文件：
  - `src/runtime/feature/inc_c/cmo_barrier_c.hpp`
    - 声明 `CmoTaskLaunch`、`BarrierTaskLaunch`
- 新增实现文件：
  - `src/runtime/feature/src/launch/cmo_barrier_common.cc`（放置 OBP/David 一致实现，如 `BarrierTaskLaunch`）
  - `src/runtime/feature/src/launch/cmo_barrier_stars.cc`
  - `src/runtime/feature/src/launch/cmo_barrier_starsv2.cc`
- 保留并迁移 David 专有逻辑：
  - 将 `stream/stream_c.cc` 中 CMO David 专有提交流程迁入 `cmo_barrier_starsv2.cc` 的统一函数实现中（仅差异部分）。

---

## 5. CMake 编译选择约束（对齐 memcpy/cond/label）

- Stars 构建（`tiny.cmake` / `runtime.cmake` / `cmodel v100`）：
  - 包含 `cmo_barrier_common.cc`
  - 包含 `cmo_barrier_stars.cc`
  - 不包含 `cmo_barrier_starsv2.cc`
- David 构建（`v200.cmake` / `cmodel v200` / `v201`）：
  - 包含 `cmo_barrier_common.cc`
  - 包含 `cmo_barrier_starsv2.cc`
  - 不包含 `cmo_barrier_stars.cc`

---

## 6. 验收检查点（Definition of Done）

### 6.1 架构验收

1. `rtCmoTaskLaunch` 满足：
   `rtCmoTaskLaunch -> apiInstance->CmoTaskLaunch -> ApiImpl/ApiImplDavid -> CmoTaskLaunch(统一全局函数) -> *_stars.cc/*_starsv2.cc`。
2. `rtCmoAsync` 保持 CAPI 映射关系：
   `rtCmoAsync -> rtCmoTaskLaunch`，并最终复用统一全局 `CmoTaskLaunch`。
3. `rtBarrierTaskLaunch` 满足：
   `rtBarrierTaskLaunch -> apiInstance->BarrierTaskLaunch -> ApiImpl(含 David 继承路径) -> BarrierTaskLaunch(统一全局函数)`，且实现下沉 `cmo_barrier_common.cc`。
4. 代码中不再新增 `ForStars` / `ForDavid` 命名入口。
5. `ApiImpl` / `ApiImplDavid` 主路径不再通过 `curCtx->CmoTaskLaunch` / `curCtx->BarrierTaskLaunch` 承载核心实现。
6. `BarrierTaskLaunch` 仍保持 `ApiImplDavid` 不新增 override 的继承关系，且 `cmo_barrier_starsv2.cc` 不重复实现该函数。
7. `context.hpp/context.cc` 中不再存在 `Context::CmoTaskLaunch` 与 `Context::BarrierTaskLaunch` 的声明和实现。

### 6.2 构建与符号表验收（必跑）

1. 构建命令：

```bash
bash build.sh
```

2. 必须执行并通过 so 归属校验（不允许省略）：

```bash
# 1) link.txt 级别校验（确保正确源文件进入目标 so）
rg -n "cmo_barrier_common\\.cc\\.o|cmo_barrier_stars\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v100.dir/link.txt
rg -n "cmo_barrier_common\\.cc\\.o|cmo_barrier_starsv2\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v200.dir/link.txt
rg -n "cmo_barrier_common\\.cc\\.o|cmo_barrier_starsv2\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v201.dir/link.txt

# 2) nm 级别校验（必须是 defined symbol，而非 U）
nm --defined-only --demangle build/src/runtime/feature/libruntime_v100.so | \
  rg "cce::runtime::(CmoTaskLaunch|BarrierTaskLaunch)\\("
nm --defined-only --demangle build/src/runtime/feature/libruntime_v200.so | \
  rg "cce::runtime::(CmoTaskLaunch|BarrierTaskLaunch)\\("
nm --defined-only --demangle build/src/runtime/feature/libruntime_v201.so | \
  rg "cce::runtime::(CmoTaskLaunch|BarrierTaskLaunch)\\("
```

3. 判定标准：
   任一 `link.txt` 校验无命中，或任一 `nm` 校验无命中，均判定重构不达标；需先修复 CMake 归属或符号导出再提交。

### 6.3 LLT 验收（必跑）

```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
bash tests/build_ut.sh --ut=runtime --target runtime_ut -- --gtest_filter='NewCloudV2ApiTest.api_rtCmoTaskLaunch:NewCloudV2ApiTest.api_rtCmoAsync:NewCloudV2ApiTest.api_rtBarrierTaskLaunch:ApiDavidTest.test_cmo_task_launch_on_david:DavidTaskTest.CheckTaskCanSend_device_down:DavidTaskTest.CheckTaskCanSend_abortStatus_abnormal:ContextTest.BarrierTaskLaunch_test:CloudV2ContextTest.BarrierTaskLaunch_test:ProfilerTest.LaunchTest:ProfilerTest.NotifyRecord_ProfilerLog:TinyStubTest.easy_model_stub:-CloudV2NpuDriverTest.*'
```

### 6.4 快速静态检查（建议执行）

```bash
rg "ForStars|ForDavid" src/runtime/feature/src src/runtime/feature/inc_c
rg "curCtx->(CmoTaskLaunch|BarrierTaskLaunch)" src/runtime/feature/src/api_impl
rg -n "Context::(CmoTaskLaunch|BarrierTaskLaunch)|rtError_t\\s+(CmoTaskLaunch|BarrierTaskLaunch)\\(" src/runtime/feature/inc/context/context.hpp src/runtime/feature/src/context/context.cc
rg -n "rtError_t (CmoTaskLaunch|BarrierTaskLaunch)\\(" src/runtime/feature/inc_c/cmo_barrier_c.hpp src/runtime/feature/src/launch/cmo_barrier_*.cc
rg -n "rtError_t BarrierTaskLaunch\\(" src/runtime/feature/src/launch/cmo_barrier_common.cc src/runtime/feature/src/launch/cmo_barrier_stars.cc src/runtime/feature/src/launch/cmo_barrier_starsv2.cc
```
