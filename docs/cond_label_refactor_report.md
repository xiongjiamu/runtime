# Cond & Label 接口归一重构报告（基线：`b51b182c93cb7823e7d8296ce89012325dbcf235`）

## 1. 报告范围与口径

- 重构前基线固定为提交：`b51b182c93cb7823e7d8296ce89012325dbcf235`。
- 重构后对比对象为当前工作区代码。
- 补充校验口径：最近 5 次提交（`0587da4` 至 `b316c11`）未改动 `rtLabelCreate` 的对外行为。
- 本报告中的 `OBP` 指 Stars 路径（`ApiImpl`）。
- 本报告中的 `David` 指 David 路径（`ApiImplDavid`）。
- 严格按 11 个接口序号展开，且每个接口都给出：
- 重构前 OBP 实现
- 重构前 David 实现
- 重构后 OBP 实现
- 重构后 David 实现

## 2. 总体架构变化

- 重构前，OBP 的 Cond/Label 主逻辑主要在 `Context` 成员函数中（如 `Context::StreamSwitchEx`、`Context::LabelCreate`）。
- 重构后，11 个接口对应逻辑迁移为统一全局函数入口：
- Cond 统一入口：`CondStreamSwitchEx`、`CondStreamSwitchN`、`CondStreamActive`
- Label 统一入口：`LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelSwitchByIndex`
- 重构后，OBP 与 David 最终都调用同名全局函数；David 侧 `LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx`、`LabelSwitchByIndex`、`StreamActive` 沿用 `ApiImpl` 基类实现，仅 Cond 差异接口在 `ApiImplDavid` 中 override。
- Label 中公共实现已抽到 `src/runtime/feature/src/launch/label_common.cc`，避免重复定义。
- `Context` 中目标成员函数已移除（`context.hpp`/`context.cc` 无 `StreamSwitchEx/StreamSwitchN/StreamActive/LabelCreate/LabelDestroy/LabelListCpy/LabelSwitchByIndex` 声明与实现）。

## 2.1 接口对比总表（11x11）

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前是否使用了 Context | 实现是否一致 | 备注 | OBP 编入 `libruntime_v100.so` | David 编入 `libruntime_v200.so`/`libruntime_v201.so` |
|---|---|---|---|---|---|---|---|---|---|---|
| 6.20 | `rtStreamSwitchEx` | `ApiImpl::StreamSwitchEx -> curCtx->StreamSwitchEx -> Context::StreamSwitchEx` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(cond_c.cc)` | `ApiImpl::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（OBP） | 否 | 已统一同名入口，平台文件分离 | 是（`cond_stars.cc.o` 已进 `runtime_v100`） | 是（`cond_david.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 6.21 | `rtStreamSwitchN` | `ApiImpl::StreamSwitchN -> curCtx->StreamSwitchN -> Context::StreamSwitchN` | `ApiImplDavid::StreamSwitchN` 参数校验后直接 `RT_ERROR_NONE` | `ApiImpl::StreamSwitchN -> CondStreamSwitchN(..., curCtx)` | `ApiImplDavid::StreamSwitchN -> CondStreamSwitchN(..., curCtx)`（David 仍 no-op） | 是（OBP） | 否 | David 保留历史 no-op 语义 | 是（`CondStreamSwitchN` 已在 `libruntime_v100.so` 定义） | 是（`cond_david.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.7 | `rtStreamSwitch` | `rtsSwitchStream -> rtStreamSwitchEx -> Context::StreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（经 6.20） | 否 | 实际复用 6.20 链路 | 是（复用 6.20，对应统一函数已在 `libruntime_v100.so` 定义） | 是（复用 6.20，对应统一函数已在 `libruntime_v200/runtime_v201` 定义） |
| 14.8 | `rtStreamActive` | `ApiImpl::StreamActive -> curCtx->StreamActive -> Context::StreamActive` | `ApiImplDavid::StreamActive -> CondStreamActive(cond_c.cc)` | `ApiImpl::StreamActive -> CondStreamActive(..., curCtx)` | `ApiImpl::StreamActive(由 David 继承) -> CondStreamActive(..., curCtx)` | 是（OBP） | 否 | David 侧 `CondStreamActive` 中 `ctx` 为并集参数，当前未使用 | 是（`CondStreamActive` 已在 `libruntime_v100.so` 定义） | 是（`cond_david.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.9 | `rtLabelCreate` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`（内部可执行创建逻辑在 V2） | 同 OBP（C API 不支持） | C API 仍不支持；内部统一为 `LabelCreate(..., curCtx)` | C API 仍不支持；内部仍沿用 `ApiImpl::LabelCreate -> LabelCreate(..., curCtx)` | 否（C API不走） | 是（对外行为） | 最近 5 次提交该行为无变化；需结合 14.10/14.12 观察可执行路径 | 不适用（14.9 C API 不走；内部 `LabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.9 C API 不走；内部 `LabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.10 | `rtLabelCreateV2` | `ApiImpl::LabelCreate -> Context::LabelCreate` | 继承基类实现，最终 `Context::LabelCreate` | `ApiImpl::LabelCreate -> LabelCreate(..., curCtx)` | 沿用基类：`ApiImpl::LabelCreate -> LabelCreate(..., curCtx)` | 是 | 是 | `LabelCreate` 统一到 `label_common.cc` | 是（`label_common.cc.o` 已进 `runtime_v100`） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.11 | `rtLabelCreateEx` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`；内部 `ApiImpl::LabelCreateEx` 走 `curCtx->LabelCreate` | C API 不支持；内部沿用基类 `LabelCreateEx` | C API 仍不支持；内部改为 `LabelCreate(..., curCtx) + SetStream` | C API 仍不支持；内部仍沿用基类 `ApiImpl::LabelCreateEx` | 否（C API不走） | 是（对外行为） | 结构已统一，外部能力不变 | 不适用（14.11 C API 不走；内部 `LabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.11 C API 不走；内部 `LabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.12 | `rtLabelCreateExV2` | `ApiImpl::LabelCreateEx -> curCtx->LabelCreate + SetStream` | 沿用基类 `ApiImpl::LabelCreateEx` | `ApiImpl::LabelCreateEx -> LabelCreate(..., curCtx) + SetStream` | 沿用基类：`ApiImpl::LabelCreateEx -> LabelCreate(..., curCtx) + SetStream` | 是 | 是 | 可执行扩展创建入口 | 是（依赖 `LabelCreate`，其已在 `libruntime_v100.so` 定义） | 是（依赖 `LabelCreate`，其已在 `libruntime_v200/runtime_v201` 定义） |
| 14.13 | `rtLabelListCpy` | `ApiImpl::LabelListCpy -> curCtx->LabelListCpy -> Context::LabelListCpy` | 沿用基类，最终 `Context::LabelListCpy` | `ApiImpl::LabelListCpy -> LabelListCpy(..., device)` | 沿用基类：`ApiImpl::LabelListCpy -> LabelListCpy(..., device)` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`LabelListCpy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.14 | `rtLabelDestroy` | `ApiImpl::LabelDestroy -> curCtx->LabelDestroy -> Context::LabelDestroy` | 沿用基类，最终 `Context::LabelDestroy` | `ApiImpl::LabelDestroy -> LabelDestroy` | 沿用基类：`ApiImpl::LabelDestroy -> LabelDestroy` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`LabelDestroy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.16 | `rtLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex -> curCtx->LabelSwitchByIndex -> Context::LabelSwitchByIndex` | `ApiImplDavid::LabelSwitchByIndex -> CondLabelSwitchByIndex(cond_c.cc)` | `ApiImpl::LabelSwitchByIndex -> LabelSwitchByIndex(label_stars.cc)` | `ApiImpl::LabelSwitchByIndex(由 David 继承) -> LabelSwitchByIndex(label_david.cc) -> CondLabelSwitchByIndex` | 是（OBP） | 否 | 对外统一同名入口，David 复用 Cond 任务实现 | 是（`label_stars.cc.o` 已进 `runtime_v100`） | 是（`label_david.cc.o + cond_david.cc.o` 已进 `runtime_v200/runtime_v201`） |

## 3. 接口逐项对比

### 6.20 `rtStreamSwitchEx`

重构前 OBP 实现：
- `rtStreamSwitchEx` -> `apiInstance->StreamSwitchEx` -> `ApiImpl::StreamSwitchEx` -> `curCtx->StreamSwitchEx` -> `Context::StreamSwitchEx`。
- `Context::StreamSwitchEx` 在 `src/runtime/feature/src/context/context.cc` 中完成 `TaskInfo` 分配、`StreamSwitchTaskInitV2`、`device_->SubmitTask`。

重构前 David 实现：
- `rtStreamSwitchEx` -> `ApiImplDavid::StreamSwitchEx` -> `CondStreamSwitchEx`。
- `CondStreamSwitchEx` 位于 `src/runtime/feature/src/launch/cond_c.cc`，采用 David 任务分配/回滚/`DavidSendTask` 路径。

重构后 OBP 实现：
- `rtStreamSwitchEx` -> `ApiImpl::StreamSwitchEx` -> `CondStreamSwitchEx(..., curCtx)`。
- `CondStreamSwitchEx` 的 OBP 实现在 `src/runtime/feature/src/launch/cond_stars.cc`，执行 `AllocTask -> StreamSwitchTaskInitV2 -> SubmitTask`。

重构后 David 实现：
- `rtStreamSwitchEx` -> `ApiImplDavid::StreamSwitchEx` -> `CondStreamSwitchEx(..., curCtx)`。
- `CondStreamSwitchEx` 的 David 实现在 `src/runtime/feature/src/launch/cond_david.cc`，`ctx` 入参未使用（`UNUSED(ctx)`），逻辑仍走 David 发送链路。

实现说明：
- 该接口完成了“同名统一入口 + 平台实现分离”。
- OBP 不再通过 `Context::StreamSwitchEx` 承载主逻辑。

### 6.21 `rtStreamSwitchN`

重构前 OBP 实现：
- `rtStreamSwitchN` -> `ApiImpl::StreamSwitchN` -> `curCtx->StreamSwitchN` -> `Context::StreamSwitchN`。
- `Context::StreamSwitchN` 执行 `LoadStreamSwitchNArgs`、`StreamSwitchNTaskInit`、`SubmitTask`。

重构前 David 实现：
- `ApiImplDavid::StreamSwitchN` 仅做上下文/参数检查，随后直接 `return RT_ERROR_NONE`，无 task 下发。
- 基线提交中 David 无独立 `CondStreamSwitchN` 实现入口。

重构后 OBP 实现：
- `rtStreamSwitchN` -> `ApiImpl::StreamSwitchN` -> `CondStreamSwitchN(..., curCtx)`。
- `CondStreamSwitchN` 在 `src/runtime/feature/src/launch/cond_stars.cc` 中实现完整 Stars 任务流程。

重构后 David 实现：
- `rtStreamSwitchN` -> `ApiImplDavid::StreamSwitchN` -> `CondStreamSwitchN(..., curCtx)`。
- `CondStreamSwitchN` 在 `src/runtime/feature/src/launch/cond_david.cc` 中当前为 no-op（`UNUSED(...) + RT_ERROR_NONE`），与重构前 David 语义保持一致（不下发任务）。

实现说明：
- 调用链已统一到同名入口。
- David 的“无具体下发实现”是保留旧语义，不是本次重构新增行为。

### 14.7 `rtStreamSwitch`

重构前 OBP 实现：
- `rtsSwitchStream` 在 `api_c_stream.cc` 里直接复用 `rtStreamSwitchEx`，最终走 OBP `Context::StreamSwitchEx`。

重构前 David 实现：
- `rtsSwitchStream` 复用 `rtStreamSwitchEx`，最终走 `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx`。

重构后 OBP 实现：
- 仍由 `rtsSwitchStream` 复用 `rtStreamSwitchEx`，最终走 `ApiImpl::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)`（Stars 文件实现）。

重构后 David 实现：
- 仍复用 `rtStreamSwitchEx`，最终走 `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)`（David 文件实现）。

实现说明：
- 该接口本质是 6.20 的别名路径，归一结果与 6.20 一致。

### 14.8 `rtStreamActive`

重构前 OBP 实现：
- `rtStreamActive` -> `ApiImpl::StreamActive` -> `curCtx->StreamActive` -> `Context::StreamActive`。

重构前 David 实现：
- `rtStreamActive` -> `ApiImplDavid::StreamActive` -> `CondStreamActive`（`cond_c.cc`）。

重构后 OBP 实现：
- `rtStreamActive` -> `ApiImpl::StreamActive` -> `CondStreamActive(..., curCtx)` -> `cond_stars.cc`。

重构后 David 实现：
- `rtStreamActive` -> `ApiImpl::StreamActive`（David 继承）-> `CondStreamActive(..., curCtx)` -> `cond_david.cc`（`ctx` 未使用）。

实现说明：
- OBP 主逻辑从 `Context` 迁出；David 不再保留独立 `ApiImplDavid::StreamActive` override，改为继承基类并保持原有任务发送语义。

### 14.9 `rtLabelCreate`

重构前 OBP 实现：
- C API `rtLabelCreate` 本身返回 `RT_ERROR_FEATURE_NOT_SUPPORT`（未进入 `ApiImpl::LabelCreate`）。
- 可执行的创建路径实际是 `rtLabelCreateV2 -> ApiImpl::LabelCreate -> Context::LabelCreate`。

重构前 David 实现：
- `rtLabelCreate` 同样不支持。
- `rtLabelCreateV2` 在 David 下未单独 override，沿用基类 `ApiImpl::LabelCreate -> Context::LabelCreate`。

重构后 OBP 实现：
- `rtLabelCreate` 仍不支持。
- `rtLabelCreateV2` 对应 `ApiImpl::LabelCreate -> LabelCreate(..., curCtx)`，实现位于 `label_common.cc`。

重构后 David 实现：
- `rtLabelCreate` 仍不支持。
- `rtLabelCreateV2` 仍沿用基类 `ApiImpl::LabelCreate`，并调用同名统一函数 `LabelCreate(..., curCtx)`（`label_common.cc`）。

实现说明：
- 接口号保留，但需明确 C API 14.9 不可执行；可执行创建链路在 14.10/14.12 中验证。
- 最近 5 次提交（`0587da4` 至 `b316c11`）均未修改 `src/runtime/feature/src/api/api_c.cc` 中 `rtLabelCreate` 的返回语义。

### 14.10 `rtLabelCreateV2`

重构前 OBP 实现：
- `rtLabelCreateV2` -> `ApiImpl::LabelCreate` -> `Context::LabelCreate`。

重构前 David 实现：
- `rtLabelCreateV2` -> `ApiImplDavid`（继承基类实现）-> `ApiImpl::LabelCreate` -> `Context::LabelCreate`。

重构后 OBP 实现：
- `rtLabelCreateV2` -> `ApiImpl::LabelCreate` -> `LabelCreate(..., curCtx)` -> `label_common.cc`。

重构后 David 实现：
- `rtLabelCreateV2` -> `ApiImpl::LabelCreate`（David 未 override）-> `LabelCreate(..., curCtx)` -> `label_common.cc`。

实现说明：
- David 保持“继承基类实现”；实际执行路径与 OBP 一致，均调用统一 `LabelCreate` 全局函数。

### 14.11 `rtLabelCreateEx`

重构前 OBP 实现：
- C API `rtLabelCreateEx` 本身返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。
- 内部可复用逻辑由 `ApiImpl::LabelCreateEx` 提供：`curCtx->LabelCreate` 后再 `SetStream`。

重构前 David 实现：
- C API 同样不支持。
- `LabelCreateEx` 无 David override，沿用 `ApiImpl::LabelCreateEx`。

重构后 OBP 实现：
- C API 仍不支持。
- `ApiImpl::LabelCreateEx` 改为 `LabelCreate(..., curCtx)` + `SetStream`。

重构后 David 实现：
- C API 仍不支持。
- 未新增 David override，仍沿用 `ApiImpl::LabelCreateEx`，其内部已统一为 `LabelCreate(..., curCtx)` + `SetStream`。

实现说明：
- 14.11 仍是“对外不支持接口”；但其内部实现路径已与统一全局函数保持一致。

### 14.12 `rtLabelCreateExV2`

重构前 OBP 实现：
- `rtLabelCreateExV2` -> `apiInstance->LabelCreateEx` -> `ApiImpl::LabelCreateEx` -> `curCtx->LabelCreate` + `SetStream`。

重构前 David 实现：
- `rtLabelCreateExV2` 在 David 下无 override，走 `ApiImpl::LabelCreateEx`（同 OBP 路径）。

重构后 OBP 实现：
- `rtLabelCreateExV2` -> `ApiImpl::LabelCreateEx` -> `LabelCreate(..., curCtx)` + `SetStream`。

重构后 David 实现：
- `rtLabelCreateExV2` -> `ApiImpl::LabelCreateEx`（David 未 override）-> `LabelCreate(..., curCtx)` + `SetStream`。

实现说明：
- 该接口是 LabelCreate 统一后的关键可执行入口，OBP/David 通过同一基类实现同构。

### 14.13 `rtLabelListCpy`

重构前 OBP 实现：
- `rtLabelListCpy` -> `ApiImpl::LabelListCpy`（校验）-> `curCtx->LabelListCpy` -> `Context::LabelListCpy`。

重构前 David 实现：
- 无 David override，沿用 `ApiImpl::LabelListCpy -> Context::LabelListCpy`。

重构后 OBP 实现：
- `rtLabelListCpy` -> `ApiImpl::LabelListCpy`（校验）-> `LabelListCpy(..., device)` -> `label_common.cc`。

重构后 David 实现：
- `rtLabelListCpy` -> `ApiImpl::LabelListCpy`（David 未 override，含校验）-> `LabelListCpy(..., device)` -> `label_common.cc`。

实现说明：
- `LabelListCpy` 完整抽为公共实现，消除双平台重复代码。

### 14.14 `rtLabelDestroy`

重构前 OBP 实现：
- `rtLabelDestroy` -> `ApiImpl::LabelDestroy` -> `curCtx->LabelDestroy` -> `Context::LabelDestroy`。

重构前 David 实现：
- 无 David override，沿用 `ApiImpl::LabelDestroy -> Context::LabelDestroy`。

重构后 OBP 实现：
- `rtLabelDestroy` -> `ApiImpl::LabelDestroy` -> `LabelDestroy` -> `label_common.cc`。

重构后 David 实现：
- `rtLabelDestroy` -> `ApiImpl::LabelDestroy`（David 未 override）-> `LabelDestroy` -> `label_common.cc`。

实现说明：
- `LabelDestroy` 收敛为单一公共实现，OBP/David 共用。

### 14.16 `rtLabelSwitchByIndex`

重构前 OBP 实现：
- `rtLabelSwitchByIndex` -> `ApiImpl::LabelSwitchByIndex` -> `curCtx->LabelSwitchByIndex` -> `Context::LabelSwitchByIndex`。

重构前 David 实现：
- `rtLabelSwitchByIndex` -> `ApiImplDavid::LabelSwitchByIndex` -> `CondLabelSwitchByIndex`（`cond_c.cc`）。

重构后 OBP 实现：
- `rtLabelSwitchByIndex` -> `ApiImpl::LabelSwitchByIndex` -> `LabelSwitchByIndex`（`label_stars.cc`）。

重构后 David 实现：
- `rtLabelSwitchByIndex` -> `ApiImpl::LabelSwitchByIndex`（David 继承）-> `LabelSwitchByIndex`（`label_david.cc`）-> `CondLabelSwitchByIndex`（`cond_david.cc`）。

实现说明：
- 对外统一成同名 `LabelSwitchByIndex`。
- David 端复用原 Cond David 的底层任务实现，且不再保留独立 `ApiImplDavid::LabelSwitchByIndex` override。

## 4. 关键文件变更归档

重构前关键实现位置（基线 commit）：
- `src/runtime/feature/src/context/context.cc`
- `src/runtime/feature/src/launch/cond_c.cc`
- `src/runtime/feature/src/api_impl/api_impl.cc`
- `src/runtime/feature/src/api_impl/api_impl_david.cc`

重构后关键实现位置：
- `src/runtime/feature/src/launch/cond_stars.cc`
- `src/runtime/feature/src/launch/cond_david.cc`
- `src/runtime/feature/src/launch/label_common.cc`
- `src/runtime/feature/src/launch/label_stars.cc`
- `src/runtime/feature/src/launch/label_david.cc`
- `src/runtime/feature/src/api_impl/api_impl.cc`
- `src/runtime/feature/src/api_impl/api_impl_david.cc`
- `src/runtime/feature/inc_c/cond_c.hpp`
- `src/runtime/feature/inc_c/label_c.hpp`

## 5. 结论

- 以 `b51b182c93cb7823e7d8296ce89012325dbcf235` 为基线，11 个接口已完成“同名全局函数归一 + 平台实现拆分”。
- OBP 路径已从 `Context` 成员主实现迁移到 `launch` 全局函数。
- David 路径已与 OBP 对齐为同名全局函数调用；其中 4 个 Label 接口继续沿用 `ApiImpl` 基类实现。
- `rtLabelCreate`（14.9）对外行为未变化，仍固定返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。
- `LabelCreate/LabelDestroy/LabelListCpy` 已抽为 `label_common.cc` 公共实现。
- `StreamSwitchN` 在 David 侧当前仍保持重构前 no-op 语义（无具体 task 下发实现），调用入口已归一。
